/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

#include "BeamReportWriter.h"

#include "BeamAnalysisData.h"

#include <QFile>
#include <QSet>
#include <QStringList>
#include <QTextStream>

#include <algorithm>

namespace
{
    // CSV 字段转义：含逗号、引号或换行时整体加引号，内部引号翻倍。
    QString escapeField(const QString &text)
    {
        if (!text.contains(QLatin1Char(',')) && !text.contains(QLatin1Char('"')) &&
            !text.contains(QLatin1Char('\n')) && !text.contains(QLatin1Char('\r')))
        {
            return text;
        }
        QString escaped = text;
        escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        return QLatin1Char('"') + escaped + QLatin1Char('"');
    }

    QString number6(double value)
    {
        return QString::number(value, 'f', 6);
    }

    QString differenceText(double allowable, double deflection)
    {
        const double margin = allowable - deflection;
        if (qAbs(margin) < 1e-12) return QStringLiteral("恰好达标");
        if (margin > 0.0) return QStringLiteral("剩余 %1").arg(GUI::beamFormatDifference(margin));
        return QStringLiteral("超出 %1").arg(GUI::beamFormatDifference(-margin));
    }

    QString heightText(int height)
    {
        return height > 0 ? QString::number(height) : QStringLiteral("无");
    }
}

namespace GUI
{
    bool beamWriteCsvReport(const BeamAnalysisData &data, const QString &path, QString &error)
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

        // 检查组合是否重复，避免把同一组数据写两次。
        QSet<QString> keys;
        for (const BeamResultRow &row : data.results)
        {
            const QString key = QStringLiteral("%1_%2").arg(row.loadN).arg(row.heightMm);
            if (keys.contains(key))
            {
                error = QStringLiteral("存在重复结果：载荷 %1 N、高度 %2 mm。")
                            .arg(row.loadN)
                            .arg(row.heightMm);
                return false;
            }
            keys.insert(key);
        }

        QStringList lines;
        lines << QStringLiteral(
            "分析名称,模型名称,任务编号,分析时间,软件版本,"
            "横梁长度(mm),横梁宽度(mm),原始高度(mm),材料,弹性模量(MPa),允许下弯量(mm),"
            "支撑方式,载荷类型,载荷(N),载荷方向,作用位置(mm),峰值位置(mm),"
            "候选高度(mm),截面角色,下弯量(mm),判定,数据来源,差额(mm),"
            "当前档推荐高度(mm),三档共同推荐高度(mm),推荐理由");

        QList<double> heights = data.candidateHeightsMm;
        std::sort(heights.begin(), heights.end());
        const int commonHeight = beamCommonRecommendedHeight(data);
        const QString analysisTime = data.analysisTime.isValid()
                                         ? data.analysisTime.toString(QStringLiteral("yyyy-MM-dd hh:mm:ss"))
                                         : QString();

        for (int load : data.loadValuesN)
        {
            const double loadValue = static_cast<double>(load);
            const int recommended = beamRecommendedHeight(data, loadValue);
            const QString reason = beamRecommendationReason(data, loadValue);
            const QString position = beamFormatSize(data.lengthMm / 2.0);

            for (double height : heights)
            {
                BeamResultRow row;
                if (!beamFindRow(data, loadValue, height, row))
                {
                    error = QStringLiteral("缺少载荷 %1 N、高度 %2 mm 的结果，已拒绝导出。")
                                .arg(load)
                                .arg(beamFormatSize(height));
                    return false;
                }

                const double deflection = row.deflectionMm;
                // 解析解的峰值位置取跨中；求解结果使用求解器返回的最大挠度节点位置。
                const double peakX = row.peakXMm > 0.0 ? row.peakXMm : data.lengthMm / 2.0;

                QStringList fields;
                fields << data.analysisName
                       << data.modelName
                       << data.jobId
                       << analysisTime
                       << data.softwareVersion
                       << beamFormatSize(data.lengthMm)
                       << beamFormatSize(data.widthMm)
                       << beamFormatSize(data.originHeightMm)
                       << data.material
                       << QString::number(data.elasticModulusMPa, 'f', 0)
                       << number6(data.allowableDeflectionMm)
                       << data.supportType
                       << data.loadType
                       << QString::number(load)
                       << data.loadDirection
                       << position
                       << beamFormatSize(peakX)
                       << beamFormatSize(height)
                       << (row.roleText.isEmpty() ? QStringLiteral("候选") : row.roleText)
                       << number6(deflection)
                       << (row.passed ? QStringLiteral("满足") : QStringLiteral("不满足"))
                       << beamRowSourceText(row.source)
                       << differenceText(data.allowableDeflectionMm, deflection)
                       << heightText(recommended)
                       << heightText(commonHeight)
                       << reason;

                for (QString &field : fields) field = escapeField(field);
                lines << fields.join(QLatin1Char(','));
            }
        }

        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            error = QStringLiteral("无法写入 %1：%2").arg(path, file.errorString());
            return false;
        }

        // UTF-8 BOM，保证 Excel 直接打开时中文可读。
        file.write("\xEF\xBB\xBF");
        QTextStream stream(&file);
        stream.setCodec("UTF-8");
        stream << lines.join(QStringLiteral("\r\n")) << "\r\n";
        stream.flush();

        if (stream.status() != QTextStream::Ok)
        {
            error = QStringLiteral("写入 %1 时出错，请检查磁盘空间和文件占用。").arg(path);
            file.close();
            return false;
        }

        file.close();
        return true;
    }

}  // namespace GUI
