#pragma once

#include "BeamRecommendation.h"
#include <QWidget>

class QLabel;
class QwtPlotMarker;
namespace Plot { class FITKXYPlotWindow; }

namespace GUI
{
    // Own a snapshot of one checked case, independent of any geometry object.
    class BeamProfile final : public QWidget
    {
    public:
        enum Metric { Deflection, Moment, Stress };
        explicit BeamProfile(QWidget* parent = nullptr);
        void setCase(const Beam::Input& input, const Beam::Check& check, int index);
        void setMetric(Metric value);
        void clear();

    protected:
        bool eventFilter(QObject* watched, QEvent* event) override;

    private:
        void resetSeries();
        void refresh();
        void showValue(double x = -1.);
        double valueAt(double x) const;
        Plot::FITKXYPlotWindow* chart;
        QLabel* caption;
        QLabel* readout;
        QwtPlotMarker* point = nullptr;
        bool valid = false;
        Metric metric = Deflection;
        double plotMin = 0., plotMax = 0.;
        double span = 0., limit = 0.;
        Beam::Section section;
        Beam::LoadCase load;
        Beam::Response response{};
    };
}
