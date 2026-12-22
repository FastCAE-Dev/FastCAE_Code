#include "BeamCalculationPage.h"
#include "BeamParameterPage.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>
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
            setMinimumHeight(94);
            setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            setAccessibleName(tr("简支梁载荷位置示意图"));
        }

        void setLoad(double relativePosition, bool symmetric, double relativePeak = -1.)
        {
            position = relativePosition;
            pair = symmetric;
            peak = relativePeak;
            update();
        }

    protected:
        void paintEvent(QPaintEvent*) override
        {
            QPainter painter(this);
            painter.setRenderHint(QPainter::Antialiasing);
            const double left = 24., right = width() - 24., axis = height() / 2. - 2.;
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor("#edf5f5"));
            painter.drawRoundedRect(rect(), 6., 6.);
            painter.setPen(QPen(QColor("#43616b"), 2));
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
            if (peak >= 0.)
            {
                const double point = left + peak * (right - left);
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor("#ab5614"));
                painter.drawEllipse(QPointF(point, axis), 4.5, 4.5);
                const QString label = tr("最大下挠");
                const double labelWidth = painter.fontMetrics().horizontalAdvance(label) + 8.;
                const double labelLeft = qBound(left + 20., point - labelWidth / 2., right - 20. - labelWidth);
                painter.setPen(QColor("#92420c"));
                painter.drawLine(QLineF(point, axis + 5, point, axis + 14));
                painter.drawText(QRectF(labelLeft, axis + 16, labelWidth, 22), Qt::AlignCenter, label);
            }
        }

    private:
        double position = -1.;
        double peak = -1.;
        bool pair = false;
    };

    BeamCalculationPage::BeamCalculationPage(const BeamParameterPage& parameters, const QTableWidget& loads)
        : parameters(parameters), loads(loads)
    {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(2, 2, 2, 2);
        layout->setSpacing(9);
        setStyleSheet(QStringLiteral(
            "QGroupBox { background:#ffffff; color:#24434b; border:1px solid #cfdbde; border-radius:6px;"
            " margin-top:8px; padding:8px 3px 3px; font-weight:600; }"
            "QGroupBox::title { subcontrol-origin:margin; left:10px; padding:0 5px; }"
            "QLabel { color:#293f47; font-weight:normal; }"
            "QLabel#beamCaption { color:#465f68; }"
            "QLabel#beamPeak { color:#12575a; font-size:21px; font-weight:bold; }"
            "QLabel#beamValue { font-weight:600; }"
            "QComboBox#solverCase { padding:4px 8px; }"
            "QPushButton#startBeamCalculation { background:#096b70; color:white; border:1px solid #08585d;"
            " border-radius:5px; padding:7px 14px; font-weight:600; }"
            "QPushButton#startBeamCalculation:hover { background:#07575a; }"
            "QPushButton#startBeamCalculation:focus { border:2px solid #183e49; }"
            "QPushButton#startBeamCalculation:disabled { background:#e1e8ea; color:#52666c; border-color:#cbd6d9; }"));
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
        loadDescription->setObjectName("beamCaption");
        loadDescription->setTextFormat(Qt::PlainText);
        loadDescription->setWordWrap(true);
        caseLayout->addWidget(loadDescription);
        layout->addWidget(loadGroup);
        connect(cases, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BeamCalculationPage::showCase);

        start = new QPushButton(tr("开始计算"), this);
        start->setObjectName("startBeamCalculation");
        start->setEnabled(false);
        layout->addWidget(start);
        connect(start, &QPushButton::clicked, this, &BeamCalculationPage::calculate);

        auto* outputs = new QGroupBox(tr("当前工况结果"), this);
        auto* grid = new QGridLayout(outputs);
        grid->setHorizontalSpacing(12);
        grid->setVerticalSpacing(3);
        grid->setColumnStretch(0, 1);
        grid->setColumnStretch(1, 1);
        const QStringList labels{tr("最大下挠 (mm)"), tr("峰值距左端 (mm)"), tr("左支座反力 (N)"),
            tr("右支座反力 (N)"), tr("最大弯曲应力 (MPa)"), tr("挠度判定")};
        for (int index = 0; index < labels.size(); ++index)
        {
            auto* caption = new QLabel(labels[index], outputs);
            caption->setObjectName("beamCaption");
            auto* value = new QLabel(QStringLiteral("—"), outputs);
            value->setObjectName(index == 0 ? "beamPeak" : "beamValue");
            value->setAccessibleName(labels[index]);
            value->setTextInteractionFlags(Qt::TextSelectableByMouse);
            values.append(value);
            const int positions[] = {0, 2, 4, 5, 3, 1};
            const int position = positions[index];
            const int column = position % 2;
            const int row = (position / 2) * 3;
            grid->addWidget(caption, row, column);
            grid->addWidget(value, row + 1, column, Qt::AlignLeft | Qt::AlignVCenter);
        }
        grid->setRowMinimumHeight(2, 5);
        grid->setRowMinimumHeight(5, 5);
        layout->addWidget(outputs);
        status = new QLabel(this);
        status->setObjectName("beamCaption");
        status->setTextFormat(Qt::PlainText);
        status->setWordWrap(true);
        status->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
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
        QString error;
        const auto latest = readInputs(error);
        if (inputs != latest)
        {
            inputs = latest;
            results = {};
            if (worker)
            {
                worker->disconnect(this);
                worker->kill();
                worker->deleteLater();
                worker = nullptr;
            }
            status->setText(tr("点击开始计算，校核全部 %1 个工况。").arg(cases->count()));
        }
        if (!error.isEmpty()) status->setText(error);
        start->setEnabled(!inputs.isEmpty() && !worker);
        showCase(cases->currentIndex());
    }

    void BeamCalculationPage::showCase(int row)
    {
        diagram->setLoad(-1., false);
        for (auto* value : values) value->setText(QStringLiteral("—"));
        values.last()->setStyleSheet(QString());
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
        const auto response = row < results.size() ? results.at(row).toObject() : QJsonObject();
        const auto peakPosition = response.value("x");
        if (!response.isEmpty())
        {
            const QStringList keys{"peak", "x", "left", "right", "stress"};
            for (int index = 0; index < keys.size(); ++index)
            {
                const auto value = response.value(keys.at(index));
                if (value.isDouble()) values[index]->setText(QString::number(value.toDouble(), 'g', 10));
            }
            const bool passes = response.value("passes").toBool();
            values.last()->setText(passes ? tr("满足") : tr("超限"));
            values.last()->setStyleSheet(passes
                ? QStringLiteral("background:#e0f4eb; color:#146142; padding:3px 10px; border-radius:4px; font-weight:bold;")
                : QStringLiteral("background:#ffeadf; color:#963e14; padding:3px 10px; border-radius:4px; font-weight:bold;"));
        }
        diagram->setLoad(position / span, pair, peakPosition.isDouble() ? peakPosition.toDouble() / span : -1.);
        loadDescription->setText(pair
            ? tr("每堆 %1 N，距左端分别为 %2 mm 和 %3 mm。").arg(force / 2.).arg(position).arg(span - position)
            : tr("总力 %1 N，距左端 %2 mm。").arg(force).arg(position));
    }

    QJsonObject BeamCalculationPage::readInputs(QString& error) const
    {
        QJsonObject request;
        const auto positive = [](double value) { return std::isfinite(value) && value > 0.; };
        const struct { const char* key; QLineEdit* edit; QString label; } fields[] = {
            {"span", parameters.spanEdit(), tr("跨度")}, {"width", parameters.widthEdit(), tr("截面宽度")},
            {"height", parameters.heightEdit(), tr("截面高度")}, {"modulus", parameters.modulusEdit(), tr("弹性模量")},
            {"limit", parameters.limitEdit(), tr("挠度限值")}
        };
        for (const auto& field : fields)
        {
            const double value = field.edit->text().toDouble();
            if (!positive(value)) { error = tr("请在参数设置中输入有效的%1。").arg(field.label); return {}; }
            request.insert(field.key, value);
        }
        QJsonArray batch;
        for (int row = 0; row < loads.rowCount(); ++row)
        {
            const auto* load = loads.item(row, 0);
            const auto* coordinate = loads.item(row, 1);
            const auto* kind = qobject_cast<QComboBox*>(loads.cellWidget(row, 2));
            const double force = load ? load->text().toDouble() : 0.;
            bool valid = false;
            const double position = coordinate ? coordinate->text().toDouble(&valid) : 0.;
            const bool pair = kind && kind->currentIndex() == 1;
            const double end = request.value("span").toDouble() / (pair ? 2. : 1.);
            if (!kind || !positive(force) || !valid || !std::isfinite(position) || position < 0. || position > end)
            {
                error = tr("请核对载荷设置中的工况 %1：总力须为正，位置范围为 0 至 %2 mm。").arg(row + 1).arg(end);
                return {};
            }
            batch.append(QJsonObject{{"force", force}, {"x", position}, {"pair", pair}});
        }
        if (batch.isEmpty()) { error = tr("请先在载荷设置中添加工况。"); return {}; }
        request.insert("cases", batch);
        return request;
    }

    void BeamCalculationPage::calculate()
    {
        refresh();
        if (worker || inputs.isEmpty()) return;
        QFile script(":/beam-calculation/beam_static.py");
        if (!script.open(QIODevice::ReadOnly)) { status->setText(tr("无法读取横梁求解脚本。")); return; }

        const QDir bin(QCoreApplication::applicationDirPath());
        const QString packages = QDir::cleanPath(bin.absoluteFilePath("../../../Course/solver"));
        QString python = qEnvironmentVariable("FASTCAE_BEAM_PYTHON");
        QStringList args;
#ifdef Q_OS_WIN
        if (python.isEmpty())
        {
            python = packages + "/runtime312/python.exe";
            if (!QFile::exists(python))
            {
                python = QStandardPaths::findExecutable("py");
                if (python.isEmpty()) python = "python";
                else args << "-3.12";
            }
        }
#else
        if (python.isEmpty()) python = "python3";
#endif
        args << "-I" << "-B" << "-c" << QString::fromUtf8(script.readAll());
        if (QDir(packages).exists()) args << packages;
        results = {};
        showCase(cases->currentIndex());
        worker = new QProcess(this);
        auto* process = worker;
        start->setEnabled(false);
        status->setText(tr("OpenSees 正在校核全部工况…"));
        connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
            if (error != QProcess::FailedToStart) return;
            worker = nullptr;
            process->deleteLater();
            start->setEnabled(true);
            status->setText(tr("无法启动 OpenSees。请将 FASTCAE_BEAM_PYTHON 指向已安装 OpenSeesPy 的 Python。"));
        });
        connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, process, submitted = inputs](int code, QProcess::ExitStatus exitStatus) {
                worker = nullptr;
                process->deleteLater();
                refresh();
                if (inputs != submitted) return;
                const auto reply = QJsonDocument::fromJson(process->readAllStandardOutput()).object();
                const auto rows = reply.value("rows").toArray();
                if (code || exitStatus != QProcess::NormalExit || rows.size() != cases->count())
                {
                    status->setText(tr("求解失败。请检查数值及 OpenSeesPy 环境。\n%1")
                        .arg(QString::fromUtf8(process->readAllStandardError()).right(450)));
                    return;
                }
                results = rows;
                int passed = 0;
                for (const auto& row : results) if (row.toObject().value("passes").toBool()) ++passed;
                status->setText(tr("OpenSees %1 · %2 / %3 个工况满足挠度限值。")
                    .arg(reply.value("version").toString()).arg(passed).arg(results.size()));
                showCase(cases->currentIndex());
            });
        QTimer::singleShot(60000, process, [this, process] {
            if (worker != process) return;
            process->disconnect(this);
            process->kill();
            process->deleteLater();
            worker = nullptr;
            start->setEnabled(true);
            status->setText(tr("求解超时，请检查工况后重试。"));
        });
        process->start(python, args);
        if (worker)
        {
            process->write(QJsonDocument(inputs).toJson(QJsonDocument::Compact));
            process->closeWriteChannel();
        }
    }
}
