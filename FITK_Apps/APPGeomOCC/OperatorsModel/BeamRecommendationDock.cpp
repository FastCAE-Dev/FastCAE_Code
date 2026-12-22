#include "BeamRecommendationDock.h"
#include "BeamParameterPage.h"
#include "GUIFrame/BeamAnalysisData.h"
#include "GUIFrame/BeamExportDialog.h"

#include "OperManagerBase.h"
#include "FITK_Kernel/FITKAppFramework/FITKAppFramework.h"
#include "FITK_Kernel/FITKAppFramework/FITKGlobalData.h"
#include "FITK_Interface/FITKInterfaceGeometry/FITKGeoCommandList.h"
#include "FITK_Interface/FITKInterfaceGeometry/FITKGeoInterfaceFactory.h"
#include "FITK_Interface/FITKInterfaceGeometry/FITKAbsGeoModelBox.h"
#include "OperatorsInterface/GraphEventOperator.h"

#include <QAction>
#include <QComboBox>
#include <QDateTime>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTabWidget>
#include <QTabBar>
#include <QHash>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <utility>

namespace
{
    enum BeamPage { Parameters, Loads, Solver, Recommendation, Results, Report };

    QString number(double value) { return QString::number(value, 'g', 12); }

    QString inputNumber(double value) { return QString::number(value, 'g', QLocale::FloatingPointShortest); }

    QString mm(double value)
    {
        return (value == 0. || std::abs(value) >= 0.0001)
            ? QString::number(value, 'f', 5) : number(value);
    }

    QString sizeText(Beam::Section s)
    {
        return number(s.b_mm) + " × " + number(s.h_mm);
    }

    QTableWidget* table(const char* name, const QStringList& labels, int rows, bool editable)
    {
        auto* t = new QTableWidget(0, labels.size());
        t->setObjectName(name);
        t->setHorizontalHeaderLabels(labels);
        t->setAlternatingRowColors(true);
        t->setSelectionBehavior(QAbstractItemView::SelectRows);
        t->setSelectionMode(QAbstractItemView::SingleSelection);
        t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        t->verticalHeader()->setDefaultSectionSize(29);
        t->setFixedHeight(31 + rows * 29);
        if (!editable)
        {
            t->setEditTriggers(QAbstractItemView::NoEditTriggers);
            t->verticalHeader()->hide();
        }
        return t;
    }

    void fillRow(QTableWidget* t, const QStringList& values, bool highlight = false)
    {
        const int row = t->rowCount();
        t->insertRow(row);
        for (int col = 0; col < values.size(); ++col)
        {
            auto* item = new QTableWidgetItem(values[col]);
            item->setTextAlignment(Qt::AlignCenter);
            item->setToolTip(values[col]);
            if (highlight)
            {
                item->setBackground(QColor("#dcf5ef"));
                item->setForeground(QColor("#07594c"));
            }
            t->setItem(row, col, item);
        }
    }

    QLabel* textBlock(const char* name)
    {
        auto* label = new QLabel;
        label->setObjectName(name);
        label->setWordWrap(true);
        label->setTextFormat(Qt::PlainText);
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        return label;
    }

    QVBoxLayout* page(QTabWidget* tabs, const QString& title)
    {
        auto* scroll = new QScrollArea;
        auto* body = new QWidget;
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidget(body);
        tabs->addTab(scroll, title);
        auto* layout = new QVBoxLayout(body);
        layout->setSizeConstraint(QLayout::SetMinAndMaxSize);
        layout->setSpacing(8);
        return layout;
    }

    double readNumber(const QString& text, const QString& name, bool allowZero = false)
    {
        bool ok = false;
        const double value = text.trimmed().toDouble(&ok);
        if (!ok || !std::isfinite(value) || value < 0. || (!allowZero && value == 0.))
            throw name + (allowZero ? "须为非负数" : "须为正数");
        return value;
    }

    double cell(QTableWidget* t, int row, int col, const QString& name, bool allowZero = false)
    {
        auto* item = t->item(row, col);
        try { return readNumber(item ? item->text() : QString(), name, allowZero); }
        catch (const QString&) { t->setCurrentCell(row, col); throw; }
    }

    QString materialLabel(double E_MPa)
    {
        struct Preset { const char* label; double modulus; };
        static const Preset presets[] = {
            { "Q235 钢", 200000.0 }, { "Q355 钢", 206000.0 },
            { "45 号钢", 210000.0 }, { "6061 铝合金", 68900.0 } };
        for (const auto& p : presets)
            if (std::abs(E_MPa - p.modulus) < 1.0) return QString::fromUtf8(p.label);
        return QStringLiteral("自定义材料（E=%1 MPa）").arg(QString::number(E_MPa, 'g', 6));
    }

    // 把“尺寸推荐”页的输入与结果映射成导出模块使用的数据。
    // 求解内核接入后，只需在此处替换 deflection 的来源，导出格式不变。
    GUI::BeamAnalysisData buildAnalysis(const Beam::Input& in, const Beam::Result& res)
    {
        GUI::BeamAnalysisData data;
        data.analysisName = QStringLiteral("横梁挠度校核");
        data.modelName = QStringLiteral("当前模型");
        data.softwareVersion = QStringLiteral("FastCAE · APPGeomOCC");
        data.analysisTime = QDateTime::currentDateTime();
        data.jobId = QStringLiteral("BEAM-%1").arg(data.analysisTime.toString("yyyyMMddhhmmss"));
        data.material = materialLabel(in.E_MPa);
        data.lengthMm = in.L_mm;
        data.widthMm = in.original.b_mm;
        data.originHeightMm = in.original.h_mm;
        data.elasticModulusMPa = in.E_MPa;
        data.allowableDeflectionMm = in.limit_mm;
        data.supportType = QStringLiteral("两端简支");
        data.loadType = QStringLiteral("集中载荷");
        data.loadDirection = QStringLiteral("竖直向下");
        for (const auto& c : in.cases) data.loadValuesN.append(static_cast<int>(std::lround(c.P_N)));
        data.currentLoadIndex = 0;

        auto append = [&data, &in](const Beam::Check& check)
        {
            data.candidateHeightsMm.append(check.section.h_mm);
            const int count = static_cast<int>(std::min(check.rows.size(), in.cases.size()));
            for (int i = 0; i < count; ++i)
                data.results.append({ in.cases[i].P_N, check.section.h_mm, check.rows[i].peak_mm });
        };
        append(res.original);
        for (const auto& check : res.ranked) append(check);
        data.state = GUI::BeamJobState::Ready;
        return data;
    }
}

namespace GUI
{
    BeamRecommendationDock::BeamRecommendationDock(QWidget* parent) : QDockWidget(parent)
    {
        setObjectName("BeamRecommendationDock");
        setWindowTitle("横梁设计");
        setAllowedAreas(Qt::RightDockWidgetArea);
        auto* content = new QWidget;
        content->setMinimumWidth(422);
        setWidget(content);
        content->setStyleSheet(
            "QWidget { font-family: 'Microsoft YaHei UI', 'Microsoft YaHei', sans-serif; }"
            "QTabBar::tab {padding:8px 5px; background:#e7edef; color:#354c56; border-bottom:2px solid transparent;}"
            "QTabBar::tab:selected {background:#ffffff; color:#076861; border-bottom-color:#087b72; font-weight:bold;}"
            "QTabBar::tab:hover:!selected {background:#d9e9e9;}"
            "QLabel#heading {font-weight:600; padding-top:3px;}"
            "QLabel#hint, QLabel#rule {color:#415866; padding:6px; background:#e9f0f4; border-radius:4px;}"
            "QLineEdit {padding:4px; min-width:64px;} QTableWidget {selection-background-color:#cfeae9;selection-color:#113d41;}"
            "QPushButton {padding:5px 10px;}"
            "QPushButton#go:enabled, QPushButton#makeBeam:enabled, QPushButton#makeOriginalBeam:enabled {background:#096b70;"
            "color:white; border:1px solid #09575c; border-radius:4px; font-weight:bold; padding:8px;}"
            "QPushButton#go:enabled:hover, QPushButton#makeBeam:enabled:hover, QPushButton#makeOriginalBeam:enabled:hover {background:#07575a;}"
            "QLabel#summary {padding:12px; border-radius:5px; font-size:15px; font-weight:bold;}"
            "QLabel#details {padding:4px;} QLabel#message {padding:3px;}");
        auto* layout = new QVBoxLayout(content);
        layout->setContentsMargins(8, 6, 8, 8);
        tabs = new QTabWidget;
        tabs->setObjectName("beamTabs");
        layout->addWidget(tabs);
        tabs->setDocumentMode(true);
        tabs->setElideMode(Qt::ElideNone);
        tabs->tabBar()->setExpanding(true);
        auto* form = page(tabs, "参数设置");
        auto* loadPage = page(tabs, "载荷设置");
        auto* solver = page(tabs, "求解计算");
        auto* recommend = page(tabs, "尺寸推荐");
        auto* results = page(tabs, "结果展示");
        auto* report = page(tabs, "报告导出");

        auto pending = [](QVBoxLayout* layout, const QString& title, const QString& description) {
            auto* label = textBlock("heading");
            label->setText(title);
            auto* note = textBlock("hint");
            note->setText(description);
            layout->addWidget(label);
            layout->addWidget(note);
            layout->addStretch();
        };
        pending(solver, "求解计算尚未接入", "当前可在“尺寸推荐”中使用简支梁解析公式进行截面初筛。");

        {
            auto* heading = textBlock("heading");
            heading->setText("分析报告");
            auto* note = textBlock("hint");
            note->setText("报告取自“尺寸推荐”的本次计算结果；未计算时仅预览示例格式，不允许导出。");
            reportHint = textBlock("hint");
            reportHint->setText("尚未计算。");
            exportReport = new QPushButton("导出分析报告…");
            exportReport->setObjectName("exportReport");
            connect(exportReport, &QPushButton::clicked, this, &BeamRecommendationDock::openReportDialog);
            report->addWidget(heading);
            report->addWidget(note);
            report->addWidget(reportHint);
            report->addWidget(exportReport);
            report->addStretch();
        }

        paramPage = new BeamParameterPage(parent, this);
        form->addWidget(paramPage);
        form->addStretch();
        span = paramPage->spanEdit();
        width = paramPage->widthEdit();
        height = paramPage->heightEdit();
        modulus = paramPage->modulusEdit();
        limit = paramPage->limitEdit();
        connect(paramPage, &BeamParameterPage::parametersChanged, this, &BeamRecommendationDock::invalidate);
        connect(paramPage, &BeamParameterPage::nextStepRequested, this, [this] { tabs->setCurrentIndex(Loads); });

        loads = table("loadCases", {"总力 (N)", "距左端 (mm)", "摆放方式"}, 4, true);
        sections = table("candidateSections", {"宽度 b (mm)", "高度 h (mm)"}, 4, true);
        auto editor = [&](QVBoxLayout* target, const QString& title, QTableWidget* t, const char* key, auto insert) {
            auto* bar = new QHBoxLayout;
            auto* label = textBlock("heading");
            label->setText(title);
            bar->addWidget(label, 1);
            auto* add = new QPushButton("＋ 添加");
            auto* remove = new QPushButton("删除选中");
            add->setObjectName(key);
            bar->addWidget(add);
            bar->addWidget(remove);
            target->addLayout(bar);
            target->addWidget(t);
            connect(add, &QPushButton::clicked, this, [this, t, insert] {
                insert();
                t->setCurrentCell(t->rowCount() - 1, 0);
                invalidate();
            });
            connect(remove, &QPushButton::clicked, this, [this, t] {
                if (t->currentRow() < 0) return;
                t->removeRow(t->currentRow());
                invalidate();
            });
            remove->setEnabled(false);
            connect(t, &QTableWidget::itemSelectionChanged, remove, [t, remove] {
                remove->setEnabled(!t->selectedItems().isEmpty());
            });
            connect(t, &QTableWidget::cellChanged, this, &BeamRecommendationDock::invalidate);
        };
        editor(loadPage, "竖向载荷工况", loads, "addLoad", [this] {
            addCase({1500., span->text().toDouble() / 2., false});
        });
        auto* note = textBlock("hint");
        note->setText("双击数值编辑。双堆均分总力，填写左堆位置，右堆按跨中对称。");
        loadPage->addWidget(note);
        loadPage->addStretch();
        editor(recommend, "候选截面", sections, "addSection", [this] {
            addSection({width->text().toDouble(), height->text().toDouble()});
        });
        auto* rule = textBlock("rule");
        rule->setText("全部工况的最大挠度均满足限值时，优先选截面积最小的方案。仅作挠度初筛，不含自重、强度及稳定性校核。");
        recommend->addWidget(rule);

        summary = textBlock("summary");
        details = textBlock("details");
        ranking = table("sectionRanking", {"截面 (mm)", "面积 (mm²)", "最大挠度 (mm)", "判定"}, 4, false);
        responses = table("caseResults", {"工况", "最大挠度 (mm)", "位置 (mm)", "裕量 (mm)"}, 2, false);
        recommend->addWidget(summary);
        auto* resultsHeading = textBlock("heading");
        resultsHeading->setText("尺寸推荐结果");
        results->addWidget(resultsHeading);
        results->addWidget(details);
        auto* rankTitle = textBlock("heading");
        rankTitle->setText("候选截面比较  ·  选中行查看详情");
        results->addWidget(rankTitle);
        results->addWidget(ranking);
        auto* caseTitle = textBlock("heading");
        caseTitle->setText("工况明细  ·  选中工况查看受力参数");
        results->addWidget(caseTitle);
        results->addWidget(responses);
        results->addStretch();
        message = textBlock("message");
        recommend->addWidget(message);
        auto* go = new QPushButton("计算推荐尺寸");
        go->setObjectName("go");
        create = new QPushButton("生成推荐梁模型");
        create->setObjectName("makeBeam");
        auto* buttons = new QHBoxLayout;
        buttons->addWidget(go);
        buttons->addWidget(create);
        recommend->addLayout(buttons);
        view = new QPushButton("查看工况与截面对比  →");
        view->setObjectName("viewBeamResults");
        recommend->addWidget(view);
        recommend->addStretch();
        connect(view, &QPushButton::clicked, this, [this] { tabs->setCurrentIndex(Results); });
        connect(go, &QPushButton::clicked, this, &BeamRecommendationDock::calculate);
        connect(create, &QPushButton::clicked, this, &BeamRecommendationDock::createGeometry);
        connect(ranking, &QTableWidget::currentCellChanged, this, [this] { showResults(true); });
        connect(responses, &QTableWidget::currentCellChanged, this, [this] { showResults(false); });

        Beam::Input sample;
        sample.cases = {{1500., 600., false}};
        sample.candidates = {{30., 50.}, {30., 55.}, {30., 60.}, {30., 65.}};
        setInput(sample);
    }

    void BeamRecommendationDock::addCase(const Beam::LoadCase& c)
    {
        fillRow(loads, {inputNumber(c.P_N), inputNumber(c.x_mm)});
        auto* kind = new QComboBox;
        kind->addItems({"单堆", "双堆均分"});
        kind->setCurrentIndex(c.symmetricPair ? 1 : 0);
        loads->setCellWidget(loads->rowCount() - 1, 2, kind);
        connect(kind, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &BeamRecommendationDock::invalidate);
    }

    void BeamRecommendationDock::addSection(Beam::Section section)
    {
        fillRow(sections, {inputNumber(section.b_mm), inputNumber(section.h_mm)});
    }

    void BeamRecommendationDock::setInput(const Beam::Input& data)
    {
        paramPage->setFromInput(data);
        loads->setRowCount(0);
        sections->setRowCount(0);
        for (const auto& c : data.cases) addCase(c);
        for (const auto& s : data.candidates) addSection(s);
        invalidate();
    }

    void BeamRecommendationDock::invalidate()
    {
        result = {};
        ranking->setRowCount(0);
        responses->setRowCount(0);
        summary->clear();
        summary->hide();
        details->setText("暂无有效结果。请在“尺寸推荐”页计算推荐尺寸。");
        create->setEnabled(false);
        view->setEnabled(false);
        message->setText("请核对工况和候选尺寸后计算。");
        refreshReportPage();
    }

    void BeamRecommendationDock::refreshReportPage()
    {
        if (!reportHint || !exportReport) return;
        const bool ready = !result.ranked.empty() && !input.cases.empty();
        if (!ready)
        {
            reportHint->setText("尚未计算：可先预览报告格式，导出前请到“尺寸推荐”页完成计算。");
            return;
        }
        const auto* best = result.best();
        reportHint->setText(QString("本次分析：%1 个工况 · %2 个候选截面 · 原梁最大挠度 %3 mm%4")
            .arg(static_cast<int>(input.cases.size()))
            .arg(static_cast<int>(result.ranked.size()))
            .arg(mm(result.original.peak().peak_mm))
            .arg(best ? QString(" · 推荐 %1（最大挠度 %2 mm）")
                            .arg(sizeText(best->section), mm(best->peak().peak_mm))
                      : QString(" · 没有满足限值的候选截面")));
    }

    void BeamRecommendationDock::openReportDialog()
    {
        const bool ready = !result.ranked.empty() && !input.cases.empty();
        GUI::BeamAnalysisData data;
        if (ready) data = buildAnalysis(input, result);
        else
        {
            data = GUI::beamCreateDemoAnalysis();
            data.state = GUI::BeamJobState::NotRun;
            data.analysisName = QStringLiteral("示例数据（未计算）");
        }
        GUI::BeamExportDialog dialog(data, this);
        dialog.exec();
    }

    void BeamRecommendationDock::calculate()
    {
        invalidate();
        try
        {
            Beam::Input next;
            next.L_mm = readNumber(span->text(), "跨度 L");
            next.original.b_mm = readNumber(width->text(), "原宽 b");
            next.original.h_mm = readNumber(height->text(), "原高 h");
            next.E_MPa = readNumber(modulus->text(), "弹性模量 E");
            next.limit_mm = readNumber(limit->text(), "挠度限值");
            if (!loads->rowCount()) throw QString("请在“载荷设置”中至少添加一个工况。");
            if (!sections->rowCount()) throw QString("请至少添加一个候选截面。");
            for (int i = 0; i < loads->rowCount(); ++i)
            {
                const QString id = QString("“载荷设置”中工况 %1 的").arg(i + 1);
                const double force = cell(loads, i, 0, id + "总力");
                const double x = cell(loads, i, 1, id + "位置", true);
                auto* combo = qobject_cast<QComboBox*>(loads->cellWidget(i, 2));
                if (!combo) throw QString("请选择摆放方式。");
                const bool pair = combo->currentIndex() == 1;
                const double end = pair ? next.L_mm / 2. : next.L_mm;
                if (x > end)
                {
                    loads->setCurrentCell(i, 1);
                    throw id + "位置应在 0 至 " + number(end) + " mm 之间。";
                }
                next.cases.push_back({force, x, pair});
            }
            for (int i = 0; i < sections->rowCount(); ++i)
            {
                const QString id = QString("候选 %1 的").arg(i + 1);
                next.candidates.push_back({cell(sections, i, 0, id + "宽度"),
                                           cell(sections, i, 1, id + "高度")});
            }
            result = Beam::recommend(next);
            input = std::move(next);
        }
        catch (const QString& error) { message->setText(error); return; }
        catch (const std::exception&) { message->setText("计算失败，请核对数值和单位。"); return; }

        summary->show();
        view->setEnabled(true);
        const auto* best = result.best();
        if (best)
        {
            summary->setText(QString("推荐   %1 × %2 mm\n截面积 %3 mm²   ·   最大挠度 %4 mm")
                .arg(number(input.L_mm), sizeText(best->section), number(best->section.area()),
                     mm(best->peak().peak_mm)));
            summary->setStyleSheet("background:#e1f5ee;color:#07594c;");
            message->setText("已按全部工况筛选。建模使用标为“推荐”的截面。");
            create->setEnabled(true);
        }
        else
        {
            summary->setText("没有满足挠度限值的候选截面");
            summary->setStyleSheet("background:#fff1db;color:#8a4310;");
            message->setText("请增加候选截面或调整工况后重新计算。");
        }
        {
            const QSignalBlocker block(ranking);
            for (const auto& check : result.ranked)
            {
                const bool chosen = best == &check;
                fillRow(ranking, {sizeText(check.section), number(check.section.area()),
                                  mm(check.peak().peak_mm), chosen ? "推荐" : check.passes ? "满足" : "超限"}, chosen);
            }
            ranking->setCurrentCell(0, 0);
        }
        showResults(true);
        refreshReportPage();
    }

    void BeamRecommendationDock::showResults(bool changeSection)
    {
        const int row = ranking->currentRow();
        if (row < 0 || row >= static_cast<int>(result.ranked.size())) return;
        const auto& check = result.ranked[row];
        if (changeSection)
        {
            const QSignalBlocker block(responses);
            responses->setRowCount(0);
            for (int i = 0; i < static_cast<int>(check.rows.size()); ++i)
            {
                const auto& r = check.rows[i];
                fillRow(responses, {QString::number(i + 1), mm(r.peak_mm),
                                    r.peak_mm == 0. ? "—" : number(r.peak_x_mm),
                                    mm(input.limit_mm - r.peak_mm)});
            }
            responses->setCurrentCell(check.worst, 0);
        }
        const int i = responses->currentRow();
        if (i < 0 || i >= static_cast<int>(check.rows.size())) return;
        const auto& r = check.rows[i];
        const auto& c = input.cases[i];
        const QString load = c.symmetricPair
            ? QString("双堆各 %1 N，位于 %2 和 %3 mm").arg(number(c.P_N / 2.), number(c.x_mm), number(input.L_mm - c.x_mm))
            : QString("单堆 %1 N，距左端 %2 mm").arg(number(c.P_N), number(c.x_mm));
        const auto& original = result.original;
        const QString verdict = result.best()
            ? QString("推荐 %1 × %2 mm   ·   最大挠度 %3 mm\n")
                .arg(number(input.L_mm), sizeText(result.best()->section), mm(result.best()->peak().peak_mm))
            : QString("没有满足挠度限值的候选截面\n");
        details->setText(verdict
            + QString("原梁 %1 mm   ·   最大挠度 %2 mm（%3）\n")
                .arg(sizeText(original.section), mm(original.peak().peak_mm), original.passes ? "满足" : "超限")
            + QString("跨度 %1 mm   ·   E %2 MPa   ·   限值 %3 mm\n")
                .arg(number(input.L_mm), number(input.E_MPa), number(input.limit_mm))
            + QString("查看 %1 mm   ·   惯性矩 %2 mm⁴   ·   最不利工况 %3\n")
                .arg(sizeText(check.section), number(check.section.inertia())).arg(check.worst + 1)
            + QString("工况 %1   ·   %2\n").arg(i + 1).arg(load)
            + QString("跨中挠度 %1 mm   ·   左 / 右反力 %2 / %3 N\n")
                .arg(mm(r.center_mm), number(r.left_N), number(r.right_N))
            + QString("最大弯矩 %1 N·mm   ·   弯曲应力 %2 MPa")
                .arg(number(r.moment_Nmm), number(r.stress_MPa)));
    }

    void BeamRecommendationDock::createGeometry()
    {
        const auto* best = result.best();
        if (!best || !create->isEnabled()) return;
        auto* window = qobject_cast<MainWindow*>(parentWidget());
        if (!window || (window->getSketchAction() && window->getSketchAction()->isChecked()))
        {
            message->setText("请先退出草图模式。");
            return;
        }
        auto* list = FITKGLODATA->getGeometryData<Interface::FITKGeoCommandList>();
        auto* graph = FITKOPERREPO->getOperatorT<EventOper::GraphEventOperator>("GraphPreprocess");
        auto* factory = Interface::FITKInterfaceGeometryFactory::getInstance();
        if (!list || !graph || !factory) { message->setText("几何建模环境尚未就绪。"); return; }

        // XYZ correspond to span, width and vertical height. The beam axis lies on X.
        const Beam::Section& s = best->section;
        double dims[] = {input.L_mm, s.b_mm, s.h_mm};
        double base[] = {0., -s.b_mm / 2., -s.h_mm / 2.};
        using Box = Interface::FITKAbsGeoModelBox;
        std::unique_ptr<Box> box(factory->createCommandT<Box>(Interface::FITKGeoEnum::FITKGeometryComType::FGTBox));
        if (!box) { message->setText("无法创建矩形实体。"); return; }
        box->setPoint1(base);
        box->setLength(dims);
        if (!box->update() || !box->getShapeAgent())
        {
            message->setText("实体生成失败，请检查推荐尺寸。");
            return;
        }
        const QString name = list->checkName(QString("Beam-%1x%2x%3")
            .arg(number(input.L_mm), number(s.b_mm), number(s.h_mm)));
        box->setDataObjectName(name);
        const int id = box->getDataObjectID();
        list->appendDataObj(box.release());
        graph->updateGraph(id);
        window->updateGeometryTree();
        if (auto* iso = window->findChild<QAction*>("actionGUIViewISO")) iso->trigger();
        graph->reRender(true);
        create->setEnabled(false);
        message->setText("已生成 " + name + "，可在几何树中查看或导出。");
    }
}

namespace ModelOper
{
    // The menu bar action opens the shared dock. The original actions remain
    // addressable by the other modules as shortcuts to their respective pages.
    class OperBeamDesign final : public OperManagerBase
    {
        bool execGUI() override
        {
            if (!m_MainWindow) return false;
            auto* dock = m_MainWindow->findChild<QDockWidget*>("BeamRecommendationDock");
            if (!dock)
            {
                dock = new GUI::BeamRecommendationDock(m_MainWindow);
                m_MainWindow->addDockWidget(Qt::RightDockWidgetArea, dock);
            }
            auto* tabs = dock->findChild<QTabWidget*>("beamTabs");
            if (!tabs) return false;
            const QString name = _emitter ? _emitter->objectName() : QString();
            static const QHash<QString, int> destinations {
                {"actionBeamParameter", Parameters}, {"actionBeamLoad", Loads},
                {"actionBeamCalculate", Solver}, {"actionBeamRecommend", Recommendation},
                {"actionBeamResults", Results}, {"actionBeamExport", Report}
            };
            if (destinations.contains(name)) tabs->setCurrentIndex(destinations.value(name));
            if (dock->isFloating()) dock->setFloating(false);
            if (m_MainWindow->dockWidgetArea(dock) != Qt::RightDockWidgetArea)
                m_MainWindow->addDockWidget(Qt::RightDockWidgetArea, dock);
            dock->show();
            dock->raise();
            return true;
        }
    };

    Register2FITKOperatorRepo(menuBeamDesign, OperBeamDesign);
    Register2FITKOperatorRepo(actionBeamParameter, OperBeamDesign);
    Register2FITKOperatorRepo(actionBeamLoad, OperBeamDesign);
    Register2FITKOperatorRepo(actionBeamCalculate, OperBeamDesign);
    Register2FITKOperatorRepo(actionBeamRecommend, OperBeamDesign);
    Register2FITKOperatorRepo(actionBeamResults, OperBeamDesign);
    Register2FITKOperatorRepo(actionBeamExport, OperBeamDesign);
}
