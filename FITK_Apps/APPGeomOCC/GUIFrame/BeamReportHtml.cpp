#include "BeamReportHtml.h"

#include <QFile>
#include <QFileInfo>
#include <QList>
#include <QPair>
#include <QTextStream>
#include <algorithm>

namespace
{
    QString escape(const QString &text)
    {
        QString escaped = text;
        escaped.replace(QLatin1Char('&'), QStringLiteral("&amp;"));
        escaped.replace(QLatin1Char('<'), QStringLiteral("&lt;"));
        escaped.replace(QLatin1Char('>'), QStringLiteral("&gt;"));
        escaped.replace(QLatin1Char('"'), QStringLiteral("&quot;"));
        return escaped;
    }

    QString cell(const QString &text, const char *tag = "td")
    {
        return QStringLiteral("<%1>%2</%1>").arg(QLatin1String(tag), escape(text));
    }

    QString row(const QStringList &values)
    {
        QString html = QStringLiteral("<tr>");
        for (const QString &value : values) html += cell(value);
        return html + QStringLiteral("</tr>");
    }

    QString headerRow(const QStringList &values)
    {
        QString html = QStringLiteral("<tr>");
        for (const QString &value : values) html += cell(value, "th");
        return html + QStringLiteral("</tr>");
    }

    QString keyValueTable(const QList<QPair<QString, QString> > &items)
    {
        QString html = QStringLiteral("<table class=\"info\">");
        for (const auto &item : items)
            html += QStringLiteral("<tr><th>%1</th><td>%2</td></tr>")
                        .arg(escape(item.first), escape(item.second));
        return html + QStringLiteral("</table>");
    }

    // 读取 PNG 并编码为 base64，内嵌到 HTML 中。
    QString inlineImage(const QString &path, QString &error)
    {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
        {
            error = QStringLiteral("无法读取云图 %1：%2").arg(QFileInfo(path).fileName(), file.errorString());
            return QString();
        }
        const QByteArray data = file.readAll().toBase64();
        return QStringLiteral("data:image/png;base64,%1").arg(QString::fromLatin1(data));
    }

    const char *kStyle = R"(
body{font-family:"Microsoft YaHei","PingFang SC",Arial,sans-serif;color:#222;background:#fff;
     margin:32px auto;max-width:1100px;line-height:1.6;}
h1{font-size:24px;border-bottom:2px solid #333;padding-bottom:8px;margin-bottom:4px;}
h2{font-size:17px;margin-top:32px;border-left:4px solid #555;padding-left:8px;}
p.meta{color:#555;font-size:13px;margin-top:0;}
table{border-collapse:collapse;width:100%;font-size:13px;margin:10px 0 16px;}
table.info{width:auto;}
table.info th{text-align:right;background:#f5f5f5;white-space:nowrap;}
th,td{border:1px solid #ccc;padding:6px 10px;}
th{background:#eee;font-weight:600;}
tbody tr:nth-child(even){background:#fafafa;}
td.num{text-align:right;font-variant-numeric:tabular-nums;}
.fail{color:#a33;}
figure{margin:18px 0;text-align:center;}
figure img{max-width:100%;border:1px solid #ccc;}
figcaption{font-size:12px;color:#555;margin-top:6px;}
.note{background:#f7f7f7;border-left:3px solid #999;padding:8px 12px;font-size:13px;color:#444;}
@media print{body{margin:0;}h2{page-break-after:avoid;}figure{page-break-inside:avoid;}}
)";
}

namespace GUI
{
    bool beamWriteHtmlReport(const BeamAnalysisData &data, const QString &path, QString &error)
    {
        error.clear();

        const int expected = data.candidateHeightsMm.size() * data.loadValuesN.size();
        if (data.results.size() != expected)
        {
            error = QStringLiteral("结果数据不完整：应有 %1 组，实际 %2 组，已拒绝导出。")
                        .arg(expected)
                        .arg(data.results.size());
            return false;
        }

        const QString time = data.analysisTime.isValid()
                                 ? data.analysisTime.toString(QStringLiteral("yyyy-MM-dd hh:mm:ss"))
                                 : QString();

        QString html;
        html += QStringLiteral("<!DOCTYPE html><html lang=\"zh-CN\"><head><meta charset=\"utf-8\">");
        html += QStringLiteral("<title>%1</title><style>%2</style></head><body>")
                    .arg(escape(data.analysisName), QString::fromLatin1(kStyle));
        html += QStringLiteral("<h1>%1</h1>").arg(escape(data.analysisName));
        html += QStringLiteral("<p class=\"meta\">任务编号 %1 ｜ 分析时间 %2 ｜ %3</p>")
                    .arg(escape(data.jobId), escape(time), escape(data.softwareVersion));

        // 基本信息与设计参数。
        html += QStringLiteral("<h2>一、分析对象</h2>");
        QList<QPair<QString, QString> > info;
        info << qMakePair(QStringLiteral("模型名称"), data.modelName)
             << qMakePair(QStringLiteral("材料"), data.material)
             << qMakePair(QStringLiteral("弹性模量 E"), QStringLiteral("%1 MPa").arg(data.elasticModulusMPa, 0, 'f', 0))
             << qMakePair(QStringLiteral("横梁长度 L"), QStringLiteral("%1 mm").arg(beamFormatSize(data.lengthMm)))
             << qMakePair(QStringLiteral("截面宽度 b"), QStringLiteral("%1 mm").arg(beamFormatSize(data.widthMm)))
             << qMakePair(QStringLiteral("原梁高度 h"), QStringLiteral("%1 mm").arg(beamFormatSize(data.originHeightMm)))
             << qMakePair(QStringLiteral("支撑方式"), data.supportType)
             << qMakePair(QStringLiteral("载荷类型"), QStringLiteral("%1，%2").arg(data.loadType, data.loadDirection))
             << qMakePair(QStringLiteral("允许下弯量"), QStringLiteral("%1 mm").arg(beamFormatDeflection(data.allowableDeflectionMm)));
        html += keyValueTable(info);

        // 结论。
        html += QStringLiteral("<h2>二、结论</h2>");
        QStringList loads;
        for (int load : data.loadValuesN) loads << QString::number(load);
        const int common = beamCommonRecommendedHeight(data);
        const int first = data.loadValuesN.isEmpty() ? -1 : beamRecommendedHeight(data, data.loadValuesN.first());
        QString conclusion = QStringLiteral("<p>载荷工况：%1 N。").arg(loads.join(QStringLiteral(" / ")));
        conclusion += first > 0
            ? QStringLiteral("当前档推荐高度 %1 mm；").arg(first)
            : QStringLiteral("当前档无合格方案；");
        conclusion += common > 0
            ? QStringLiteral("全部工况共同推荐高度 %1 mm。</p>").arg(common)
            : QStringLiteral("全部工况无共同合格方案。</p>");
        html += conclusion;
        if (data.solvedRowCount > 0)
            html += QStringLiteral("<p class=\"note\">数据来源：OpenRadioss 求解 %1 组，解析解 %2 组。</p>")
                        .arg(data.solvedRowCount)
                        .arg(data.results.size() - data.solvedRowCount);
        else
            html += QStringLiteral("<p class=\"note\">数据来源：解析解（未使用求解器）。</p>");

        // 结果表。
        html += QStringLiteral("<h2>三、计算结果</h2><table><thead>");
        html += headerRow({ QStringLiteral("载荷(N)"), QStringLiteral("作用位置(mm)"), QStringLiteral("峰值位置(mm)"),
                            QStringLiteral("候选高度(mm)"), QStringLiteral("截面角色"), QStringLiteral("下弯量(mm)"),
                            QStringLiteral("判定"), QStringLiteral("数据来源"), QStringLiteral("差额(mm)") });
        html += QStringLiteral("</thead><tbody>");

        QList<double> heights = data.candidateHeightsMm;
        std::sort(heights.begin(), heights.end());
        for (int load : data.loadValuesN)
        {
            for (double height : heights)
            {
                BeamResultRow result;
                if (!beamFindRow(data, static_cast<double>(load), height, result))
                {
                    error = QStringLiteral("缺少载荷 %1 N、高度 %2 mm 的结果，已拒绝导出。")
                                .arg(load)
                                .arg(beamFormatSize(height));
                    return false;
                }
                const double peakX = result.peakXMm > 0.0 ? result.peakXMm : data.lengthMm / 2.0;
                const double margin = data.allowableDeflectionMm - result.deflectionMm;
                html += QStringLiteral("<tr>%1%2%3%4%5%6%7%8%9</tr>")
                            .arg(cell(QString::number(load)),
                                 cell(beamFormatSize(data.lengthMm / 2.0)),
                                 cell(beamFormatSize(peakX)),
                                 cell(beamFormatSize(height)),
                                 cell(result.roleText),
                                 cell(QString::number(result.deflectionMm, 'f', 6)),
                                 cell(result.passed ? QStringLiteral("满足") : QStringLiteral("不满足")),
                                 cell(beamRowSourceText(result.source)),
                                 cell(beamFormatDifference(margin)));
            }
        }
        html += QStringLiteral("</tbody></table>");

        // 云图。
        html += QStringLiteral("<h2>四、三维云图</h2>");
        if (!data.imageNote.isEmpty())
            html += QStringLiteral("<p class=\"note\">%1</p>").arg(escape(data.imageNote));

        if (data.images.isEmpty())
        {
            html += QStringLiteral("<p>本次报告未包含云图。</p>");
        }
        else
        {
            for (const BeamReportImage &image : data.images)
            {
                QString readError;
                const QString source = inlineImage(image.path, readError);
                if (source.isEmpty())
                {
                    html += QStringLiteral("<p class=\"note\">%1</p>").arg(escape(readError));
                    continue;
                }
                html += QStringLiteral("<figure><img src=\"%1\" alt=\"%2\">"
                                       "<figcaption>%3</figcaption></figure>")
                            .arg(source, escape(image.fieldText), escape(image.caption));
            }
        }

        html += QStringLiteral("</body></html>");

        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            error = QStringLiteral("无法写入 %1：%2").arg(path, file.errorString());
            return false;
        }
        QTextStream stream(&file);
        stream.setCodec("UTF-8");
        stream << html;
        file.close();

        if (file.error() != QFile::NoError)
        {
            error = QStringLiteral("写入 %1 失败：%2").arg(path, file.errorString());
            return false;
        }
        return true;
    }
}
