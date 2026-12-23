#include "BeamLoadWidget.h"
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <cmath>

namespace GUI
{
    namespace
    {
        constexpr double scales[] = {1., 1000., 9.80665};
        QString number(double x) { return QString::number(x, 'g', 15); }
    }

    BeamLoadWidget::BeamLoadWidget(QLineEdit* length, std::function<void()> notify)
        : span(length), changed(notify)
    {
        setObjectName("beamLoadEditor");
        setStyleSheet(
            "QWidget#beamLoadEditor, QWidget#beamLoadEditor QWidget {font: 14px 'Microsoft YaHei UI';}"
            "QWidget#beamLoadEditor QPushButton {padding: 3px 8px; min-height: 22px;}"
            "QWidget#beamLoadEditor QLineEdit, QWidget#beamLoadEditor QComboBox {min-height: 26px;}"
            "QWidget#beamLoadEditor QLabel#loadHint {color:#415866; background:#e9f0f4; padding:7px;}");
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        auto* bar = new QHBoxLayout;
        selector = new QComboBox;
        selector->setObjectName("loadCases");
        selector->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        bar->addWidget(selector, 1);
        layout->addLayout(bar);
        auto button = [](QHBoxLayout* row, const QString& label) {
            auto* btn = new QPushButton(label);
            row->addWidget(btn);
            return btn;
        };
        auto* add = button(bar, "新增");
        add->setObjectName("addLoad");
        auto* copy = button(bar, "复制");
        auto* remove = button(bar, "删除");
        fields = new QWidget;
        layout->addWidget(fields);
        auto* form = new QFormLayout(fields);
        form->setContentsMargins(0, 6, 0, 4);
        name = new QLineEdit;
        name->setMaxLength(32);
        form->addRow("工况名称", name);
        kind = new QComboBox;
        kind->addItems({"单堆", "双堆均分"});
        form->addRow("摆放方式", kind);
        auto* values = new QHBoxLayout;
        force = new QLineEdit;
        unit = new QComboBox;
        unit->addItems({"N", "kN", "kg"});
        values->addWidget(force, 1);
        values->addWidget(unit);
        form->addRow("总载荷", values);
        position = new QLineEdit;
        form->addRow("距左端 (mm)", position);
        auto* presets = new QHBoxLayout;
        form->addRow("快捷位置", presets);
        for (int divisor : {4, 3, 2}) {
            auto* btn = button(presets, divisor == 2 ? "跨中" : QString("1/%1 跨").arg(divisor));
            connect(btn, &QPushButton::clicked, this, [this, divisor] {
                const double L = span->text().toDouble();
                if (L > 0 && std::isfinite(L)) position->setText(number(L / divisor));
            });
        }
        status = new QLabel;
        status->setWordWrap(true);
        status->setTextFormat(Qt::PlainText);
        layout->addWidget(status);
        auto* hint = new QLabel("各工况独立计算。双堆时填写左堆位置，右堆对称。\n质量按 1 kg 对应 9.80665 N 换算。");
        hint->setObjectName("loadHint");
        hint->setWordWrap(true);
        layout->addWidget(hint);
        connect(selector, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BeamLoadWidget::select);
        copyButton = copy;
        removeButton = remove;
        connect(add, &QPushButton::clicked, this, [this] {
            rows.append(Draft{"", "1500", number(span->text().toDouble()/2.), 0, 0});
            select(rows.size()-1);
            changed();
        });
        connect(copy, &QPushButton::clicked, this, [this] {
            const int i = selector->currentIndex();
            if (i < 0) return;
            auto row = rows[i];
            row.name = caseName(i).left(28) + " 副本";
            rows.append(row);
            select(rows.size()-1);
            changed();
        });
        connect(remove, &QPushButton::clicked, this, [this] {
            const int i = selector->currentIndex();
            if (i < 0) return;
            rows.removeAt(i);
            select(qMin(i, rows.size()-1));
            changed();
        });
        for (auto* edit : {name, force, position})
            connect(edit, &QLineEdit::textChanged, this, &BeamLoadWidget::updateCase);
        connect(kind, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BeamLoadWidget::updateCase);
        connect(unit, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int u) {
            if (loading || u < 0) return;
            const int i = selector->currentIndex();
            if (i < 0) return;
            bool ok;
            const double v = force->text().toDouble(&ok);
            QSignalBlocker block(force);
            if (ok) force->setText(number(v * scales[rows[i].unit] / scales[u]));
            updateCase();
        });
        connect(span, &QLineEdit::textChanged, this, &BeamLoadWidget::refresh);
    }

    QString BeamLoadWidget::caseName(int i) const
    {
        const QString label = rows[i].name.trimmed();
        return label.isEmpty() ? QString("工况 %1").arg(i+1) : label;
    }

    void BeamLoadWidget::setCases(const std::vector<Beam::LoadCase>& cases)
    {
        rows.clear();
        for (const auto& c : cases)
            rows.append(Draft{"", number(c.P_N), number(c.x_mm), 0, int(c.symmetricPair)});
        select(rows.isEmpty() ? -1 : 0);
    }

    void BeamLoadWidget::select(int i)
    {
        loading = true;
        QSignalBlocker block(selector);
        selector->clear();
        for (int j = 0; j < rows.size(); ++j) selector->addItem(caseName(j));
        selector->setCurrentIndex(i);
        fields->setEnabled(i >= 0);
        copyButton->setEnabled(i >= 0);
        removeButton->setEnabled(i >= 0);
        const Draft row = i < 0 ? Draft{} : rows[i];
        name->setPlaceholderText(i < 0 ? QString() : QString("工况 %1").arg(i+1));
        name->setText(row.name);
        force->setText(row.value);
        position->setText(row.position);
        unit->setCurrentIndex(row.unit);
        kind->setCurrentIndex(row.kind);
        loading = false;
        refresh();
    }

    void BeamLoadWidget::updateCase()
    {
        const int i = selector->currentIndex();
        if (loading || i < 0) return;
        rows[i] = {name->text(), force->text(), position->text(), unit->currentIndex(), kind->currentIndex()};
        selector->setItemText(i, caseName(i));
        refresh();
        changed();
    }

    QString BeamLoadWidget::validate(int i, Beam::LoadCase& c) const
    {
        const double L = span->text().toDouble();
        if (!std::isfinite(L) || L <= 0.) return "请在参数设置中填写正的跨度。";
        const auto& row = rows[i];
        c.P_N = row.value.toDouble() * scales[row.unit];
        if (!std::isfinite(c.P_N) || c.P_N <= 0.) return "总载荷必须大于 0。";
        c.symmetricPair = row.kind == 1;
        bool ok;
        c.x_mm = row.position.toDouble(&ok);
        const double end = c.symmetricPair ? L/2. : L;
        if (!ok || !std::isfinite(c.x_mm) || c.x_mm < 0. || c.x_mm > end)
            return QString("距左端位置应在 0 至 %1 mm 之间。").arg(number(end));
        return {};
    }

    void BeamLoadWidget::refresh()
    {
        const int i = selector->currentIndex();
        Beam::LoadCase c;
        const QString error = i < 0 ? QString("请新增工况。") : validate(i, c);
        status->setStyleSheet(error.isEmpty() ? "color:#176c61" : "color:#b53e24");
        if (!error.isEmpty()) {
            status->setText(error);
            return;
        }
        QString points = number(c.x_mm);
        if (c.symmetricPair) points += " 和 " + number(span->text().toDouble() - c.x_mm);
        status->setText(QString("总力 %1 N · 距左端 %2 mm").arg(number(c.P_N), points));
    }

    std::vector<Beam::LoadCase> BeamLoadWidget::readCases()
    {
        if (rows.isEmpty()) throw QString("请在载荷设置中至少添加一个工况。");
        std::vector<Beam::LoadCase> result;
        for (int i = 0; i < rows.size(); ++i) {
            Beam::LoadCase c;
            const auto error = validate(i, c);
            if (!error.isEmpty()) {
                select(i);
                throw QString("载荷设置 · %1：%2").arg(caseName(i), error);
            }
            result.push_back(c);
        }
        return result;
    }
}
