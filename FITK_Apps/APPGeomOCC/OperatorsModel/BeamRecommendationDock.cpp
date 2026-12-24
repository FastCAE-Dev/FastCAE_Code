#include "BeamRecommendationDock.h"
#include "BeamParameterPage.h"
#include "BeamSolverPage.h"
#include "BeamStressPlot.h"
#include "FITK_Kernel/FITKAppFramework/FITKRunTimeSetting.h"
#include "GUIFrame/BeamAnalysisData.h"
#include "GUIFrame/BeamExportDialog.h"
#include "BeamProfile.h"

#include "OperManagerBase.h"
#include "FITK_Kernel/FITKAppFramework/FITKAppFramework.h"
#include "FITK_Kernel/FITKAppFramework/FITKGlobalData.h"
#include "FITK_Interface/FITKInterfaceGeometry/FITKGeoCommandList.h"
#include "FITK_Interface/FITKInterfaceGeometry/FITKGeoInterfaceFactory.h"
#include "FITK_Interface/FITKInterfaceGeometry/FITKAbsGeoModelBox.h"
#include "OperatorsInterface/GraphEventOperator.h"

#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFutureWatcher>
#include <QSet>
#include <QTemporaryDir>
#include <QtConcurrent>
#include <QRegularExpression>
#include "BeamLoadWidget.h"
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

    struct RecommendationRun
    {
        Beam::Result result, analytic;
        QString error;
    };

    QString number(double value) { return QString::number(value, 'g', 12); }

    QString inputNumber(double value) { return QString::number(value, 'g', QLocale::FloatingPointShortest); }

    QString mm(double value)
    {
        return (value == 0. || std::abs(value) >= 0.0001)
            ? QString::number(value, 'f', 5) : number(value);
    }

    QString solverValue(double value)
    {
        return QString::number(value, 'g', 9);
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
                item->setBackground(QColor("#E7E7E7"));
                item->setForeground(QColor("#303030"));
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

    // 检查本次计算对应的原梁是否存在，且与输入框中的几何尺寸一致。
    Interface::FITKAbsGeoModelBox* checkOriginalBeam(const Beam::Input& in)
    {
        auto* setting = FITKGLODATA ? FITKGLODATA->getRunTimeSetting() : nullptr;
        auto* list = FITKGLODATA ? FITKGLODATA->getGeometryData<Interface::FITKGeoCommandList>() : nullptr;
        const int id = setting ? setting->getValueT<int>("Beam/original_cmd_id") : -1;
        auto* box = (list && id > 0)
            ? dynamic_cast<Interface::FITKAbsGeoModelBox*>(list->getDataByID(id)) : nullptr;
        if (!box || !box->getShapeAgent())
            throw QString("请先在参数设置页生成原梁模型。");
        double size[3] = {};
        box->getLength(size);
        if (!qFuzzyCompare(size[0], in.L_mm) || !qFuzzyCompare(size[1], in.original.b_mm)
            || !qFuzzyCompare(size[2], in.original.h_mm))
            throw QString("尺寸已改变，请先在参数设置页更新原梁模型。");
        return box;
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

    // 批量求解的单项返回：成功时带结果，失败时带原因。
    struct SolveOut
    {
        BeamSolver::Result data;
        QString error;
    };

    QString reportRowKey(double b, double h, int caseIndex)
    {
        return QStringLiteral("%1|%2|%3")
            .arg(QString::number(b, 'g', 12))
            .arg(QString::number(h, 'g', 12))
            .arg(caseIndex);
    }

    // 把“尺寸推荐”页的输入与结果映射成导出模块使用的数据。
    // solved 非空时，命中的组改用 OpenRadioss 求解值，其余保留解析解。
    GUI::BeamAnalysisData buildAnalysis(const Beam::Input& in, const Beam::Result& res,
                                        const QHash<QString, BeamSolver::Result>* solved)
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

        // 原梁截面可能同时出现在候选列表中，此时标注为「原梁（兼候选）」。
        bool originalInCandidates = false;
        for (const auto& check : res.ranked)
        {
            if (std::fabs(check.section.b_mm - in.original.b_mm) < 1e-9 &&
                std::fabs(check.section.h_mm - in.original.h_mm) < 1e-9)
            {
                originalInCandidates = true;
                break;
            }
        }

        // 原梁截面可能同时出现在候选列表中，按截面去重，避免同一组数据写两遍。
        QSet<QString> seenSections;
        auto append = [&data, &in, solved, &seenSections, originalInCandidates](
                          const Beam::Check& check, bool isOriginal)
        {
            const QString sectionKey = reportRowKey(check.section.b_mm, check.section.h_mm, -1);
            if (seenSections.contains(sectionKey)) return;
            seenSections.insert(sectionKey);

            data.candidateHeightsMm.append(check.section.h_mm);
            const int count = static_cast<int>(std::min(check.rows.size(), in.cases.size()));
            for (int i = 0; i < count; ++i)
            {
                GUI::BeamResultRow row;
                row.loadN = in.cases[i].P_N;
                row.heightMm = check.section.h_mm;
                row.deflectionMm = check.rows[i].peak_mm;
                row.peakXMm = in.L_mm / 2.0;
                row.passed = GUI::beamWithinLimit(row.deflectionMm, in.limit_mm);
                row.source = GUI::BeamRowSource::Analytic;
                if (isOriginal)
                    row.roleText = originalInCandidates ? QStringLiteral("原梁（兼候选）")
                                                        : QStringLiteral("原梁");

                if (solved)
                {
                    const auto it = solved->constFind(
                        reportRowKey(check.section.b_mm, check.section.h_mm, i));
                    if (it != solved->constEnd())
                    {
                        row.deflectionMm = it->peakMm;
                        row.peakXMm = it->peakXMm;
                        row.passed = it->passes;
                        row.source = GUI::BeamRowSource::Solver;
                        ++data.solvedRowCount;
                    }
                }
                data.results.append(row);
            }
        };
        append(res.original, true);
        for (const auto& check : res.ranked) append(check, false);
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
            "QTabBar::tab {padding:8px 5px; background:#ECECEC; color:#333333; border-bottom:2px solid transparent;}"
            "QTabBar::tab:selected {background:#ffffff; color:#222222; border-bottom-color:#777777; font-weight:bold;}"
            "QTabBar::tab:hover:!selected {background:#E2E2E2;}"
            "QLabel#heading {font-weight:600; padding-top:3px;}"
            "QLabel#hint, QLabel#rule {color:#555555; padding:6px; background:#F0F0F0; border-radius:4px;}"
            "QLineEdit {padding:4px; min-width:64px;} QTableWidget {selection-background-color:#DADADA;selection-color:#222222;}"
            "QPushButton {padding:5px 10px;}"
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

        {
            auto* heading = textBlock("heading");
            heading->setText("分析报告");
            auto* note = textBlock("hint");
            note->setText("报告取自“尺寸推荐”的本次计算结果。可直接用解析解导出，"
                          "也可先用 OpenRadioss 逐组求解后再导出，报告中会标注每组数据来源。");
            reportHint = textBlock("hint");
            reportHint->setText("尚未计算。");
            exportReport = new QPushButton("用 OpenRadioss 求解并生成报告");
            exportReport->setObjectName("exportReport");
            analyticReport = new QPushButton("仅用解析解生成报告");
            analyticReport->setObjectName("exportAnalytic");
            cancelReport = new QPushButton("取消求解");
            cancelReport->setObjectName("cancelSolve");
            cancelReport->hide();
            connect(exportReport, &QPushButton::clicked, this, [this] { openReportDialog(true); });
            connect(analyticReport, &QPushButton::clicked, this, [this] { openReportDialog(false); });
            connect(cancelReport, &QPushButton::clicked, this, [this] {
                cancelSolve = true;
                reportHint->setText("正在取消求解，已完成的结果会保留…");
            });
            report->addWidget(heading);
            report->addWidget(note);
            report->addWidget(reportHint);
            report->addWidget(exportReport);
            report->addWidget(analyticReport);
            report->addWidget(cancelReport);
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

        // 创建页面时只保存读取方法。用户点击求解时才读取并校验输入。
        solverPage = new BeamSolverPage([this] {
            const auto data = readBeamInput();
            auto* box = checkOriginalBeam(data);
            return BeamSolverPage::Request{data, box};
        });
        solver->addWidget(solverPage);
        solver->addStretch();

        auto inputsChanged = [this] {
            solverPage->invalidate();
            invalidate();
        };
        connect(paramPage, &BeamParameterPage::parametersChanged, this, inputsChanged);
        connect(paramPage, &BeamParameterPage::nextStepRequested, this, [this] { tabs->setCurrentIndex(Loads); });

        loads = new BeamLoadWidget(span, inputsChanged);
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
        loadPage->addWidget(loads);
        loadPage->addStretch();
        editor(recommend, "候选截面", sections, "addSection", [this] {
            addSection({width->text().toDouble(), height->text().toDouble()});
        });
        auto* rule = textBlock("rule");
        rule->setText("OpenRadioss 逐工况校核最大节点挠度，全部合格后优先选截面积最小的方案。不含自重、强度及稳定性校核。");
        recommend->addWidget(rule);

        summary = textBlock("summary");
        details = textBlock("details");
        ranking = table("sectionRanking", {"截面 (mm)", "面积 (mm²)", "最大挠度 (mm)", "判定"}, 4, false);
        responses = table("caseResults", {"工况", "最大挠度 (mm)", "位置 (mm)", "裕量 (mm)"}, 4, false);
        recommend->addWidget(summary);
        emptyState = textBlock("emptyResults");
        emptyState->setText("暂无尺寸推荐结果。\n请先在“尺寸推荐”页计算推荐尺寸。");
        startButton = new QPushButton("前往尺寸推荐");
        startButton->setObjectName("openRecommendation");
        connect(startButton, &QPushButton::clicked, this, [this] { tabs->setCurrentIndex(Recommendation); });
        results->addWidget(emptyState);
        results->addWidget(startButton);
        resultBody = new QWidget;
        resultBody->setObjectName("recommendationResults");
        auto* body = new QVBoxLayout(resultBody);
        body->setContentsMargins(0, 0, 0, 0);
        body->setSpacing(7);
        verdict = textBlock("resultVerdict");
        body->addWidget(verdict);
        originalComparison = textBlock("originalComparison");
        originalComparison->setStyleSheet("background:white; color:#333333; padding:6px; border-radius:4px;");
        body->addWidget(originalComparison);
        auto* picks = new QHBoxLayout;
        sectionChoice = new QComboBox;
        caseChoice = new QComboBox;
        sectionChoice->setObjectName("resultSection");
        caseChoice->setObjectName("resultCase");
        sectionChoice->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        caseChoice->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        picks->addWidget(sectionChoice, 6);
        picks->addWidget(caseChoice, 5);
        body->addLayout(picks);

        auto* chart = new QWidget;
        chart->setObjectName("profileCard");
        auto* chartLayout = new QVBoxLayout(chart);
        chartLayout->setContentsMargins(8, 7, 8, 3);
        chartLayout->setSpacing(0);
        auto* chartBar = new QHBoxLayout;
        auto* caption = textBlock("heading");
        caption->setText("沿梁分布");
        chartBar->addWidget(caption, 1);
        auto* metric = new QComboBox;
        metric->setObjectName("profileMetric");
        metric->addItems({"节点挠度 (mm)", "弯矩 (N·mm)", "下缘弯曲应力 (MPa)"});
        chartBar->addWidget(metric);
        chartLayout->addLayout(chartBar);
        profile = new BeamProfile;
        chartLayout->addWidget(profile);
        auto* chartHint = textBlock("profileHint");
        chartHint->setText("纵轴自动缩放  ·  移动鼠标查看沿梁数值");
        chartHint->setAlignment(Qt::AlignCenter);
        chartLayout->addWidget(chartHint);
        body->addWidget(chart);
        connect(metric, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int index) {
            profile->setMetric(static_cast<BeamProfile::Metric>(index));
        });
        caseStats = textBlock("caseStats");
        body->addWidget(caseStats);
        body->addWidget(details);

        auto* comparisons = new QTabWidget;
        comparisons->setObjectName("resultComparisons");
        comparisons->setDocumentMode(true);
        comparisons->addTab(ranking, "候选截面比较");
        comparisons->addTab(responses, "所选截面工况明细");
        body->addWidget(comparisons);
        results->addWidget(resultBody);
        results->addStretch();
        resultBody->setStyleSheet(
            "QWidget#profileCard {background:white; border-radius:5px;}"
            "QLabel#heading {color:#333333;}"
            "QLabel#profileHint {color:#666666; padding:0 0 5px;}"
            "QLabel#details {background:white; color:#333333; padding:8px; border-radius:4px;}"
            "QComboBox {padding:4px 6px;}"
            "QLabel#caseStats {padding:6px; font-weight:bold; border-radius:3px;}");
        connect(sectionChoice, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this](int row) { if (row >= 0) ranking->setCurrentCell(row, 0); });
        connect(caseChoice, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this](int row) { if (row >= 0) responses->setCurrentCell(row, 0); });
        message = textBlock("message");
        recommend->addWidget(message);
        go = new QPushButton("计算推荐尺寸");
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

    void BeamRecommendationDock::addSection(Beam::Section section)
    {
        fillRow(sections, {inputNumber(section.b_mm), inputNumber(section.h_mm)});
    }

    void BeamRecommendationDock::setInput(const Beam::Input& data)
    {
        solverPage->invalidate();
        paramPage->setFromInput(data);
        loads->setCases(data.cases);
        sections->setRowCount(0);
        for (const auto& s : data.candidates) addSection(s);
        invalidate();
    }

    void BeamRecommendationDock::invalidate()
    {
        // 参数或载荷变化后，已算结果与求解结果都不再可信。
        if (recommendationCancelled) recommendationCancelled->store(true);
        if (solving)
        {
            cancelSolve = true;
            openAfterSolve = false;
        }
        else
        {
            resetSolveTasks();
        }
        recommendation = {};
        result = {};
        resultBody->hide();
        emptyState->show();
        startButton->show();
        profile->clear();
        sectionChoice->clear();
        caseChoice->clear();
        verdict->clear();
        originalComparison->clear();
        caseStats->clear();
        ranking->setRowCount(0);
        responses->setRowCount(0);
        summary->clear();
        summary->hide();
        details->clear();
        create->setEnabled(false);
        view->setEnabled(false);
        message->setText(recommendationCancelled
            ? "输入已变化，当前工况结束后请重新计算。" : "请核对工况和候选尺寸后计算。");
        refreshReportPage();
    }

    void BeamRecommendationDock::refreshReportPage()
    {
        if (!reportHint || !exportReport) return;

        if (solving)
        {
            exportReport->setEnabled(false);
            analyticReport->setEnabled(false);
            cancelReport->show();
            return;
        }

        cancelReport->hide();
        exportReport->setEnabled(true);
        analyticReport->setEnabled(true);

        const bool ready = !result.ranked.empty() && !input.cases.empty();
        if (!ready)
        {
            reportHint->setText("尚未计算：可先预览报告格式，导出前请到“尺寸推荐”页完成计算。");
            return;
        }
        const auto* best = result.best();
        QString text = QString("本次分析：%1 个工况 · %2 个候选截面 · 原梁最大挠度 %3 mm%4")
            .arg(static_cast<int>(input.cases.size()))
            .arg(static_cast<int>(result.ranked.size()))
            .arg(mm(result.original.peak().peak_mm))
            .arg(best ? QString(" · 推荐 %1（最大挠度 %2 mm）")
                            .arg(sizeText(best->section), mm(best->peak().peak_mm))
                      : QString(" · 没有满足限值的候选截面"));

        int ok = 0;
        for (bool flag : solveOk) if (flag) ++ok;
        if (ok > 0)
            text += QString("\n上次求解：%1 / %2 组由 OpenRadioss 完成，报告将优先使用求解值。")
                        .arg(ok).arg(solveTasks.size());
        if (!solveError.isEmpty())
            text += QString("\n求解异常：%1").arg(solveError);

        reportHint->setText(text);
    }

    void BeamRecommendationDock::openReportDialog(bool useSolverResults)
    {
        // 选择求解路径时，先完成批量求解，成功后自动弹出同一个报告界面。
        if (useSolverResults)
        {
            startBatchSolve();
            return;
        }

        const bool ready = !result.ranked.empty() && !input.cases.empty();
        GUI::BeamAnalysisData data;
        if (ready)
        {
            data = buildAnalysis(input, result, nullptr);
            data.imageNote = QStringLiteral("本次仅使用解析解，未生成三维云图。");
        }
        else
        {
            data = GUI::beamCreateDemoAnalysis();
            data.state = GUI::BeamJobState::NotRun;
            data.analysisName = QStringLiteral("示例数据（未计算）");
        }
        GUI::BeamExportDialog dialog(data, this);
        dialog.exec();
    }

    void BeamRecommendationDock::resetSolveTasks()
    {
        solveTasks.clear();
        solveResults.clear();
        solveOk.clear();
        solveIndex = 0;
        solveError.clear();
        cancelSolve = false;
    }

    void BeamRecommendationDock::startBatchSolve()
    {
        if (solving) return;

        const bool ready = !result.ranked.empty() && !input.cases.empty();
        if (!ready)
        {
            openReportDialog(false);
            return;
        }

        resetSolveTasks();

        // 报告包含原梁与全部候选截面，逐组求解。
        QVector<Beam::Section> reportSections;
        reportSections.append(input.original);
        for (const auto& check : result.ranked) reportSections.append(check.section);

        // 原梁可能与某个候选截面重复，按截面去重，避免重复求解同一组。
        QSet<QString> seenSections;
        for (const auto& section : reportSections)
        {
            const QString key = reportRowKey(section.b_mm, section.h_mm, -1);
            if (seenSections.contains(key)) continue;
            seenSections.insert(key);

            for (int i = 0; i < input.cases.size(); ++i)
                solveTasks.append({ section.b_mm, section.h_mm, i });
        }

        solveResults.resize(solveTasks.size());
        solveOk.fill(false, solveTasks.size());
        solving = true;
        cancelSolve = false;
        openAfterSolve = true;
        solveError.clear();
        refreshReportPage();
        solveNextTask();
    }

    void BeamRecommendationDock::solveNextTask()
    {
        if (!solving) return;

        if (cancelSolve || solveIndex >= solveTasks.size())
        {
            finishBatchSolve();
            return;
        }

        const SolveTask task = solveTasks.at(solveIndex);
        const Beam::Section section{ task.bMm, task.hMm };
        reportHint->setText(
            QString("正在用 OpenRadioss 求解 第 %1 / %2 组（%3，工况 %4）…")
                .arg(solveIndex + 1)
                .arg(solveTasks.size())
                .arg(sizeText(section))
                .arg(task.caseIndex + 1));

        const QDir root(QDir::cleanPath(
            QDir(QCoreApplication::applicationDirPath())
                .absoluteFilePath("../../APPRadioss/bin/OpenRadioss")));

        Beam::Input beam;
        beam.L_mm = input.L_mm;
        beam.original = section;
        beam.E_MPa = input.E_MPa;
        beam.limit_mm = input.limit_mm;

        const Beam::LoadCase load = input.cases.at(task.caseIndex);
        const int index = solveIndex;

        auto* watcher = new QFutureWatcher<SolveOut>(this);
        connect(watcher, &QFutureWatcher<SolveOut>::finished, this, [this, watcher, index] {
            const SolveOut out = watcher->result();
            watcher->deleteLater();
            if (index >= 0 && index < solveResults.size())
            {
                solveResults[index] = out.data;
                solveOk[index] = out.error.isEmpty();
                if (!out.error.isEmpty() && solveError.isEmpty()) solveError = out.error;
            }
            ++solveIndex;
            solveNextTask();
        });

        watcher->setFuture(QtConcurrent::run([beam, load, root]() -> SolveOut {
            SolveOut out;
            try
            {
                out.data = BeamSolver::solveOne(beam, load, root);
            }
            catch (const QString& reason)
            {
                out.error = reason;
            }
            catch (const std::exception& reason)
            {
                out.error = QString::fromUtf8(reason.what());
            }
            return out;
        }));
    }

    void BeamRecommendationDock::finishBatchSolve()
    {
        solving = false;
        cancelReport->hide();
        exportReport->setEnabled(true);
        analyticReport->setEnabled(true);

        // 输入变化导致的取消：只清理，不弹报告。
        if (!openAfterSolve)
        {
            resetSolveTasks();
            refreshReportPage();
            return;
        }
        openAfterSolve = false;

        QHash<QString, BeamSolver::Result> solved;
        for (int i = 0; i < solveTasks.size() && i < solveResults.size(); ++i)
        {
            if (!solveOk.value(i, false)) continue;
            const SolveTask& task = solveTasks.at(i);
            solved.insert(reportRowKey(task.bMm, task.hMm, task.caseIndex), solveResults.at(i));
        }

        if (solved.isEmpty())
        {
            const QString reason = solveError.isEmpty() ? QStringLiteral("未知原因") : solveError;
            reportHint->setText(QString("求解未完成：%1\n可改用“仅用解析解生成报告”。").arg(reason));
            return;
        }

        GUI::BeamAnalysisData data = buildAnalysis(input, result, &solved);
        attachReportImages(data, solved);
        if (!solveError.isEmpty())
            data.analysisName += QStringLiteral("（部分组使用解析解）");

        GUI::BeamExportDialog dialog(data, this);
        dialog.exec();
        refreshReportPage();
    }

    // 为报告截取各工况的三维云图；截图失败时降级为文字说明，不影响其余内容导出。
    void BeamRecommendationDock::attachReportImages(GUI::BeamAnalysisData& data,
                                                    const QHash<QString, BeamSolver::Result>& solved)
    {
        if (!imageDir) imageDir.reset(new QTemporaryDir);
        if (!imageDir->isValid())
        {
            data.imageNote = QStringLiteral("无法创建临时目录，未生成三维云图。");
            return;
        }

        Interface::FITKAbsGeoModelBox* box = nullptr;
        try
        {
            box = checkOriginalBeam(input);
        }
        catch (const QString& reason)
        {
            data.imageNote = QStringLiteral("%1未生成三维云图。").arg(reason);
            return;
        }

        QString lastError;
        int index = 0;
        for (int i = 0; i < input.cases.size(); ++i)
        {
            const auto it = solved.constFind(
                reportRowKey(input.original.b_mm, input.original.h_mm, i));
            if (it == solved.constEnd())
            {
                if (lastError.isEmpty()) lastError = QStringLiteral("缺少原梁的求解结果");
                continue;
            }

            const BeamSolver::Result& result = it.value();
            for (int fieldIndex = 0; fieldIndex < 2; ++fieldIndex)
            {
                const bool deflection = fieldIndex == 1;
                const QString path = imageDir->filePath(
                    QStringLiteral("beam-%1-%2.png").arg(++index).arg(deflection ? "d" : "s"));
                try
                {
                    BeamStressPlot plot;
                    plot.show(*box, input, result,
                              deflection ? BeamStressPlot::Field::Deflection
                                         : BeamStressPlot::Field::Stress);
                    if (!plot.saveImage(path))
                        throw QStringLiteral("三维视图截图失败，请确认原梁在三维窗口中可见");

                    GUI::BeamReportImage image;
                    image.loadN = input.cases[i].P_N;
                    image.fieldText = deflection ? QStringLiteral("挠度云图") : QStringLiteral("应力云图");
                    image.path = path;
                    image.caption = deflection
                        ? QStringLiteral("载荷 %1 N：竖向挠度分布，最大下挠 %2 mm，位于距左端 %3 mm 处")
                              .arg(number(input.cases[i].P_N), solverValue(result.peakMm),
                                   solverValue(result.peakXMm))
                        : QStringLiteral("载荷 %1 N：弯曲正应力 σx 分布，最大绝对值 %2 MPa")
                              .arg(number(input.cases[i].P_N),
                                   solverValue(result.maxAbsStressMPa));
                    data.images.append(image);
                }
                catch (const QString& reason)
                {
                    if (lastError.isEmpty()) lastError = reason;
                }
            }
        }

        if (data.images.isEmpty())
            data.imageNote = QStringLiteral("%1，未生成三维云图。")
                                 .arg(lastError.isEmpty() ? QStringLiteral("没有可用的求解结果")
                                                          : lastError);
        else if (!lastError.isEmpty())
            data.imageNote = QStringLiteral("部分云图未生成：%1").arg(lastError);
    }

    Beam::Input BeamRecommendationDock::readBeamInput()
    {
        Beam::Input next;
        next.L_mm = readNumber(span->text(), "跨度 L");
        next.original.b_mm = readNumber(width->text(), "原宽 b");
        next.original.h_mm = readNumber(height->text(), "原高 h");
        next.E_MPa = readNumber(modulus->text(), "弹性模量 E");
        next.limit_mm = readNumber(limit->text(), "挠度限值");
        next.cases = loads->readCases();
        return next;
    }

    void BeamRecommendationDock::calculate()
    {
        if (recommendationCancelled) return;
        if (solving) { message->setText("报告正在求解，请结束后再计算推荐尺寸。"); return; }
        invalidate();
        try
        {
            Beam::Input next = readBeamInput();
            if (!sections->rowCount()) throw QString("请至少添加一个候选截面。");
            for (int i = 0; i < sections->rowCount(); ++i)
            {
                const QString id = QString("候选 %1 的").arg(i + 1);
                next.candidates.push_back({cell(sections, i, 0, id + "宽度"),
                                           cell(sections, i, 1, id + "高度")});
            }
            input = std::move(next);
        }
        catch (const QString& error) { message->setText(error); return; }
        catch (const std::exception&) { message->setText("计算失败，请核对数值和单位。"); return; }

        const QDir app(QCoreApplication::applicationDirPath());
        const QDir root(QDir::cleanPath(app.absoluteFilePath("../../APPRadioss/bin/OpenRadioss")));
        go->setEnabled(false);
        message->setText(QString("OpenRadioss 正在校核原梁和 %1 个候选截面，每个截面 %2 个工况…")
            .arg(int(input.candidates.size())).arg(int(input.cases.size())));
        auto cancelled = std::make_shared<std::atomic_bool>(false);
        recommendationCancelled = cancelled;
        auto* watcher = new QFutureWatcher<RecommendationRun>(this);
        connect(watcher, &QObject::destroyed, [cancelled] { cancelled->store(true); });
        connect(watcher, &QFutureWatcher<RecommendationRun>::finished, this, [this, watcher] {
            watcher->deleteLater();
            go->setEnabled(true);
            const bool stale = recommendationCancelled->load();
            recommendationCancelled.reset();
            if (stale)
            {
                message->setText("输入已变化，请重新计算推荐尺寸。");
                return;
            }
            auto run = watcher->result();
            if (!run.error.isEmpty())
            {
                message->setText(run.error);
                return;
            }
            recommendation = std::move(run.result);
            result = std::move(run.analytic);
            showRecommendation();
        });
        // 后台只持有本次输入副本。所有工况成功且输入仍有效时，才发布整批推荐。
        watcher->setFuture(QtConcurrent::run([snapshot = input, root, cancelled]() -> RecommendationRun {
            RecommendationRun run;
            try
            {
                run.result = Beam::recommendWithSolver(snapshot, root, cancelled.get());
                // 继续单独提供原解析数据，保持报告页的两种数据来源。
                run.analytic = Beam::recommend(snapshot);
            }
            catch (const QString& error) { run.error = error; }
            catch (...) { run.error = "推荐计算失败，请检查输入和 OpenRadioss 安装。"; }
            return run;
        }));
    }

    void BeamRecommendationDock::showRecommendation()
    {
        summary->show();
        view->setEnabled(true);
        const auto* best = recommendation.best();
        emptyState->hide();
        startButton->hide();
        resultBody->show();
        const auto& original = recommendation.original;
        originalComparison->setText(QString("原梁 %1 mm   ·   最大节点挠度 %2 mm   ·   %3")
            .arg(sizeText(original.section), solverValue(original.peak().peak_mm), original.passes ? "满足" : "超限"));
        const auto passed = std::count_if(recommendation.ranked.begin(), recommendation.ranked.end(),
                                          [](const Beam::Check& c) { return c.passes; });
        verdict->setStyleSheet(best
            ? "background:#E7E7E7; color:#303030; padding:10px; font-weight:bold; border-radius:5px;"
            : "background:#F0F0F0; color:#444444; padding:10px; font-weight:bold; border-radius:5px;");
        verdict->setText(best
            ? QString("推荐  %1 × %2 mm    ·    %3 / %4 个截面合格\n最不利工况 %5    ·    最大挠度 %6 mm")
                  .arg(number(input.L_mm), sizeText(best->section)).arg(int(passed)).arg(int(recommendation.ranked.size()))
                  .arg(best->worst + 1).arg(solverValue(best->peak().peak_mm))
            : QString("没有满足限值的截面    ·    %1 个候选均超限\n可切换候选和工况，查看超限位置与幅度。")
                  .arg(int(recommendation.ranked.size())));
        {
            const QSignalBlocker block(sectionChoice);
            for (const auto& candidate : recommendation.ranked)
                sectionChoice->addItem(QString("%1  ·  %2 mm")
                    .arg(&candidate == best ? "推荐" : candidate.passes ? "满足" : "超限",
                         sizeText(candidate.section)));
        }
        if (best)
        {
            summary->setText(QString("推荐   %1 × %2 mm\n截面积 %3 mm²   ·   最大挠度 %4 mm")
                .arg(number(input.L_mm), sizeText(best->section), number(best->section.area()),
                     solverValue(best->peak().peak_mm)));
            summary->setStyleSheet("background:#E7E7E7;color:#303030;");
            message->setText("OpenRadioss 已完成全部工况校核。建模使用标为“推荐”的截面。");
            create->setEnabled(true);
        }
        else
        {
            summary->setText("没有满足挠度限值的候选截面");
            summary->setStyleSheet("background:#F0F0F0;color:#444444;");
            message->setText("请增加候选截面或调整工况后重新计算。");
        }
        {
            const QSignalBlocker block(ranking);
            for (const auto& check : recommendation.ranked)
            {
                const bool chosen = best == &check;
                fillRow(ranking, {sizeText(check.section), number(check.section.area()),
                                  solverValue(check.peak().peak_mm), chosen ? "推荐" : check.passes ? "满足" : "超限"}, chosen);
            }
            ranking->setCurrentCell(0, 0);
        }
        showResults(true);
        refreshReportPage();
    }

    void BeamRecommendationDock::showResults(bool changeSection)
    {
        const int row = ranking->currentRow();
        if (row < 0 || row >= static_cast<int>(recommendation.ranked.size())) return;
        const auto& check = recommendation.ranked[row];
        const QSignalBlocker guardSection(sectionChoice);
        const QSignalBlocker guardCase(caseChoice);
        sectionChoice->setCurrentIndex(row);
        if (changeSection)
        {
            const QSignalBlocker block(responses);
            responses->setRowCount(0);
            caseChoice->clear();
            for (int i = 0; i < static_cast<int>(check.rows.size()); ++i)
            {
                const auto& r = check.rows[i];
                const auto& load = input.cases[i];
                caseChoice->addItem(QString("%1%2 · %3 N").arg(loads->caseName(i))
                    .arg(i == check.worst ? " (最不利)" : "", number(load.P_N)));
                fillRow(responses, {loads->caseName(i), solverValue(r.peak_mm),
                                    r.peak_mm == 0. ? "—" : number(r.peak_x_mm),
                                    solverValue(input.limit_mm - r.peak_mm)}, i == check.worst);
                if (r.peak_mm > input.limit_mm)
                    responses->item(i, 3)->setForeground(QColor("#555555"));
            }
            responses->setCurrentCell(check.worst, 0);
        }
        const int i = responses->currentRow();
        if (i < 0 || i >= static_cast<int>(check.rows.size())) return;
        caseChoice->setCurrentIndex(i);
        const auto& r = check.rows[i];
        profile->setCase(input, check, i);
        const bool pass = r.peak_mm <= input.limit_mm;
        caseStats->setStyleSheet(pass ? "background:#E7E7E7;color:#303030;" : "background:#F0F0F0;color:#444444;");
        caseStats->setText(QString("挠度%1   ·   峰值 %2 mm   ·   %3 %4 mm")
            .arg(pass ? "满足" : "超限", solverValue(r.peak_mm), pass ? "裕量" : "超出",
                 solverValue(std::abs(input.limit_mm - r.peak_mm))));
        details->setText(
            QString("查看 %1 mm   ·   面积 %2 mm²   ·   惯性矩 %3 mm⁴\n")
                .arg(sizeText(check.section), number(check.section.area()), number(check.section.inertia()))
            + QString("跨度 %1 mm   ·   E %2 MPa   ·   限值 %3 mm\n")
                .arg(number(input.L_mm), number(input.E_MPa), number(input.limit_mm))
            + QString("跨中挠度（节点插值）%1 mm\n理论值 · 左 / 右反力 %2 / %3 N\n")
                .arg(solverValue(r.center_mm), number(r.left_N), number(r.right_N))
            + QString("最大弯矩 %1 N·mm   ·   最大绝对应力 %2 MPa")
                .arg(solverValue(r.moment_Nmm), solverValue(r.stress_MPa)));
    }

    void BeamRecommendationDock::createGeometry()
    {
        const auto* best = recommendation.best();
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
