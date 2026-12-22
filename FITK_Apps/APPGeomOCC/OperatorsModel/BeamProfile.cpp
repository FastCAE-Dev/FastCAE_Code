#include "BeamProfile.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

namespace
{
    const QColor ink("#17394b"), muted("#4c6679"), teal("#00796f"), orange("#b64919");
    QString fmt(double v, int digits = 5) { return QString::number(v, 'g', digits); }
}

namespace GUI
{
    BeamProfile::BeamProfile(QWidget* parent) : QWidget(parent)
    {
        setObjectName("beamProfile");
        setMouseTracking(true);
        setMinimumHeight(208);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    }

    void BeamProfile::setCase(const Beam::Input& input, const Beam::Check& check, int index)
    {
        span = input.L_mm;
        modulus = input.E_MPa;
        limit = input.limit_mm;
        section = check.section;
        load = input.cases.at(index);
        response = check.rows.at(index);
        valid = true;
        cursor = -1.;
        update();
    }

    void BeamProfile::setMetric(Metric value)
    {
        metric = value;
        cursor = -1.;
        update();
    }

    void BeamProfile::clear()
    {
        valid = false;
        cursor = -1.;
        update();
    }

    QRectF BeamProfile::plotArea() const
    {
        return QRectF(26., 52., width() - 52., height() - 113.);
    }

    void BeamProfile::mouseMoveEvent(QMouseEvent* event)
    {
        if (!valid) return;
        const auto area = plotArea();
        cursor = std::clamp((event->localPos().x() - area.left()) / area.width(), 0., 1.);
        update();
    }

    void BeamProfile::leaveEvent(QEvent*)
    {
        cursor = -1.;
        update();
    }

    double BeamProfile::valueAt(double x) const
    {
        const auto point = Beam::atPosition(span, modulus, section, load, x);
        if (metric == Moment) return point.moment_Nmm;
        if (metric == Stress) return point.stress_MPa;
        return point.deflection_mm;
    }

    void BeamProfile::paintEvent(QPaintEvent*)
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), Qt::white);
        if (!valid) return;
        const auto area = plotArea();
        const bool bending = metric == Deflection;
        const double peak = bending ? response.peak_mm :
            metric == Moment ? response.moment_Nmm : response.stress_MPa;
        const double peakX = bending ? response.peak_x_mm : load.x_mm;
        const QString unit = bending ? "mm" : metric == Moment ? "N·mm" : "MPa";
        const bool exceeded = bending && !Beam::withinLimit(peak, limit);
        const QColor stroke = exceeded ? orange : teal;
        const bool drawLimit = bending && limit <= 2. * peak;
        const double top = drawLimit ? (std::max)(limit, peak) : peak;
        const double scale = top > 0. ? top : 1.;
        auto px = [&](double x) { return area.left() + area.width() * (x / span); };
        auto py = [&](double v) { return area.top() + area.height() * (v / scale); };
        const auto y = area.top();
        p.setPen(QPen(QColor("#dfe9ed"), 1, Qt::DashLine));
        for (int i = 0; i <= 4; ++i)
        {
            const double x = area.left() + i * area.width() / 4.;
            p.drawLine(QPointF(x, y), QPointF(x, area.bottom()));
        }
        // Draw the load pattern separately from the response diagram.
        p.setPen(QPen(ink, 3));
        p.drawLine(area.topLeft(), area.topRight());
        auto support = [&](double x) {
            QPolygonF triangle;
            triangle << QPointF(x, y+1) << QPointF(x-6, y+10) << QPointF(x+6, y+10);
            p.setBrush(Qt::white);
            p.setPen(QPen(ink, 1.4));
            p.drawPolygon(triangle);
            p.drawLine(QPointF(x-8, y+13), QPointF(x+8, y+13));
        };
        support(area.left());
        support(area.right());
        auto arrow = [&](double x) {
            p.setPen(QPen(orange, 1.8));
            p.drawLine(QPointF(x, y-24), QPointF(x, y-6));
            p.drawLine(QPointF(x-4, y-11), QPointF(x, y-5));
            p.drawLine(QPointF(x+4, y-11), QPointF(x, y-5));
        };
        arrow(px(load.x_mm));
        if (load.symmetricPair) arrow(px(span - load.x_mm));
        p.setPen(ink);
        const QString caption = load.symmetricPair
            ? QString("双堆各 %1 N    ·    %2 / %3 mm").arg(fmt(load.P_N/2.), fmt(load.x_mm), fmt(span-load.x_mm))
            : QString("单堆 %1 N    ·    距左端 %2 mm").arg(fmt(load.P_N), fmt(load.x_mm));
        p.drawText(QRectF(6, 3, width()-12, 20), Qt::AlignCenter, caption);
        if (bending)
        {
            // Keep the limit label clear of the curve even for extreme overloads.
            const QString label = QString("限值 %1 mm").arg(fmt(limit));
            const int labelWidth = p.fontMetrics().horizontalAdvance(label) + 8;
            const bool putRight = load.x_mm < span / 2. && !load.symmetricPair;
            p.setPen(orange);
            p.drawText(QRectF(load.symmetricPair && px(load.x_mm) < area.left()+labelWidth+8 ? area.center().x()-labelWidth/2. : putRight ? area.right()-labelWidth : area.left(), y-25, labelWidth, 20),
                       Qt::AlignCenter, label);
        }

        std::vector<double> nodes{load.x_mm, peakX};
        if (load.symmetricPair) nodes.push_back(span-load.x_mm);
        for (int j = 0; j <= 160; ++j) nodes.push_back(span * (j / 160.));
        std::sort(nodes.begin(), nodes.end());
        QPainterPath curve;
        curve.moveTo(area.topLeft());
        for (double x : nodes) curve.lineTo(px(x), py(valueAt(x)));
        QLinearGradient gradient(area.topLeft(), area.bottomLeft());
        gradient.setColorAt(0, QColor(stroke.red(), stroke.green(), stroke.blue(), 10));
        gradient.setColorAt(1, QColor(stroke.red(), stroke.green(), stroke.blue(), 48));
        p.fillPath(curve, gradient);
        if (drawLimit)
        {
            p.setPen(QPen(orange, 1.2, Qt::DashLine));
            p.drawLine(QPointF(area.left(), py(limit)), QPointF(area.right(), py(limit)));
        }
        p.setPen(QPen(stroke, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(curve);
        const bool inspecting = cursor >= 0.;
        const double x = inspecting ? span * cursor : peakX;
        const double value = inspecting ? valueAt(x) : peak;
        if (inspecting || peak > 0.)
        {
            p.setPen(QPen(muted, 1, Qt::DashLine));
            p.drawLine(QPointF(px(x), y), QPointF(px(x), py(value)));
            p.setPen(QPen(Qt::white, 1.7));
            p.setBrush(stroke);
            p.drawEllipse(QPointF(px(x), py(value)), 4.8, 4.8);
        }
        p.setPen(muted);
        const QRectF axis(12, area.bottom()+3, width()-24, 20);
        p.drawText(axis, Qt::AlignLeft | Qt::AlignVCenter, "0");
        p.drawText(axis, Qt::AlignCenter, "距左端 (mm)");
        p.drawText(axis, Qt::AlignRight | Qt::AlignVCenter, fmt(span, 7));
        QString location = fmt(x, 6) + " mm";
        if (!inspecting && peak == 0.) location = "全跨";
        else if (!inspecting && !bending && load.symmetricPair && load.x_mm < span/2.)
            location = fmt(x) + " – " + fmt(span - x) + " mm";
        const QString readout = QString("%1  %2    ·    %3 %4")
            .arg(inspecting ? "取点" : "峰值", location, fmt(value, 6), unit);
        p.setPen(stroke);
        QFont bold = p.font();
        bold.setBold(true);
        p.setFont(bold);
        p.drawText(QRectF(3, height()-33, width()-6, 26), Qt::AlignCenter, readout);
    }
}
