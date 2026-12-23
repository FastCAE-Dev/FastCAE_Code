/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

#include "BeamAnalysisData.h"

#include <QtMath>

#include <algorithm>

namespace
{
    // 判定限值时允许的数值计算容差，单位 mm。
    constexpr double kLimitToleranceMm = 1e-8;
    // 匹配载荷与候选高度时使用的容差，避免浮点比较失效。
    constexpr double kMatchTolerance = 1e-9;

    bool sameValue(double a, double b)
    {
        return qAbs(a - b) < kMatchTolerance;
    }
}

namespace GUI
{
    QString beamJobStateText(BeamJobState state)
    {
        switch (state)
        {
        case BeamJobState::NotRun:  return QStringLiteral("尚未计算");
        case BeamJobState::Running: return QStringLiteral("计算进行中");
        case BeamJobState::Ready:   return QStringLiteral("计算完成");
        case BeamJobState::Stale:   return QStringLiteral("结果已过期");
        case BeamJobState::Failed:  return QStringLiteral("计算失败");
        }
        return QStringLiteral("状态未知");
    }

    double beamCurrentLoadN(const BeamAnalysisData &data)
    {
        if (data.loadValuesN.isEmpty()) return 0.0;
        const int index = qBound(0, data.currentLoadIndex, data.loadValuesN.size() - 1);
        return static_cast<double>(data.loadValuesN.at(index));
    }

    QString beamFormatSize(double value)
    {
        if (qAbs(value - qRound64(value)) < 1e-6) return QString::number(qRound64(value));
        return QString::number(value, 'f', 2);
    }

    QString beamFormatDeflection(double value)
    {
        return QString::number(value, 'f', 4);
    }

    QString beamFormatDifference(double value)
    {
        if (qAbs(value) < 1e-12) return QStringLiteral("0.000");
        if (qAbs(value) < 1e-3) return QString::number(value, 'f', 6);
        return QString::number(value, 'f', 3);
    }

    bool beamWithinLimit(double deflectionMm, double allowableMm)
    {
        return deflectionMm <= allowableMm + kLimitToleranceMm;
    }

    bool beamFindDeflection(const BeamAnalysisData &data, double loadN, double heightMm, double &deflectionMm)
    {
        for (const BeamResultRow &row : data.results)
        {
            if (sameValue(row.loadN, loadN) && sameValue(row.heightMm, heightMm))
            {
                deflectionMm = row.deflectionMm;
                return true;
            }
        }
        return false;
    }

    bool beamFindRow(const BeamAnalysisData &data, double loadN, double heightMm, BeamResultRow &row)
    {
        for (const BeamResultRow &item : data.results)
        {
            if (sameValue(item.loadN, loadN) && sameValue(item.heightMm, heightMm))
            {
                row = item;
                return true;
            }
        }
        return false;
    }

    QString beamRowSourceText(BeamRowSource source)
    {
        return source == BeamRowSource::Solver ? QStringLiteral("OpenRadioss 求解")
                                               : QStringLiteral("解析解");
    }

    int beamRecommendedHeight(const BeamAnalysisData &data, double loadN)
    {
        QList<double> heights = data.candidateHeightsMm;
        std::sort(heights.begin(), heights.end());

        for (double height : heights)
        {
            double deflection = 0.0;
            if (!beamFindDeflection(data, loadN, height, deflection)) continue;
            if (beamWithinLimit(deflection, data.allowableDeflectionMm)) return qRound(height);
        }
        return -1;
    }

    int beamCommonRecommendedHeight(const BeamAnalysisData &data)
    {
        QList<double> heights = data.candidateHeightsMm;
        std::sort(heights.begin(), heights.end());

        for (double height : heights)
        {
            bool allPassed = true;
            for (int load : data.loadValuesN)
            {
                double deflection = 0.0;
                if (!beamFindDeflection(data, static_cast<double>(load), height, deflection))
                {
                    allPassed = false;
                    break;
                }
                if (!beamWithinLimit(deflection, data.allowableDeflectionMm))
                {
                    allPassed = false;
                    break;
                }
            }
            if (allPassed) return qRound(height);
        }
        return -1;
    }

    QString beamRecommendationReason(const BeamAnalysisData &data, double loadN)
    {
        QList<double> heights = data.candidateHeightsMm;
        std::sort(heights.begin(), heights.end());

        const int recommended = beamRecommendedHeight(data, loadN);
        if (recommended < 0)
            return QStringLiteral("允许下弯量 %1 mm 下，四种候选截面均超出限值。")
                .arg(beamFormatDeflection(data.allowableDeflectionMm));

        // 找出推荐高度以下最接近的、不满足要求的截面，说明它为何落选。
        QString lowerText;
        double lowerHeight = -1.0;
        double lowerDeflection = 0.0;
        for (double height : heights)
        {
            if (height >= recommended - kMatchTolerance) break;
            double deflection = 0.0;
            if (!beamFindDeflection(data, loadN, height, deflection)) continue;
            if (!beamWithinLimit(deflection, data.allowableDeflectionMm))
            {
                lowerHeight = height;
                lowerDeflection = deflection;
            }
        }
        if (lowerHeight > 0.0)
        {
            const double over = lowerDeflection - data.allowableDeflectionMm;
            lowerText = QStringLiteral("%1 mm 超出 %2 mm；")
                            .arg(beamFormatSize(lowerHeight))
                            .arg(beamFormatDifference(over));
        }

        double recommendedDeflection = 0.0;
        beamFindDeflection(data, loadN, recommended, recommendedDeflection);
        const double margin = data.allowableDeflectionMm - recommendedDeflection;

        QString higherText;
        for (double height : heights)
        {
            if (height <= recommended + kMatchTolerance) continue;
            higherText = QStringLiteral("%1 mm 虽然也满足要求，但用料更多。")
                             .arg(beamFormatSize(height));
            break;
        }

        return QStringLiteral("%1推荐 %2 mm，剩余 %3 mm。%4")
            .arg(lowerText)
            .arg(beamFormatSize(recommended))
            .arg(beamFormatDifference(margin))
            .arg(higherText);
    }

    BeamAnalysisData beamCreateDemoAnalysis()
    {
        BeamAnalysisData data;
        const QDateTime now = QDateTime::currentDateTime();

        data.analysisName = QStringLiteral("横梁挠度校核");
        data.modelName = QStringLiteral("Box-1");
        data.jobId = now.toString(QStringLiteral("yyyyMMdd-hhmmss"));
        data.softwareVersion = QStringLiteral("FastCAE 几何建模 v1.0.0（课程版）");
        data.analysisTime = now;

        data.material = QStringLiteral("钢材");
        data.lengthMm = 1200.0;
        data.widthMm = 30.0;
        data.originHeightMm = 50.0;
        data.elasticModulusMPa = 200000.0;
        data.allowableDeflectionMm = 0.6;

        data.supportType = QStringLiteral("两端简支");
        data.loadType = QStringLiteral("集中载荷");
        data.loadDirection = QStringLiteral("竖直向下（Z 轴负方向）");
        data.loadValuesN = { 500, 1000, 1500 };
        data.currentLoadIndex = 2;

        data.candidateHeightsMm = { 50.0, 55.0, 60.0, 65.0 };

        // 计算模块接入前，用解析解提供与验收表一致的样例结果：
        // 惯性矩 I = b*h^3/12，跨中下弯量 delta = P*L^3/(48*E*I)。
        for (double height : data.candidateHeightsMm)
        {
            const double inertia = data.widthMm * qPow(height, 3) / 12.0;
            for (int load : data.loadValuesN)
            {
                const double deflection = static_cast<double>(load) * qPow(data.lengthMm, 3)
                                          / (48.0 * data.elasticModulusMPa * inertia);
                BeamResultRow row;
                row.loadN = static_cast<double>(load);
                row.heightMm = height;
                row.deflectionMm = deflection;
                row.peakXMm = data.lengthMm / 2.0;
                row.passed = beamWithinLimit(deflection, data.allowableDeflectionMm);
                row.source = BeamRowSource::Analytic;
                row.roleText = qFuzzyCompare(height, data.originHeightMm)
                                   ? QStringLiteral("原梁（兼候选）")
                                   : QStringLiteral("候选");
                data.results.append(row);
            }
        }

        data.state = BeamJobState::Ready;
        return data;
    }

}  // namespace GUI
