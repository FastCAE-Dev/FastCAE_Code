#pragma once

#include "BeamSolver.h"
#include <QWidget>
#include <functional>
#include <memory>
#include <QPointer>

namespace Interface { class FITKAbsGeoModelBox; }

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;

namespace GUI
{
    class BeamStressPlot;

    class BeamSolverPage final : public QWidget
    {
        Q_OBJECT
    public:
        struct Request
        {
            Beam::Input input;
            Interface::FITKAbsGeoModelBox* beam;
        };
        using Reader = std::function<Request()>;
        explicit BeamSolverPage(Reader readInput, QWidget* parent = nullptr);
        ~BeamSolverPage() override;
        void invalidate();

        // 供其他页面在界面线程读取。只提供全部成功且输入未变的结果。
        QVector<BeamSolver::Result> results() const { return m_results; }

    private:
        void start();
        void solveNext();
        void showResults();
        void showCase(int index);
        void updatePlot();
        void hideEvent(QHideEvent* event) override;

        Reader m_readInput;
        QPointer<Interface::FITKAbsGeoModelBox> m_beam;
        std::unique_ptr<BeamStressPlot> m_plot;
        QPushButton* m_stress;
        QPushButton* m_deflection;
        QLabel* m_stressInfo;
        Beam::Input m_input;
        QVector<BeamSolver::Result> m_pending;
        QVector<BeamSolver::Result> m_results;
        QPushButton* m_start;
        QComboBox* m_cases;
        QLineEdit *m_peak, *m_x, *m_limit, *m_check;
        QLabel* m_status;
    };
}
