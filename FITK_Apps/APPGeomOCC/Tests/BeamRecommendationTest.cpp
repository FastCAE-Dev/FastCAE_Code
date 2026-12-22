// Compile with ../OperatorsModel/BeamRecommendation.cpp (C++17).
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

int main()
{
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
