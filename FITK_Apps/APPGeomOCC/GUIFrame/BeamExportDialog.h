/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

/**
 * @file   BeamExportDialog.h
 * @brief  导出分析报告对话框。
 *         显示本次分析的参数与结论，并提供 CSV 保存入口。
 */

#ifndef __BEAMEXPORTDIALOG_H__
#define __BEAMEXPORTDIALOG_H__

#include "GUIFrameAPI.h"

#include <QDialog>

#include "BeamAnalysisData.h"

namespace Ui
{
    class BeamExportDialog;
}

namespace GUI
{
    class GUIFRAMEAPI BeamExportDialog : public QDialog
    {
        Q_OBJECT

    public:
        /**
         * @brief  构造函数。
         * @param  data：与界面共用的一次分析数据
         */
        explicit BeamExportDialog(const BeamAnalysisData &data, QWidget *parent = nullptr);
        ~BeamExportDialog();

    private slots:
        /**
         * @brief  选择保存位置。
         */
        void browsePath();

        /**
         * @brief  执行导出。
         */
        void exportReport();

    private:
        /**
         * @brief  用分析数据填充界面。
         */
        void fillData();

        /**
         * @brief  显示提示信息。
         * @param  text：提示内容
         * @param  error：是否为错误提示
         */
        void showMessage(const QString &text, bool error);

        /**
         * @brief  生成默认保存路径。
         */
        QString defaultPath() const;

    private:
        Ui::BeamExportDialog *m_Ui{};
        BeamAnalysisData m_Data;
    };

}  // namespace GUI

#endif  // __BEAMEXPORTDIALOG_H__
