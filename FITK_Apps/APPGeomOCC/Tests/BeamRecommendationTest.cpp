// C++17 + Qt5Core + BeamRecommendation.cpp + BeamSolver.cpp.
// Supply the OpenRadioss directory to also run integration checks.
#include "../OperatorsModel/BeamSolver.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include "../OperatorsModel/BeamRecommendation.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
    void require(bool ok, const char* what)
    {
        if (!ok) throw std::runtime_error(what);
    }

    void near(double value, double target)
    {
        if (std::abs(value - target) <= 1.e-5) return;
        std::cerr << value << " != " << target << '\n';
        throw std::runtime_error("Numerical mismatch");
    }

    void invalid(const Beam::Input& in)
    {
        try { Beam::recommend(in); }
        catch (const std::invalid_argument&) { return; }
        throw std::runtime_error("Invalid batch accepted");
    }
}

void solverChecks(const QDir& root)
{
    Beam::Input in;
    in.cases = {{1500, 300, true}, {1500, 600}, {1000, 317}};
    in.candidates = {{30, 65}, {30, 50}, {30, 60}, {30, 55}, {30, 60}};
    const auto batch = Beam::recommendWithSolver(in, root);
    require(batch.best() && batch.original.worst == 1 && !batch.original.passes, "Worst case");
    const auto& best = *batch.best();
    require(best.worst == 1 && best.rows.size() == 3 && batch.ranked.size() == 5, "Incomplete batch");
    near(best.section.h_mm, 60.);
    near(batch.ranked.at(1).section.h_mm, 60.);
    near(batch.original.peak().peak_mm, .864);
    near(best.peak().peak_mm, .5);
    near(best.peak().left_N, 750.);
    near(batch.original.rows[0].right_N, 750.);
    std::cout.precision(10);
    std::cout << "Original " << batch.original.peak().peak_mm << " mm, recommended "
              << best.section.b_mm << " x " << best.section.h_mm << " mm, "
              << best.peak().peak_mm << " mm" << std::endl;
    Beam::Input beam = in;
    beam.original = best.section;
    for (int k : {0, 2})
    {
        const auto expected = BeamSolver::solveOne(beam, in.cases[k], root);
        const auto& row = best.rows.at(k);
        near(row.peak_mm, expected.peakMm);
        near(row.peak_x_mm, expected.peakXMm);
        near(row.stress_MPa, expected.maxAbsStressMPa);
        near(row.moment_Nmm, expected.maxAbsStressMPa * 2. * best.section.inertia() / best.section.h_mm);
        near(std::abs(row.stressAt(row.stressPeakX())), expected.maxAbsStressMPa);
        require(row.nodeXMm == expected.nodeXMm && row.nodeXMm.contains(in.cases[k].x_mm), "Wrong mesh");
        for (int i = 0; i < row.nodeXMm.size(); ++i)
        {
            near(row.deflectionAt(row.nodeXMm[i]), expected.nodeDownMm[i]);
            near(row.stressAt(row.nodeXMm[i]), expected.bottomStressMPa[i]);
            if (i == 0) continue;
            const double x = (row.nodeXMm[i-1] + row.nodeXMm[i]) / 2.;
            near(row.deflectionAt(x), (expected.nodeDownMm[i-1] + expected.nodeDownMm[i]) / 2.);
            near(row.stressAt(x), (expected.bottomStressMPa[i-1] + expected.bottomStressMPa[i]) / 2.);
        }
    }
    in.cases = {{1500, 600}};
    in.candidates = {{30, 50}, {30, 55}};
    require(!Beam::recommendWithSolver(in, root).best(), "No feasible candidate");
    in.candidates = {{30, 50}};
    in.limit_mm = .863999;
    require(Beam::recommendWithSolver(in, root).best() && !Beam::recommend(in).best(), "Solver must decide");
    auto reject = [&](const QDir& dir, const QString& why, const std::atomic_bool* stop = nullptr) {
        try { Beam::recommendWithSolver(in, dir, stop); }
        catch (const QString& e) { if (e.contains(why)) return; throw; }
        throw std::runtime_error("Partial result accepted");
    };
    QTemporaryDir empty;
    require(empty.isValid(), "Temporary directory");
    reject(QDir(empty.path()), "starter_win64.exe");
    const std::atomic_bool stop{true};
    reject(root, "输入已变化", &stop);
    in.cases.push_back({1500, 700, true});
    reject(root, "工况 2");
    in.cases.resize(1);
    in.E_MPa = 123456;
    reject(root, "预设材料");
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    if (argc == 2)
    {
        try { solverChecks(QDir(app.arguments().at(1))); }
        catch (const QString& error) { std::cerr << error.toUtf8().constData() << std::endl; return 1; }
        catch (const std::exception& error) { std::cerr << error.what() << std::endl; return 1; }
    }
    Beam::Input in;
    in.cases = {{1500, 600}, {500, 600}, {1000, 600}};
    in.candidates = {{30, 65}, {30, 50}, {30, 60}, {30, 55}};
    auto r = Beam::recommend(in);
    require(r.best() && r.original.worst == 0, "Worst case");
    near(r.original.rows[0].peak_mm, .864);
    near(r.original.rows[1].peak_mm, .288);
    near(r.original.rows[2].peak_mm, .576);
    near(r.best()->section.h_mm, 60);
    near(r.best()->peak().peak_mm, .5);
    near(r.best()->peak().stress_MPa, 25);
    near(r.best()->peak().moment_Nmm, 450000);
    near(r.best()->peak().left_N, 750);
    in.cases = {{1500, 300}};
    r = Beam::recommend(in);
    near(r.original.peak().peak_mm, .60373835);
    near(r.original.peak().peak_x_mm, 529.17960675);
    near(r.original.peak().center_mm, .594);
    near(r.original.peak().left_N, 1125);
    near(r.best()->section.h_mm, 55);
    in.cases = {{1500, 900}};
    r = Beam::recommend(in);
    near(r.original.peak().peak_x_mm, 670.82039325);
    near(r.original.peak().right_N, 1125);
    in.cases = {{1500, 290}};
    require(Beam::recommend(in).original.passes, "290 mm");
    in.cases = {{1500, 300, true}};
    r = Beam::recommend(in);
    near(r.original.peak().peak_mm, .594);
    near(r.original.peak().peak_x_mm, 600);
    near(r.original.peak().right_N, 750);
    near(r.best()->section.h_mm, 50);
    in.cases = {{1500, 0}};
    near(Beam::recommend(in).original.peak().peak_mm, 0);
    in.cases = {{1000, 600}};
    // Compare the continuous profiles to the independent critical values.
    for (Beam::LoadCase load : {Beam::LoadCase{1500, 600}, {1500, 300}, {1500, 900},
                               {1500, 300, true}, {1500, 0}, {1500, 1200}, {1500, 600, true}})
    {
        in.cases = {load};
        const auto batch = Beam::recommend(in);
        for (const auto& check : batch.ranked)
        {
            auto station = [&](double x) {
                return Beam::atPosition(in.L_mm, in.E_MPa, check.section, load, x);
            };
            const auto& response = check.peak();
            near(station(0).deflection_mm, 0.);
            near(station(1200).moment_Nmm, 0.);
            near(station(600).deflection_mm, response.center_mm);
            near(station(response.peak_x_mm).deflection_mm, response.peak_mm);
            near(station(load.x_mm).moment_Nmm, response.moment_Nmm);
            near(station(load.x_mm).stress_MPa, response.stress_MPa);
            if (load.symmetricPair) near(station(600).moment_Nmm, response.moment_Nmm);
            for (int x = 0; x <= 1200; x += 7)
            {
                const auto p = station(x);
                require(p.deflection_mm <= response.peak_mm + 1.e-8, "Curve exceeds peak");
                auto mirror = load;
                if (!load.symmetricPair) mirror.x_mm = in.L_mm - load.x_mm;
                near(Beam::atPosition(in.L_mm, in.E_MPa, check.section, mirror, in.L_mm - x).deflection_mm,
                     p.deflection_mm);
            }
        }
    }
    in.cases = {{1000, 600}};
    in.limit_mm = .576;
    require(Beam::recommend(in).original.passes, "Equality");
    in.limit_mm = .575999995;
    r = Beam::recommend(in);
    require(r.original.passes && Beam::marginMm(r.original.peak().peak_mm, in.limit_mm) == 0.,
            "Accepted tolerance must not produce a negative margin");
    require(Beam::marginMm(.576, .57599998) < 0., "Do not hide an actual violation");
    near(Beam::marginMm(.5, .6), .1);
    in.limit_mm = .5759;
    require(!Beam::recommend(in).original.passes, "Do not round");
    in.cases.push_back({1500, 600});
    in.candidates = {{30, 50}, {30, 55}};
    require(!Beam::recommend(in).best(), "No feasible candidate");
    in.candidates = {{40, 60}, {20, 70}};
    near(Beam::recommend(in).best()->section.b_mm, 20);
    auto bad = in; bad.cases.clear(); invalid(bad);
    bad = in; bad.candidates.clear(); invalid(bad);
    bad = in; bad.cases[0].x_mm = 1201; invalid(bad);
    bad = in; bad.cases[0].x_mm = -1; invalid(bad);
    bad = in; bad.cases[0] = {1500, 700, true}; invalid(bad);
    bad = in; bad.cases[0].P_N = 0; invalid(bad);
    bad = in; bad.candidates[0].h_mm = -1; invalid(bad);
    bad = in; bad.original.b_mm = 0; invalid(bad);
    bad = in; bad.E_MPa = std::numeric_limits<double>::infinity(); invalid(bad);
    bad = in; bad.L_mm = 0; invalid(bad);
    bad = in; bad.limit_mm = std::nan(""); invalid(bad);
    std::cout << "Beam recommendation checks passed\n";
}
