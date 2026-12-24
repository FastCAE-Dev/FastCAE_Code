#pragma once

#include <vector>
#include <atomic>
#include <QVector>

class QDir;

namespace Beam
{
    struct Section
    {
        double b_mm = 30.0;
        double h_mm = 50.0;
        double area() const { return b_mm * h_mm; }
        double inertia() const { return area() * h_mm * h_mm / 12.; }
    };

    // P_N is the total force on this beam. A pair shares it equally at x and L-x.
    struct LoadCase
    {
        double P_N = 1500.0;
        double x_mm = 600.0;
        bool symmetricPair = false;
    };

    struct Input
    {
        double L_mm = 1200.0;
        Section original;
        double E_MPa = 200000.0;
        double limit_mm = 0.6;
        std::vector<LoadCase> cases;
        std::vector<Section> candidates;
    };

    inline bool withinLimit(double peak_mm, double limit_mm) { return peak_mm <= limit_mm + 1.e-8; }

    // A negative margin inside the acceptance tolerance is displayed as zero.
    inline double marginMm(double peak_mm, double limit_mm)
    {
        const double margin = limit_mm - peak_mm;
        return margin < 0. && withinLimit(peak_mm, limit_mm) ? 0. : margin;
    }

    struct Response
    {
        double peak_mm, peak_x_mm, center_mm;
        double left_N, right_N, moment_Nmm, stress_MPa;
        QVector<double> nodeXMm, nodeDownMm, bottomStressMPa;
        double deflectionAt(double x_mm) const;
        double stressAt(double x_mm) const;
        double stressPeakX() const;
    };

    // Analytical results at a section x measured from the left support.
    struct Station
    {
        double deflection_mm, moment_Nmm, stress_MPa;
    };

    // Pass a section and a case already validated by recommend().
    Station atPosition(double L_mm, double E_MPa, Section section, LoadCase load, double x_mm);

    struct Check
    {
        Section section;
        std::vector<Response> rows;
        int worst = 0;
        bool passes = false;
        const Response& peak() const { return rows.at(worst); }
    };

    struct Result
    {
        Check original;
        std::vector<Check> ranked;
        const Check* best() const
        {
            return ranked.empty() || !ranked.front().passes ? nullptr : &ranked.front();
        }
    };

    // Independent of the manual entry UI. Invalid/incomplete batches throw.
    Result recommend(const Input& input);

    // 尺寸推荐在工作线程中逐组求解，失败或输入变化时整批作废。
    Result recommendWithSolver(const Input& input, const QDir& root,
                               const std::atomic_bool* cancelled = nullptr);
}
