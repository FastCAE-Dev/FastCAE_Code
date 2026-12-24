#include "BeamSolverPage.h"
#include "BeamStressPlot.h"
#include "FITK_Interface/FITKInterfaceGeometry/FITKAbsGeoModelBox.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>
#include <utility>

namespace
{
    struct CaseResult
    {
        BeamSolver::Result data;
        QString error;
    };

    // 工作线程只接收当次计算的参数副本，不读取界面和几何对象。
    CaseResult solveCase(const Beam::Input& input, const Beam::LoadCase& load, const QDir& root)
    {
        CaseResult result;
        try
        {
            result.data = BeamSolver::solveOne(input, load, root);
        }
        catch (const QString& error) { result.error = error; }
        catch (...) { result.error = "求解异常，请检查输入和求解器安装。"; }
        return result;
    }
}

namespace GUI
{
    BeamSolverPage::BeamSolverPage(Reader readInput, QWidget* parent)
        : QWidget(parent), m_readInput(std::move(readInput))
    {
        setObjectName("BeamSolverPage");
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        m_start = new QPushButton("开始求解");
        m_start->setObjectName("startBeamSolve");
        layout->addWidget(m_start);

        auto* form = new QFormLayout;
        layout->addLayout(form);
        m_cases = new QComboBox;
        m_cases->setObjectName("beamSolveCase");
        form->addRow("查看工况", m_cases);
        auto field = [form](const char* name, const QString& label) {
            auto* edit = new QLineEdit;
            edit->setReadOnly(true);
            edit->setObjectName(name);
            edit->setAccessibleName(label);
            form->addRow(label, edit);
            return edit;
        };
        m_peak = field("beamPeakMm", "最大节点挠度 (mm)");
        m_x = field("beamPeakXMm", "距左端位置 (mm)");
        m_limit = field("beamLimitMm", "挠度限值 (mm)");
        m_check = field("beamSolveCheck", "挠度校核");

        m_status = new QLabel;
        m_status->setObjectName("beamSolveStatus");
        m_status->setTextFormat(Qt::PlainText);
        m_status->setWordWrap(true);
        m_status->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(m_status);

        auto* bar = new QHBoxLayout;
        m_stress = new QPushButton("三维应力云图");
        m_stress->setObjectName("showBeamStress");
        m_stress->setCheckable(true);
        m_stress->setToolTip("求解成功后，在原梁上显示当前工况的弯曲正应力");
        bar->addWidget(m_stress);
        m_deflection = new QPushButton("三维挠度云图");
        m_deflection->setObjectName("showBeamDeflection");
        m_deflection->setCheckable(true);
        m_deflection->setToolTip("显示当前工况的节点下挠量，单位 mm，向下为正");
        bar->addWidget(m_deflection);
        layout->addLayout(bar);
        m_stressInfo = new QLabel;
        m_stressInfo->setObjectName("beamStressInfo");
        m_stressInfo->setTextFormat(Qt::PlainText);
        m_stressInfo->setWordWrap(true);
        layout->addWidget(m_stressInfo);

        // 几何树可以单独隐藏或重绘原梁。只在云图开启时检查，避免留下孤立的色标。
        auto* plotGuard = new QTimer(this);
        connect(plotGuard, &QTimer::timeout, this, [this] {
            if (m_plot && !m_plot->isDisplayed())
            {
                m_stress->setChecked(false);
                m_deflection->setChecked(false);
            }
        });
        for (auto* button : {m_stress, m_deflection})
        {
            connect(button, &QPushButton::toggled, this, [this, button, plotGuard](bool checked) {
                if (checked)
                {
                    auto* other = button == m_stress ? m_deflection : m_stress;
                    const QSignalBlocker block(other);
                    other->setChecked(false);
                    plotGuard->start(250);
                }
                else plotGuard->stop();
                updatePlot();
            });
        }
        connect(m_start, &QPushButton::clicked, this, &BeamSolverPage::start);
        connect(m_cases, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &BeamSolverPage::showCase);
        invalidate();
    }

    BeamSolverPage::~BeamSolverPage() = default;

    void BeamSolverPage::hideEvent(QHideEvent* event)
    {
        // 切换页面时恢复原梁，保留已经求出的数值。
        m_stress->setChecked(false);
        m_deflection->setChecked(false);
        QWidget::hideEvent(event);
    }

    void BeamSolverPage::invalidate()
    {
        m_stress->setChecked(false);
        m_stress->setEnabled(false);
        m_deflection->setChecked(false);
        m_deflection->setEnabled(false);
        m_stressInfo->hide();
        if (m_beam)
            disconnect(m_beam, &QObject::destroyed, this, &BeamSolverPage::invalidate);
        m_beam.clear();
        m_input.cases.clear();
        m_pending.clear();
        m_results.clear();
        m_cases->clear();
        m_cases->setEnabled(false);
        for (auto* box : {m_peak, m_x, m_limit, m_check}) box->clear();
        m_status->setText(m_start->isEnabled()
            ? "生成或更新原梁并设置载荷后，点击开始求解。"
            : "输入已变化。当前工况结束后请重新求解。");
    }

    void BeamSolverPage::start()
    {
        if (!m_start->isEnabled()) return;
        invalidate();
        try
        {
            auto request = m_readInput();
            m_input = std::move(request.input);
            m_beam = request.beam;
            connect(m_beam, &QObject::destroyed, this, &BeamSolverPage::invalidate);
            if (m_input.cases.empty()) throw QString("请先添加载荷工况。");
        }
        catch (const QString& error)
        {
            m_status->setText(error);
            return;
        }

        m_start->setEnabled(false);
        solveNext();
    }

    void BeamSolverPage::solveNext()
    {
        const int index = m_pending.size();
        m_status->setText(QString("OpenRadioss 正在求解工况 %1 / %2…")
            .arg(index + 1).arg(int(m_input.cases.size())));

        // 逐个工况调度。用户修改输入后，正在运行的工况正常结束，剩余工况不再启动。
        auto* watcher = new QFutureWatcher<CaseResult>(this);
        connect(watcher, &QFutureWatcher<CaseResult>::finished, this, [this, watcher, index] {
            watcher->deleteLater();
            if (m_input.cases.empty())
            {
                m_start->setEnabled(true);
                m_status->setText("输入已变化，请重新求解。");
                return;
            }

            const auto result = watcher->result();
            if (!result.error.isEmpty())
            {
                m_pending.clear();
                m_start->setEnabled(true);
                m_status->setText(QString("工况 %1 求解失败。%2").arg(index + 1).arg(result.error));
                return;
            }

            m_pending.append(result.data);
            if (m_pending.size() < int(m_input.cases.size()))
                solveNext();
            else
                showResults();
        });

        const QDir app(QCoreApplication::applicationDirPath());
        const QDir root(QDir::cleanPath(app.absoluteFilePath("../../APPRadioss/bin/OpenRadioss")));
        Beam::Input beam;
        beam.L_mm = m_input.L_mm;
        beam.original = m_input.original;
        beam.E_MPa = m_input.E_MPa;
        beam.limit_mm = m_input.limit_mm;
        watcher->setFuture(QtConcurrent::run(solveCase, beam, m_input.cases.at(index), root));
    }

    void BeamSolverPage::showResults()
    {
        m_results.swap(m_pending);
        int worst = 0;
        for (int i = 1; i < m_results.size(); ++i)
            if (m_results[i].peakMm > m_results[worst].peakMm) worst = i;

        for (int i = 0; i < m_results.size(); ++i)
        {
            const auto& load = m_input.cases.at(i);
            const QString text = QString("工况 %1  %2 N  %3").arg(i + 1)
                .arg(load.P_N, 0, 'g', 8).arg(load.symmetricPair ? "双堆均分" : "单堆");
            m_cases->addItem(text + (i == worst ? "（最大挠度）" : ""));
        }
        m_cases->setEnabled(true);
        m_stress->setEnabled(true);
        m_deflection->setEnabled(true);
        m_cases->setCurrentIndex(worst);
        m_status->setText(m_results[worst].passes ? "所有工况均满足挠度限值。"
            : QString("存在超限工况，工况 %1 的挠度最大。").arg(worst + 1));
        m_start->setEnabled(true);
    }

    void BeamSolverPage::showCase(int index)
    {
        if (index < 0 || index >= m_results.size()) return;
        const auto& r = m_results[index];
        m_peak->setText(QString::number(r.peakMm, 'g', 9));
        m_x->setText(QString::number(r.peakXMm, 'g', 9));
        m_limit->setText(QString::number(r.limitMm, 'g', 9));
        m_check->setText(r.passes ? "最大节点挠度 ≤ 限值，满足" : "最大节点挠度 > 限值，超限");
        if (m_plot) updatePlot();
    }

    void BeamSolverPage::updatePlot()
    {
        m_plot.reset();
        m_stressInfo->hide();
        m_stress->setText("三维应力云图");
        m_deflection->setText("三维挠度云图");
        const bool down = m_deflection->isChecked();
        if (!down && !m_stress->isChecked()) return;

        const int index = m_cases->currentIndex();
        try
        {
            if (!m_beam || index < 0 || index >= m_results.size())
                throw QString("请先生成原梁并完成求解。");
            const auto& result = m_results[index];
            m_plot.reset(new BeamStressPlot);
            m_plot->show(*m_beam, m_input, result,
                down ? BeamStressPlot::Field::Deflection : BeamStressPlot::Field::Stress);
            if (down)
            {
                m_deflection->setText("关闭挠度云图");
                m_stressInfo->setText(QString("最大节点下挠 %1 mm，距左端 %2 mm。黑线标出所在截面。")
                    .arg(result.peakMm, 0, 'g', 6).arg(result.peakXMm, 0, 'g', 6));
            }
            else
            {
                m_stress->setText("关闭应力云图");
                m_stressInfo->setText(QString("弯曲正应力 σₓ（梁单元）\n上缘受压 −%1 MPa，下缘受拉 +%1 MPa")
                    .arg(result.maxAbsStressMPa, 0, 'g', 5));
            }
        }
        catch (const QString& message)
        {
            (down ? m_deflection : m_stress)->setChecked(false);
            m_stressInfo->setText(message);
        }
        m_stressInfo->show();
    }
}
