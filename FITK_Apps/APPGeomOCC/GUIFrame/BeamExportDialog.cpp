/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

#include "BeamExportDialog.h"
#include "ui_BeamExportDialog.h"

#include "BeamReportWriter.h"
#include "BeamReportHtml.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QStandardPaths>
#include <QStringList>

namespace
{
    QString heightOrReason(int height, const QString &emptyText)
    {
        return height > 0 ? QStringLiteral("%1 mm").arg(height) : emptyText;
    }
}

namespace GUI
{
    BeamExportDialog::BeamExportDialog(const BeamAnalysisData &data, QWidget *parent)
        : QDialog(parent), m_Ui(new Ui::BeamExportDialog), m_Data(data)
    {
        m_Ui->setupUi(this);

        connect(m_Ui->pushButtonBrowse, &QPushButton::clicked, this, &BeamExportDialog::browsePath);
        connect(m_Ui->pushButtonExport, &QPushButton::clicked, this, &BeamExportDialog::exportReport);
        connect(m_Ui->pushButtonCancel, &QPushButton::clicked, this, &BeamExportDialog::reject);

        fillData();

        // 未计算、计算中、结果过期或失败时禁止导出。
        if (m_Data.state != BeamJobState::Ready)
        {
            m_Ui->pushButtonExport->setEnabled(false);
            m_Ui->lineEditPath->setEnabled(false);
            m_Ui->pushButtonBrowse->setEnabled(false);
            showMessage(QStringLiteral("当前不可导出：%1。请先完成计算。")
                            .arg(beamJobStateText(m_Data.state)),
                        true);
        }
        else
        {
            m_Ui->lineEditPath->setText(defaultPath());
        }
    }

    BeamExportDialog::~BeamExportDialog()
    {
        delete m_Ui;
    }

    void BeamExportDialog::fillData()
    {
        m_Ui->labelNameValue->setText(m_Data.analysisName);
        m_Ui->labelModelValue->setText(m_Data.modelName);
        m_Ui->labelJobValue->setText(m_Data.jobId);
        m_Ui->labelTimeValue->setText(m_Data.analysisTime.isValid()
                                          ? m_Data.analysisTime.toString(QStringLiteral("yyyy-MM-dd hh:mm:ss"))
                                          : QStringLiteral("-"));
        m_Ui->labelVersionValue->setText(m_Data.softwareVersion);

        m_Ui->labelSizeValue->setText(QStringLiteral("长 %1 mm　宽 %2 mm　原高 %3 mm")
                                          .arg(beamFormatSize(m_Data.lengthMm))
                                          .arg(beamFormatSize(m_Data.widthMm))
                                          .arg(beamFormatSize(m_Data.originHeightMm)));
        m_Ui->labelMaterialValue->setText(m_Data.material);
        m_Ui->labelModulusValue->setText(QStringLiteral("%1 MPa").arg(m_Data.elasticModulusMPa, 0, 'f', 0));
        m_Ui->labelLimitValue->setText(QStringLiteral("%1 mm").arg(beamFormatDeflection(m_Data.allowableDeflectionMm)));

        m_Ui->labelSupportValue->setText(m_Data.supportType);
        m_Ui->labelLoadValue->setText(QStringLiteral("%1（%2）").arg(m_Data.loadType, m_Data.loadDirection));

        // 三档载荷按轻、中、重显示，并标出当前查看的一档。
        const QStringList names = { QStringLiteral("轻载"), QStringLiteral("中载"), QStringLiteral("重载") };
        QStringList loadTexts;
        for (int i = 0; i < m_Data.loadValuesN.size(); ++i)
        {
            const QString name = i < names.size() ? names.at(i) : QStringLiteral("载荷");
            loadTexts << QStringLiteral("%1 %2 N").arg(name).arg(m_Data.loadValuesN.at(i));
        }
        const double currentLoad = beamCurrentLoadN(m_Data);
        loadTexts << QStringLiteral("当前查看 %1 N").arg(beamFormatSize(currentLoad));
        m_Ui->labelLoadsValue->setText(loadTexts.join(QStringLiteral("；")));

        m_Ui->labelPositionValue->setText(QStringLiteral("距左端 %1 mm（跨中）")
                                              .arg(beamFormatSize(m_Data.lengthMm / 2.0)));

        // 结果摘要：组数、当前组合的下弯与判定、两种推荐。
        const int expected = m_Data.candidateHeightsMm.size() * m_Data.loadValuesN.size();
        QString summary = QStringLiteral("已完成 %1/%2 组（%3 个候选高度 × %4 档载荷）。")
                              .arg(m_Data.results.size())
                              .arg(expected)
                              .arg(m_Data.candidateHeightsMm.size())
                              .arg(m_Data.loadValuesN.size());

        double deflection = 0.0;
        BeamResultRow originRow;
        if (beamFindRow(m_Data, currentLoad, m_Data.originHeightMm, originRow))
        {
            deflection = originRow.deflectionMm;
            const bool passed = originRow.passed;
            const double margin = m_Data.allowableDeflectionMm - deflection;
            QString verdict = passed ? QStringLiteral("满足要求（剩余 %1 mm）").arg(beamFormatDifference(margin))
                                     : QStringLiteral("不满足（超出 %1 mm）").arg(beamFormatDifference(-margin));
            summary += QStringLiteral("\n当前组合 %1 N、原高 %2 mm：下弯 %3 mm，%4（数据来源：%5）。")
                           .arg(beamFormatSize(currentLoad))
                           .arg(beamFormatSize(m_Data.originHeightMm))
                           .arg(beamFormatDeflection(deflection))
                           .arg(verdict)
                           .arg(beamRowSourceText(originRow.source));
        }

        const int total = m_Data.results.size();
        if (m_Data.solvedRowCount > 0)
            summary += QStringLiteral("\n数据来源：OpenRadioss 求解 %1 组，解析解 %2 组。")
                           .arg(m_Data.solvedRowCount)
                           .arg(total - m_Data.solvedRowCount);
        else
            summary += QStringLiteral("\n数据来源：解析解（未使用求解器）。");

        const int recommended = beamRecommendedHeight(m_Data, currentLoad);
        const int common = beamCommonRecommendedHeight(m_Data);
        summary += QStringLiteral("\n当前载荷推荐 %1；三档共同推荐 %2。")
                       .arg(heightOrReason(recommended, QStringLiteral("无合格方案")))
                       .arg(heightOrReason(common, QStringLiteral("无共同合格方案")));

        m_Ui->labelResultValue->setText(summary);
    }

    void BeamExportDialog::browsePath()
    {
        const QString path = QFileDialog::getSaveFileName(
            this, QStringLiteral("选择报告保存位置"), m_Ui->lineEditPath->text(),
            QStringLiteral("HTML 报告 (*.html)"));
        if (!path.isEmpty())
        {
            m_Ui->lineEditPath->setText(path);
        }
    }

    void BeamExportDialog::exportReport()
    {
        if (m_Data.state != BeamJobState::Ready)
        {
            showMessage(QStringLiteral("当前不可导出：%1。").arg(beamJobStateText(m_Data.state)), true);
            return;
        }

        QString path = m_Ui->lineEditPath->text().trimmed();
        if (path.isEmpty())
        {
            showMessage(QStringLiteral("请先选择保存位置。"), true);
            m_Ui->lineEditPath->setFocus();
            return;
        }

        if (m_Data.images.isEmpty())
        {
            const QString reason = m_Data.imageNote.isEmpty()
                                       ? QStringLiteral("没有可用的三维云图")
                                       : m_Data.imageNote;
            const QMessageBox::StandardButton answer = QMessageBox::question(
                this, QStringLiteral("缺少三维云图"),
                QStringLiteral("本次报告不含三维云图：\n%1\n\n是否仍导出其余内容？").arg(reason),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (answer != QMessageBox::Yes) return;
        }

        QFileInfo info(path);
        QString suffix = info.suffix();
        if (suffix.compare(QStringLiteral("html"), Qt::CaseInsensitive) != 0 &&
            suffix.compare(QStringLiteral("htm"), Qt::CaseInsensitive) != 0)
        {
            path = info.absolutePath() + QLatin1Char('/') + info.completeBaseName() + QStringLiteral(".html");
            info.setFile(path);
        }

        const QDir dir = info.absoluteDir();
        if (!dir.exists())
        {
            showMessage(QStringLiteral("保存目录不存在：%1").arg(dir.absolutePath()), true);
            return;
        }

        // 报告输出两份：带云图的 HTML 与原有 CSV 数据。
        const QString htmlPath = info.absoluteFilePath();
        const QString csvPath = info.absolutePath() + QLatin1Char('/') + info.completeBaseName() + QStringLiteral(".csv");

        if (info.exists() || QFileInfo::exists(csvPath))
        {
            const QMessageBox::StandardButton answer = QMessageBox::question(
                this, QStringLiteral("确认覆盖"),
                QStringLiteral("以下文件已存在：\n%1\n%2\n\n是否覆盖？").arg(htmlPath, csvPath),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
            if (answer != QMessageBox::Yes) return;
        }

        QString error;
        if (!beamWriteCsvReport(m_Data, csvPath, error))
        {
            showMessage(error, true);
            QMessageBox::critical(this, QStringLiteral("导出失败"), error);
            return;
        }

        QString htmlError;
        if (!beamWriteHtmlReport(m_Data, htmlPath, htmlError))
        {
            showMessage(htmlError, true);
            QMessageBox::critical(this, QStringLiteral("导出失败"), htmlError);
            return;
        }

        m_Ui->lineEditPath->setText(htmlPath);
        showMessage(QStringLiteral("已保存到 %1").arg(htmlPath), false);
        QMessageBox::information(this, QStringLiteral("导出成功"),
                                 QStringLiteral("HTML 报告：\n%1\n\nCSV 数据：\n%2").arg(htmlPath, csvPath));
    }

    void BeamExportDialog::showMessage(const QString &text, bool error)
    {
        m_Ui->labelMessage->setStyleSheet(error ? QStringLiteral("color:#333333;")
                                                : QStringLiteral("color:#555555;"));
        m_Ui->labelMessage->setText(text);
    }

    QString BeamExportDialog::defaultPath() const
    {
        QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        if (dir.isEmpty()) dir = QDir::currentPath();

        const QString stamp = m_Data.analysisTime.isValid()
                                  ? m_Data.analysisTime.toString(QStringLiteral("yyyyMMdd-hhmmss"))
                                  : QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-hhmmss"));
        return QDir(dir).filePath(QStringLiteral("%1-%2.html").arg(m_Data.analysisName, stamp));
    }

}  // namespace GUI
