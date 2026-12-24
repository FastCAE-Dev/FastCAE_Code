/*
针对横梁的求解器后端调用，后端声明
*/
#pragma once

#include "BeamRecommendation.h"
#include <QDir>
#include <QVector>

namespace BeamSolver
{
    // 每个工况返回一份结果。横坐标从左端起算，向下挠度为正。
    struct Result
    {
        double peakMm = 0.0;     // 最大节点挠度
        double peakXMm = 0.0;    // 最大节点挠度所在位置
        double limitMm = 0.0;    // 挠度限值
        bool passes = false;     // 是否满足挠度要求

        // 保留各节点的数据，供后续绘制挠度云图。
        QVector<double> nodeXMm;
        QVector<double> nodeDownMm;

        // 梁下缘弯曲正应力，拉为正。上缘取相反数，中性轴为零。
        QVector<double> bottomStressMPa;
        double maxAbsStressMPa = 0.;
    };

    // 从工作线程调用。root 为 OpenRadioss 安装目录，失败时抛出 QString。
    Result solveOne(const Beam::Input& in, const Beam::LoadCase& load, const QDir& root);
}
