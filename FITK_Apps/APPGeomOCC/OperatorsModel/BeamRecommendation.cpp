#include "BeamRecommendation.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Beam
{
    namespace
    {
        bool positive(double x) { return std::isfinite(x) && x > 0.; }

        // Euler-Bernoulli, solid rectangular section, free end rotations, vertical
        // point forces only. Work on the nearer half, then reflect the peak.
        Response solve(const Input& in, Section s, LoadCase c)
        {
            const double L = in.L_mm, P = c.P_N;
            const double a = (std::min)(c.x_mm, L - c.x_mm);
            const double EI = in.E_MPa * s.inertia();
            const double mid = L / 2.;
            const double center = P * a * (3. * L * L - 4. * a * a) / (48. * EI);
            // On the long side w(t) = Pa t (L²-a²-t²)/(6 L EI),
            // t measured from the remote support. Set dw/dt=0 for the exact peak.
            const double t = std::sqrt((L * L - a * a) / 3.);
            const double peak = c.symmetricPair ? center : P * a * t * t * t / (3. * L * EI);
            const double x = (c.symmetricPair || a == mid || a == 0.) ? mid
                : (c.x_mm < mid ? L - t : t);
            const double left = c.symmetricPair ? P / 2. : P * ((L - c.x_mm) / L);
            const double right = c.symmetricPair ? P / 2. : P * (c.x_mm / L);
            const double M = c.symmetricPair ? P * a / 2. : P * a * ((L - a) / L);
            const double stress = M * s.h_mm / (2. * s.inertia());
            if (!positive(EI) || !std::isfinite(peak) || !std::isfinite(center)
                || !std::isfinite(x) || !std::isfinite(stress) || !std::isfinite(M)
                || (a > 0. && (!positive(peak) || !positive(center) || !positive(stress))))
                throw std::overflow_error("Numerical range exceeded");
            return {peak, x, center, left, right, M, stress};
        }

        Check check(const Input& in, Section s)
        {
            if (!positive(s.b_mm) || !positive(s.h_mm) || !positive(s.area()) || !positive(s.inertia()))
                throw std::invalid_argument("Invalid section");
            Check result;
            result.section = s;
            for (const auto& c : in.cases)
            {
                result.rows.push_back(solve(in, s, c));
                if (result.rows.back().peak_mm > result.peak().peak_mm)
                    result.worst = static_cast<int>(result.rows.size()) - 1;
            }
            result.passes = withinLimit(result.peak().peak_mm, in.limit_mm);
            return result;
        }
    }

    Station atPosition(double L, double E, Section s, LoadCase load, double x)
    {
        if (!std::isfinite(x) || x < 0. || x > L) throw std::out_of_range("Station outside span");
        // Evaluate each point load on the appropriate side of the cut.
        // u and v measure the distances from the cut and force to opposite ends.
        double deflection = 0., moment = 0.;
        auto addForce = [&](double a, double force) {
            const double u = x <= a ? x : L - x;
            const double v = x <= a ? L - a : a;
            const double m = force * (v / L) * u;
            moment += m;
            deflection += m * ((L - v) * (L + v) - u * u) / (6. * E * s.inertia());
        };
        if (load.symmetricPair)
        {
            addForce(load.x_mm, load.P_N / 2.);
            addForce(L - load.x_mm, load.P_N / 2.);
        }
        else addForce(load.x_mm, load.P_N);
        return {deflection, moment, moment * s.h_mm / (2. * s.inertia())};
    }

    Result recommend(const Input& in)
    {
        if (!positive(in.L_mm) || !positive(in.E_MPa) || !positive(in.limit_mm)
            || in.cases.empty() || in.candidates.empty())
            throw std::invalid_argument("Invalid beam or empty batch");
        for (const auto& c : in.cases)
            if (!positive(c.P_N) || !std::isfinite(c.x_mm) || c.x_mm < 0. || c.x_mm > in.L_mm
                || (c.symmetricPair && c.x_mm > in.L_mm / 2.))
                throw std::invalid_argument("Invalid load or position");

        Result result;
        result.original = check(in, in.original);
        for (const auto& s : in.candidates)
            result.ranked.push_back(check(in, s));
        std::stable_sort(result.ranked.begin(), result.ranked.end(), [](const Check& a, const Check& b) {
            if (a.passes != b.passes) return a.passes;
            if (a.section.area() != b.section.area()) return a.section.area() < b.section.area();
            return a.peak().peak_mm < b.peak().peak_mm;
        });
        return result;
    }
}
