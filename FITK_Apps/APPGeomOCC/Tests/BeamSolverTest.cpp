// C++17 + Qt5Core，和 OperatorsModel/BeamSolver.cpp 一起编译。
// 参数为 OpenRadioss 安装目录（含 exec 子目录）。
#include "../OperatorsModel/BeamSolver.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <cmath>
#include <iostream>

namespace
{
    void check(bool ok, const QString& message)
    {
        if (!ok) throw message;
    }

    void checkCase(const QDir& root, const Beam::Input& in, Beam::LoadCase load,
                   double expectedMm, bool passes)
    {
        const auto r = BeamSolver::solveOne(in, load, root);
        check(r.nodeXMm.size() == 21 && r.nodeDownMm.size() == r.nodeXMm.size(),
              "缺少节点位移");
        check(std::abs(r.peakMm - expectedMm) < 0.0001, "最大挠度与简支梁基准值不符");
        check(r.peakXMm == in.L_mm / 2. && r.nodeDownMm.at(10) == r.peakMm,
              "对称工况最大挠度应在跨中");
        check(r.limitMm == in.limit_mm && r.passes == passes, "挠度判定错误");
        std::cout << load.P_N << " N, pair=" << load.symmetricPair << ", peak="
                  << r.peakMm << " mm, pass=" << r.passes << std::endl;
    }
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    if (app.arguments().size() != 2) return 2;
    const QDir root(app.arguments().at(1));
    try
    {
        // 基准梁 1200 × 30 × 50 mm。求解原梁不需要填写候选截面。
        Beam::Input in;
        checkCase(root, in, {1000., 600., false}, 0.576, true);
        checkCase(root, in, {1500., 600., false}, 0.864, false);
        checkCase(root, in, {1500., 300., true}, 0.594, true);
        in.original.h_mm = 60.;
        checkCase(root, in, {1500., 600., false}, 0.5, true);

        bool rejected = false;
        try { BeamSolver::solveOne(in, {1500., 700., true}, root); }
        catch (const QString& error) { rejected = error.contains("双堆"); }
        check(rejected, "双堆左侧位置超出跨中时应拒绝求解");

        QTemporaryDir empty;
        check(empty.isValid(), "临时目录创建失败");
        rejected = false;
        try { BeamSolver::solveOne(in, {1500., 600., false}, QDir(empty.path())); }
        catch (const QString& error) { rejected = error.contains("starter_win64.exe"); }
        check(rejected, "缺少求解器时应报告缺失的程序");
    }
    catch (const QString& error)
    {
        std::cerr << error.toUtf8().constData() << std::endl;
        return 1;
    }
    std::cout << "Beam solver checks passed" << std::endl;
    return 0;
}
