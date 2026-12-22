#pragma once

#include "BeamRecommendation.h"
#include <QWidget>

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
        void paintEvent(QPaintEvent*) override;
        void mouseMoveEvent(QMouseEvent* event) override;
        void leaveEvent(QEvent*) override;

    private:
        QRectF plotArea() const;
        double valueAt(double x) const;
        bool valid = false;
        Metric metric = Deflection;
        double span = 0., modulus = 0., limit = 0., cursor = -1.;
        Beam::Section section;
        Beam::LoadCase load;
        Beam::Response response{};
    };
}
