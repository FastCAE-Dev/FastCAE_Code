#include "BeamRecommendation.h"
#include "BeamSolver.h"
#include <map>
#include <utility>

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

        void validateSection(Section s)
        {
            if (!positive(s.b_mm) || !positive(s.h_mm) || !positive(s.area()) || !positive(s.inertia()))
                throw std::invalid_argument("Invalid section");
        }

        double interpolate(const QVector<double>& xs, const QVector<double>& ys, double x)
        {
            if (xs.isEmpty() || xs.size() != ys.size() || !std::isfinite(x)
                || x < xs.first() || x > xs.last())
                throw std::out_of_range("Invalid station or missing solver data");
            const int i = int(std::lower_bound(xs.cbegin(), xs.cend(), x) - xs.cbegin());
            if (xs[i] == x) return ys[i];
            const double t = (x - xs[i - 1]) / (xs[i] - xs[i - 1]);
            return ys[i - 1] + t * (ys[i] - ys[i - 1]);
        }

        Check check(const Input& in, Section s, const QDir* root, const std::atomic_bool* cancelled)
        {
            Check result;
            result.section = s;
            result.passes = true;
            Input beam;
            beam.L_mm = in.L_mm;
            beam.original = s;
            beam.E_MPa = in.E_MPa;
            beam.limit_mm = in.limit_mm;
            for (const auto& load : in.cases)
            {
                if (cancelled && cancelled->load()) throw QString("输入已变化，请重新计算。");
                if (root)
                {
                    try
                    {
                        const auto nodes = BeamSolver::solveOne(beam, load, *root);
                        Response r{};
                        r.nodeXMm = nodes.nodeXMm;
                        r.nodeDownMm = nodes.nodeDownMm;
                        r.bottomStressMPa = nodes.bottomStressMPa;
                        r.peak_mm = nodes.peakMm;
                        r.peak_x_mm = nodes.peakXMm;
                        r.center_mm = r.deflectionAt(in.L_mm / 2.);
                        r.stress_MPa = nodes.maxAbsStressMPa;
                        r.moment_Nmm = r.stress_MPa * (2. * s.inertia() / s.h_mm);
                        // 当前求解器未返回支座反力，按简支梁静力平衡计算。
                        r.left_N = load.symmetricPair ? load.P_N / 2. : load.P_N * ((in.L_mm - load.x_mm) / in.L_mm);
                        r.right_N = load.symmetricPair ? load.P_N / 2. : load.P_N * (load.x_mm / in.L_mm);
                        result.rows.push_back(std::move(r));
                        result.passes = result.passes && nodes.passes;
                    }
                    catch (const QString& error)
                    {
                        throw QString("截面 %1 × %2 mm，工况 %3 求解失败。%4")
                            .arg(s.b_mm).arg(s.h_mm).arg(int(result.rows.size()) + 1).arg(error);
                    }
                }
                else
                {
                    result.rows.push_back(solve(in, s, load));
                    result.passes = result.passes && withinLimit(result.rows.back().peak_mm, in.limit_mm);
                }
                if (result.rows.back().peak_mm > result.peak().peak_mm)
                    result.worst = int(result.rows.size()) - 1;
            }
            return result;
        }
    }

    double Response::deflectionAt(double x) const { return interpolate(nodeXMm, nodeDownMm, x); }
    double Response::stressAt(double x) const { return interpolate(nodeXMm, bottomStressMPa, x); }

    double Response::stressPeakX() const
    {
        const auto it = std::max_element(bottomStressMPa.cbegin(), bottomStressMPa.cend(),
            [](double a, double b) { return std::abs(a) < std::abs(b); });
        return nodeXMm.at(int(it - bottomStressMPa.cbegin()));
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

    static Result evaluate(const Input& in, const QDir* root, const std::atomic_bool* cancelled)
    {
        if (!positive(in.L_mm) || !positive(in.E_MPa) || !positive(in.limit_mm)
            || in.cases.empty() || in.candidates.empty())
            throw std::invalid_argument("Invalid beam or empty batch");
        validateSection(in.original);
        for (const auto& s : in.candidates) validateSection(s);
        for (size_t i = 0; i < in.cases.size(); ++i)
        {
            const auto& c = in.cases[i];
            if (!positive(c.P_N) || !std::isfinite(c.x_mm) || c.x_mm < 0. || c.x_mm > in.L_mm
                || (c.symmetricPair && c.x_mm > in.L_mm / 2.)
                || (root && (c.x_mm == 0. || c.x_mm == in.L_mm)))
            {
                if (root) throw QString("请检查工况 %1 的载荷，载荷应在两支座之间。双堆请填写左侧位置。").arg(int(i) + 1);
                throw std::invalid_argument("Invalid load or position");
            }
        }

        Result result;
        result.original = check(in, in.original, root, cancelled);
        // 仅在本批输入内复用相同截面，保留候选表的每一行。
        result.ranked.reserve(in.candidates.size());
        std::map<std::pair<double, double>, const Check*> solved;
        solved[{in.original.b_mm, in.original.h_mm}] = &result.original;
        for (const auto& s : in.candidates)
        {
            auto& cached = solved[{s.b_mm, s.h_mm}];
            if (cached) result.ranked.push_back(*cached);
            else
            {
                result.ranked.push_back(check(in, s, root, cancelled));
                cached = &result.ranked.back();
            }
        }
        if (cancelled && cancelled->load()) throw QString("输入已变化，请重新计算。");
        std::stable_sort(result.ranked.begin(), result.ranked.end(), [](const Check& a, const Check& b) {
            if (a.passes != b.passes) return a.passes;
            if (a.section.area() != b.section.area()) return a.section.area() < b.section.area();
            return a.peak().peak_mm < b.peak().peak_mm;
        });
        return result;
    }

    Result recommend(const Input& in)
    {
        return evaluate(in, nullptr, nullptr);
    }

    Result recommendWithSolver(const Input& in, const QDir& root, const std::atomic_bool* cancelled)
    {
        return evaluate(in, &root, cancelled);
    }
}
