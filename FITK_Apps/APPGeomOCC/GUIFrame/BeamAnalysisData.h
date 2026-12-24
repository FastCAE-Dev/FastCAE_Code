/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

/**
 * @file   BeamAnalysisData.h
 * @brief  横梁分析数据、判定与推荐。
 *         界面、计算与导出共用同一份数据，避免导出结果与界面显示不一致。
 */

#ifndef __BEAMANALYSISDATA_H__
#define __BEAMANALYSISDATA_H__

#include "GUIFrameAPI.h"

#include <QDateTime>
#include <QList>
#include <QString>

namespace GUI
{
    /**
     * @brief  单组结果的数据来源。
     */
    enum class BeamRowSource
    {
        Analytic,
        Solver
    };

    /**
     * @brief  单组计算结果：某个候选截面在某档载荷下的响应。
     */
    struct BeamResultRow
    {
        double loadN = 0.0;
        double heightMm = 0.0;
        double deflectionMm = 0.0;
        double peakXMm = 0.0;    // 最大挠度所在位置
        bool passed = false;     // 是否满足挠度限值
        BeamRowSource source = BeamRowSource::Analytic;
        // 截面角色：原梁、候选，或两者相同截面时的「原梁（兼候选）」。
        QString roleText = QStringLiteral("候选");
    };

    /**
     * @brief  报告中附带的一张三维云图。
     */
    struct BeamReportImage
    {
        double loadN = 0.0;      // 所属工况载荷
        QString fieldText;       // 应力云图 / 挠度云图
        QString path;            // 临时 PNG 文件路径
        QString caption;         // 图注
    };

    /**
     * @brief  计算任务状态。只有 Ready 状态允许导出。
     */
    enum class BeamJobState
    {
        NotRun,
        Running,
        Ready,
        Stale,
        Failed
    };

    /**
     * @brief  一次横梁分析的全部数据。
     */
    struct BeamAnalysisData
    {
        // 基本信息。
        QString analysisName;
        QString modelName;
        QString jobId;
        QString softwareVersion;
        QDateTime analysisTime;

        // 设计参数。
        QString material;
        double lengthMm = 0.0;
        double widthMm = 0.0;
        double originHeightMm = 0.0;
        double elasticModulusMPa = 0.0;
        double allowableDeflectionMm = 0.0;

        // 载荷信息。
        QString supportType;
        QString loadType;
        QString loadDirection;
        QList<int> loadValuesN;
        int currentLoadIndex = 0;

        // 结果。
        QList<double> candidateHeightsMm;
        QList<BeamResultRow> results;
        BeamJobState state = BeamJobState::NotRun;

        // 随报告导出的三维云图；imageNote 说明未生成云图的原因。
        QList<BeamReportImage> images;
        QString imageNote;

        // 数据来源统计，用于报告与界面说明。
        int solvedRowCount = 0;

        /**
         * @brief  求解结果的组数。
         */
        int resultCount() const { return results.size(); }
    };

    /**
     * @brief  状态的中文说明，用于提示用户为何不能导出。
     */
    QString beamJobStateText(BeamJobState state);

    /**
     * @brief  当前查看的载荷值。
     */
    double beamCurrentLoadN(const BeamAnalysisData &data);

    /**
     * @brief  尺寸显示：整数直接显示，其余保留两位小数。
     */
    QString beamFormatSize(double value);

    /**
     * @brief  下弯量显示：固定四位小数。
     */
    QString beamFormatDeflection(double value);

    /**
     * @brief  差额显示：常规保留三位小数，微小值增加位数，避免出现“超出 0.000”。
     */
    QString beamFormatDifference(double value);

    /**
     * @brief  是否满足允许下弯量，含 1e-8 mm 数值容差。
     */
    GUIFRAMEAPI bool beamWithinLimit(double deflectionMm, double allowableMm);

    /**
     * @brief  查询某档载荷某个候选高度的下弯量。
     * @return 找到返回 true
     */
    bool beamFindDeflection(const BeamAnalysisData &data, double loadN, double heightMm, double &deflectionMm);

    /**
     * @brief  查询某档载荷某个候选高度的完整结果行。
     * @return 找到返回 true
     */
    bool beamFindRow(const BeamAnalysisData &data, double loadN, double heightMm, BeamResultRow &row);

    /**
     * @brief  数据来源的中文说明。
     */
    QString beamRowSourceText(BeamRowSource source);

    /**
     * @brief  当前载荷下满足要求的最小候选高度。
     * @return 无合格方案返回 -1
     */
    int beamRecommendedHeight(const BeamAnalysisData &data, double loadN);

    /**
     * @brief  三档载荷全部满足要求的最小候选高度。
     * @return 无共同方案返回 -1
     */
    int beamCommonRecommendedHeight(const BeamAnalysisData &data);

    /**
     * @brief  生成推荐理由文字。
     */
    QString beamRecommendationReason(const BeamAnalysisData &data, double loadN);

    /**
     * @brief  生成演示用样例数据。
     *         计算模块接入前，供导出功能单独联调；数值与功能点文档样例一致。
     */
    GUIFRAMEAPI BeamAnalysisData beamCreateDemoAnalysis();

}  // namespace GUI

#endif  // __BEAMANALYSISDATA_H__
