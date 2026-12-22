#include "BeamCalculationPage.h"
#include "BeamParameterPage.h"

#include <QComboBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>
#include <cmath>

namespace GUI
{
    class BeamLoadDiagram final : public QWidget
    {
    public:
        explicit BeamLoadDiagram(QWidget* parent) : QWidget(parent)
        {
            setMinimumHeight(78);
            setAccessibleName(tr("简支梁载荷位置示意图"));
        }

        void setLoad(double relativePosition, bool symmetric)
        {
            position = relativePosition;
            pair = symmetric;
            update();
        }

    protected:
        void paintEvent(QPaintEvent*) override
        {
            QPainter painter(this);
            painter.setRenderHint(QPainter::Antialiasing);
            const double left = 20., right = width() - 20., axis = height() / 2.;
            painter.setPen(QPen(palette().text().color(), 2));
            painter.drawLine(QLineF(left, axis, right, axis));
            for (double support : {left, right})
                painter.drawPolygon(QPolygonF() << QPointF(support, axis + 2)
                    << QPointF(support - 6, axis + 11) << QPointF(support + 6, axis + 11));
            painter.drawLine(QLineF(right - 7, axis + 15, right + 7, axis + 15));
            painter.drawText(QRectF(0, axis + 17, width() / 2., 21), Qt::AlignLeft, tr("左支座"));
            painter.drawText(QRectF(width() / 2., axis + 17, width() / 2., 21), Qt::AlignRight, tr("右支座"));
            if (position < 0.) return;
            painter.setPen(QPen(QColor("#087b72"), 2.5));
            auto arrow = [&](double fraction) {
                const double point = left + fraction * (right - left);
                painter.drawLine(QLineF(point, axis - 28, point, axis - 4));
                painter.drawPolyline(QPolygonF() << QPointF(point - 5, axis - 11)
                    << QPointF(point, axis - 4) << QPointF(point + 5, axis - 11));
            };
            arrow(position);
            if (pair && position != 0.5) arrow(1. - position);
        }

    private:
        double position = -1.;
        bool pair = false;
    };

    BeamCalculationPage::BeamCalculationPage(const BeamParameterPage& parameters, const QTableWidget& loads)
        : parameters(parameters), loads(loads)
    {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        auto* model = new QGroupBox(tr("原梁参数"), this);
        auto* modelLayout = new QVBoxLayout(model);
        dimensions = new QLabel(model);
        dimensions->setWordWrap(true);
        dimensions->setTextFormat(Qt::PlainText);
        modelLayout->addWidget(dimensions);
        layout->addWidget(model);

        auto* loadGroup = new QGroupBox(tr("工况预览"), this);
        auto* caseLayout = new QVBoxLayout(loadGroup);
        cases = new QComboBox(loadGroup);
        cases->setObjectName("solverCase");
        cases->setAccessibleName(tr("选择预览工况"));
        caseLayout->addWidget(cases);
        diagram = new BeamLoadDiagram(loadGroup);
        caseLayout->addWidget(diagram);
        loadDescription = new QLabel(loadGroup);
        loadDescription->setTextFormat(Qt::PlainText);
        loadDescription->setWordWrap(true);
        caseLayout->addWidget(loadDescription);
        layout->addWidget(loadGroup);
        connect(cases, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BeamCalculationPage::showCase);

        auto* outputs = new QGroupBox(tr("所选工况的校核结果"), this);
        auto* grid = new QGridLayout(outputs);
        const QStringList labels{tr("最大下挠 (mm)"), tr("峰值距左端 (mm)"), tr("左支座反力 (N)"),
            tr("右支座反力 (N)"), tr("最大弯曲应力 (MPa)"), tr("挠度判定")};
        for (int index = 0; index < labels.size(); ++index)
        {
            grid->addWidget(new QLabel(labels[index], outputs), index, 0);
            auto* value = new QLabel(QStringLiteral("—"), outputs);
            grid->addWidget(value, index, 1, Qt::AlignRight);
        }
        layout->addWidget(outputs);
        auto* start = new QPushButton(tr("开始计算"), this);
        start->setObjectName("startBeamCalculation");
        start->setEnabled(false);
        layout->addWidget(start);
        auto* status = new QLabel(tr("界面预览 · 求解器待接入"), this);
        status->setAlignment(Qt::AlignCenter);
        layout->addWidget(status);
        layout->addStretch();
    }

    void BeamCalculationPage::refresh()
    {
        auto display = [](const QLineEdit* field) {
            const QString value = field->text().trimmed();
            return value.isEmpty() ? QStringLiteral("—") : value;
        };
        dimensions->setText(tr("跨度 %1 mm    截面（宽 × 高）%2 × %3 mm\n弹性模量 %4 MPa    挠度限值 %5 mm")
            .arg(display(parameters.spanEdit()), display(parameters.widthEdit()), display(parameters.heightEdit()),
                 display(parameters.modulusEdit()), display(parameters.limitEdit())));
        const int previous = cases->currentIndex();
        const QSignalBlocker block(cases);
        cases->clear();
        for (int row = 0; row < loads.rowCount(); ++row)
        {
            auto* kind = qobject_cast<QComboBox*>(loads.cellWidget(row, 2));
            const auto* location = loads.item(row, 1);
            bool hasLocation = false;
            const double position = location ? location->text().toDouble(&hasLocation) : 0.;
            const double span = parameters.spanEdit()->text().toDouble();
            QString label = kind ? kind->currentText() : tr("待设置");
            if (kind && kind->currentIndex() == 1) label = tr("两堆等重对称摆放");
            else if (kind && hasLocation && span > 0 && position >= 0 && position <= span)
                label = qFuzzyCompare(position, span / 2.) ? tr("单堆居中") : tr("单堆偏放");
            cases->addItem(tr("工况 %1 · %2").arg(row + 1).arg(label));
        }
        cases->setEnabled(cases->count() > 0);
        if (cases->count()) cases->setCurrentIndex(qBound(0, previous, cases->count() - 1));
        showCase(cases->currentIndex());
    }

    void BeamCalculationPage::showCase(int row)
    {
        diagram->setLoad(-1., false);
        if (row < 0 || row >= loads.rowCount())
        {
            loadDescription->setText(tr("请先在“载荷设置”中添加工况。"));
            return;
        }
        const auto* forceItem = loads.item(row, 0);
        const auto* positionItem = loads.item(row, 1);
        const auto* kind = qobject_cast<QComboBox*>(loads.cellWidget(row, 2));
        bool validPosition = false;
        const double position = positionItem ? positionItem->text().toDouble(&validPosition) : 0.;
        const double force = forceItem ? forceItem->text().toDouble() : 0.;
        const double span = parameters.spanEdit()->text().toDouble();
        const bool pair = kind && kind->currentIndex() == 1;
        if (!kind || !validPosition || !std::isfinite(position) || !std::isfinite(span) || span <= 0.
            || position < 0. || position > (pair ? span / 2. : span) || !std::isfinite(force) || force <= 0.)
        {
            loadDescription->setText(tr("请核对跨度、总力及距左端的位置。"));
            return;
        }
        diagram->setLoad(position / span, pair);
        loadDescription->setText(pair
            ? tr("每堆 %1 N，距左端分别为 %2 mm 和 %3 mm。").arg(force / 2.).arg(position).arg(span - position)
            : tr("总力 %1 N，距左端 %2 mm。").arg(force).arg(position));
    }
}
