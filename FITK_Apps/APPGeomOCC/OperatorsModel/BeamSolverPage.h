#pragma once

#include "BeamSolver.h"
#include <QWidget>
#include <functional>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;

namespace GUI
{
    class BeamSolverPage final : public QWidget
    {
        Q_OBJECT
    public:
        using Reader = std::function<Beam::Input()>;
        explicit BeamSolverPage(Reader readInput, QWidget* parent = nullptr);
        void invalidate();

        // 供其他页面在界面线程读取。只提供全部成功且输入未变的结果。
        QVector<BeamSolver::Result> results() const { return m_results; }

    private:
        void start();
        void solveNext();
        void showResults();
        void showCase(int index);

        Reader m_readInput;
        Beam::Input m_input;
        QVector<BeamSolver::Result> m_pending;
        QVector<BeamSolver::Result> m_results;
        QPushButton* m_start;
        QComboBox* m_cases;
        QLineEdit *m_peak, *m_x, *m_limit, *m_check;
        QLabel* m_status;
    };
}
