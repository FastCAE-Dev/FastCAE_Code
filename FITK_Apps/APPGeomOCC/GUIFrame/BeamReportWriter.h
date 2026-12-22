/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

/**
 * @file   BeamReportWriter.h
 * @brief  横梁分析报告导出。
 *         只依赖数据本身，不依赖界面，便于单独测试。
 */

#ifndef __BEAMREPORTWRITER_H__
#define __BEAMREPORTWRITER_H__

#include <QString>

namespace GUI
{
    struct BeamAnalysisData;

    /**
     * @brief  生成 UTF-8 CSV 报告。
     *         文件带 BOM，Excel 直接打开中文不乱码；一行表头加每组结果一行。
     * @param  data：本次分析数据
     * @param  path：保存路径
     * @param  error：失败原因[输出]
     * @return 成功返回 true
     */
    bool beamWriteCsvReport(const BeamAnalysisData &data, const QString &path, QString &error);

}  // namespace GUI

#endif  // __BEAMREPORTWRITER_H__
