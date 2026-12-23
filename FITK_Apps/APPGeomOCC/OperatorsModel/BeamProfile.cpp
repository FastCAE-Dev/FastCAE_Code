#include "BeamProfile.h"
#include "FITK_Component/FITKPlotWindow/FITKXYPlotWindow.h"
#include "FITK_Component/FITKPlotWindow/FITKXYCurveDrawManager.h"
#include "FITK_Component/FITKPlotWindow/FITKXYPlotProperty.h"
#include <QLabel>
#include <QMouseEvent>
#include <QToolBar>
#include <QVBoxLayout>
#include <qwt_plot.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_plot_marker.h>
#include <qwt_symbol.h>
#include <qwt_text.h>
#include <algorithm>

namespace
{
    const QColor ink("#333333"), curveColor("#555555"), annotation("#111111");
    QString fmt(double v, int digits = 6) { return QString::number(v, 'g', digits); }

    // Markers belong to the native plot. The FITK manager owns the curves.
    QwtPlotMarker* marker(QwtPlot* plot, double x, double y, QwtSymbol::Style shape,
                          QColor fill, QColor edge)
    {
        auto* item = new QwtPlotMarker;
        item->setSymbol(new QwtSymbol(shape, QBrush(fill), QPen(edge, 1.5), QSize(10, 10)));
        item->setRenderHint(QwtPlotItem::RenderAntialiased);
        item->setValue(x, y);
        item->attach(plot);
        return item;
    }
}

namespace GUI
{
    BeamProfile::BeamProfile(QWidget* parent) : QWidget(parent)
    {
        setObjectName("beamProfile");
        setMinimumHeight(188 + 2 * fontMetrics().height());
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 4, 0, 4);
        layout->setSpacing(4);
        caption = new QLabel;
        caption->setAlignment(Qt::AlignCenter);
        caption->setStyleSheet("color:#333333;");
        layout->addWidget(caption);

        chart = new Plot::FITKXYPlotWindow(this);
        chart->setMinimumHeight(172);
        chart->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Ignored);
        layout->addWidget(chart, 1);
        // Keep the whole span visible and leave scrolling to the dock.
        chart->getToolBar()->hide();
        auto* props = chart->getPlotProperty();
        props->setPlotMagnifier(false);
        props->setPlotPanner(false);
        props->setAxisMaxMajor(QwtPlot::yLeft, 4);
        auto* plot = chart->getPlotWidget();
        plot->insertLegend(nullptr);
        QFont tickFont = font();
        tickFont.setPointSize(9);
        for (const auto axis : {QwtPlot::xBottom, QwtPlot::yLeft})
        {
            plot->setAxisFont(axis, tickFont);
            plot->setAxisMaxMinor(axis, 0);
        }
        for (auto* item : plot->itemList(QwtPlotItem::Rtti_PlotGrid))
            static_cast<QwtPlotGrid*>(item)->setPen(QPen(QColor("#D6D6D6"), 1, Qt::DashLine));
        auto* canvas = plot->canvas();
        canvas->setObjectName("beamPlotCanvas");
        canvas->setStyleSheet("background:white; border:0;");
        canvas->setMouseTracking(true);
        canvas->setCursor(Qt::CrossCursor);
        canvas->installEventFilter(this);

        readout = new QLabel;
        readout->setObjectName("beamPlotValue");
        readout->setAlignment(Qt::AlignCenter);
        layout->addWidget(readout);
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
        refresh();
    }

    void BeamProfile::setMetric(Metric value)
    {
        metric = value;
        if (valid) refresh();
    }

    void BeamProfile::clear()
    {
        valid = false;
        resetSeries();
        caption->clear();
        readout->clear();
        chart->getPlotWidget()->replot();
    }

    double BeamProfile::valueAt(double x) const
    {
        const auto station = Beam::atPosition(span, modulus, section, load, x);
        if (metric == Moment) return station.moment_Nmm;
        if (metric == Stress) return station.stress_MPa;
        return station.deflection_mm;
    }

    void BeamProfile::resetSeries()
    {
        chart->getCurveManager()->clear();
        chart->getPlotWidget()->detachItems(QwtPlotItem::Rtti_PlotMarker);
        point = nullptr;
    }

    void BeamProfile::refresh()
    {
        auto* plot = chart->getPlotWidget();
        auto* manager = chart->getCurveManager();
        resetSeries();
        const bool bending = metric == Deflection;
        const double peak = bending ? response.peak_mm :
            metric == Moment ? response.moment_Nmm : response.stress_MPa;
        const QColor stroke = bending && !Beam::withinLimit(peak, limit) ? annotation : curveColor;
        const bool drawLimit = bending && (peak == 0. || limit <= 2. * peak);
        plotMax = drawLimit ? (std::max)(limit, peak) : (peak > 0. ? peak : 1.);
        const double scale = plotMax;
        const QString title = bending ? "挠度 (mm)" : metric == Moment ? "弯矩 (N·mm)" : "弯曲应力 (MPa)";
        QString description = load.symmetricPair
            ? QString("双堆各 %1 N    ·    %2 / %3 mm").arg(fmt(load.P_N/2.), fmt(load.x_mm), fmt(span-load.x_mm))
            : QString("单堆 %1 N    ·    距左端 %2 mm").arg(fmt(load.P_N), fmt(load.x_mm));
        if (drawLimit) description += QString("    ·    限值 %1 mm").arg(fmt(limit));
        caption->setText(description);

        // Moment and stress are linear between loads. Only deflection needs sampling.
        QVector<double> xs{0., load.x_mm, span}, ys;
        if (load.symmetricPair) xs.append(span - load.x_mm);
        if (bending)
        {
            xs.append(response.peak_x_mm);
            for (int j = 1; j < 64; ++j) xs.append(span * (j / 64.));
        }
        std::sort(xs.begin(), xs.end());
        xs.erase(std::unique(xs.begin(), xs.end()), xs.end());
        for (double x : xs) ys.append(valueAt(x));
        auto* curve = new Plot::FITKXYCurveDrawProp;
        curve->setData(title, xs, ys);
        curve->setColor(stroke);
        manager->appendGraphObj(curve);
        // FITK exposes the underlying Qwt series for line width and area fill.
        for (auto* item : plot->itemList(QwtPlotItem::Rtti_PlotCurve))
        {
            auto* series = static_cast<QwtPlotCurve*>(item);
            series->setPen(QPen(stroke, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            QColor fill = stroke;
            fill.setAlpha(26);
            series->setBrush(QBrush(fill));
        }
        auto reference = [&](QString name, double level, QColor color, Qt::PenStyle style) {
            QVector<double> ends{0., span}, levels{level, level};
            auto* line = new Plot::FITKXYCurveDrawProp;
            line->setData(name, ends, levels);
            line->setColor(color);
            line->setLineType(style);
            manager->appendGraphObj(line);
        };
        reference("梁轴线", 0., ink, Qt::SolidLine);
        if (drawLimit) reference("挠度限值", limit, annotation, Qt::DashLine);

        for (double x : {0., span})
            marker(plot, x, .06 * scale, QwtSymbol::UTriangle, Qt::white, ink);
        marker(plot, load.x_mm, -.07 * scale, QwtSymbol::DTriangle, annotation, annotation);
        if (load.symmetricPair && load.x_mm < span / 2.)
            marker(plot, span - load.x_mm, -.07 * scale, QwtSymbol::DTriangle, annotation, annotation);
        point = marker(plot, 0., 0., QwtSymbol::Ellipse, stroke, Qt::white);
        point->setLineStyle(QwtPlotMarker::VLine);
        point->setLinePen(QPen(QColor("#888888"), 1, Qt::DashLine));
        chart->getPlotProperty()->setAxisName("距左端 (mm)", title);
        for (const auto axis : {QwtPlot::xBottom, QwtPlot::yLeft})
        {
            auto label = plot->axisTitle(axis);
            label.setFont(plot->axisFont(axis));
            label.setColor(ink);
            plot->setAxisTitle(axis, label);
        }
        plot->setAxisScale(QwtPlot::xBottom, -.035 * span, 1.035 * span, span / 4.);
        plot->setAxisScale(QwtPlot::yLeft, 1.1 * scale, -.15 * scale);
        readout->setStyleSheet(QString("font-weight:bold; color:%1;").arg(stroke.name()));
        showValue();
    }

    void BeamProfile::showValue(double x)
    {
        const bool inspecting = x >= 0.;
        const bool bending = metric == Deflection;
        if (!inspecting) x = bending ? response.peak_x_mm : load.x_mm;
        const double value = valueAt(x);
        QString location = fmt(x) + " mm";
        if (!inspecting && value == 0.) location = "全跨";
        else if (!inspecting && !bending && load.symmetricPair && load.x_mm < span/2.)
            location = fmt(x) + " – " + fmt(span - x) + " mm";
        const QString unit = bending ? "mm" : metric == Moment ? "N·mm" : "MPa";
        readout->setText(QString("%1  %2    ·    %3 %4")
            .arg(inspecting ? "取点" : "峰值", location, fmt(value), unit));
        point->setVisible(inspecting || value > 0.);
        point->setValue(x, value);
        chart->getPlotWidget()->replot();
    }

    bool BeamProfile::eventFilter(QObject* watched, QEvent* event)
    {
        if (valid && point && watched == chart->getPlotWidget()->canvas())
        {
            if (event->type() == QEvent::MouseMove)
            {
                const auto pos = static_cast<QMouseEvent*>(event)->localPos();
                auto* plot = chart->getPlotWidget();
                // The native canvas includes padding around the supports and load markers.
                const QRectF beamArea(QPointF(plot->transform(QwtPlot::xBottom, 0.),
                                              plot->transform(QwtPlot::yLeft, 0.)),
                                      QPointF(plot->transform(QwtPlot::xBottom, span),
                                              plot->transform(QwtPlot::yLeft, plotMax)));
                if (beamArea.normalized().contains(pos))
                    showValue(qBound(0., plot->invTransform(QwtPlot::xBottom, pos.x()), span));
                else
                    showValue();
            }
            else if (event->type() == QEvent::Leave) showValue();
        }
        return QWidget::eventFilter(watched, event);
    }
}
