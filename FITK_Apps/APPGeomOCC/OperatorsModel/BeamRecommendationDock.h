#pragma once

#include "BeamRecommendation.h"
#include "BeamSolver.h"
#include "GUIFrame/BeamAnalysisData.h"
#include <QDockWidget>
#include <QHash>
#include <QVector>
#include <atomic>
#include <memory>

class QTemporaryDir;

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QTabWidget;

namespace GUI
{
    class BeamParameterPage;
    class BeamSolverPage;
    class BeamProfile;

    // Input and calculation are deliberately independent of the source of the parameters.
    class BeamRecommendationDock final : public QDockWidget
    {
    public:
        explicit BeamRecommendationDock(QWidget* parent);
        void setInput(const Beam::Input& input);

    private:
        void invalidate();
        Beam::Input readBeamInput();
        void calculate();
        void openReportDialog(bool useSolverResults);
        void startBatchSolve();
        void solveNextTask();
        void finishBatchSolve();
        void resetSolveTasks();
        // 为报告截取各工况的三维应力、挠度云图。
        void attachReportImages(GUI::BeamAnalysisData& data,
                                const QHash<QString, BeamSolver::Result>& solved);
        void showRecommendation();
        void refreshReportPage();
        void createGeometry();
        void showResults(bool changeSection);
        void addSection(Beam::Section section);

        // 报告导出前的批量求解：候选截面 × 工况逐组调用求解器。
        struct SolveTask
        {
            double bMm = 0.0;
            double hMm = 0.0;
            int caseIndex = 0;
        };

        QVector<SolveTask> solveTasks;
        QVector<BeamSolver::Result> solveResults;
        QVector<bool> solveOk;
        int solveIndex{ 0 };
        bool solving{ false };
        bool cancelSolve{ false };
        bool openAfterSolve{ false };
        QString solveError;
        std::unique_ptr<QTemporaryDir> imageDir;

        BeamSolverPage* solverPage{ nullptr };
        QTabWidget* tabs;
        BeamParameterPage* paramPage{ nullptr };
        QLineEdit *span, *width, *height, *modulus, *limit;
        class BeamLoadWidget* loads;
        QTableWidget *sections, *ranking, *responses;
        QLabel *summary, *details, *message;
        QPushButton *go, *create, *view, *startButton;
        std::shared_ptr<std::atomic_bool> recommendationCancelled;
        QLabel* reportHint{ nullptr };
        QPushButton* exportReport{ nullptr };
        QPushButton* analyticReport{ nullptr };
        QPushButton* cancelReport{ nullptr };
        QWidget* resultBody;
        QLabel *verdict, *originalComparison, *caseStats, *emptyState;
        QComboBox *sectionChoice, *caseChoice;
        BeamProfile* profile;
        Beam::Input input;
        Beam::Result recommendation; // 尺寸推荐、结果展示和推荐梁建模
        Beam::Result result;         // 供原报告流程使用的解析结果
    };
}
