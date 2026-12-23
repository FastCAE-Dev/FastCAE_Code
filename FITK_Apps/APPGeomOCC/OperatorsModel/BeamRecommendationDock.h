#pragma once

#include "BeamRecommendation.h"
#include <QDockWidget>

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
        void openReportDialog();
        void refreshReportPage();
        void createGeometry();
        void showResults(bool changeSection);
        void addSection(Beam::Section section);

        BeamSolverPage* solverPage{ nullptr };
        QTabWidget* tabs;
        BeamParameterPage* paramPage{ nullptr };
        QLineEdit *span, *width, *height, *modulus, *limit;
        class BeamLoadWidget* loads;
        QTableWidget *sections, *ranking, *responses;
        QLabel *summary, *details, *message;
        QPushButton *create, *view, *startButton;
        QLabel* reportHint{ nullptr };
        QPushButton* exportReport{ nullptr };
        QWidget* resultBody;
        QLabel *verdict, *originalComparison, *caseStats, *emptyState;
        QComboBox *sectionChoice, *caseChoice;
        BeamProfile* profile;
        Beam::Input input;
        Beam::Result result;
    };
}
