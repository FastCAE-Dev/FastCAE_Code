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
    class BeamProfile;

    // Input and calculation are deliberately independent of the source of the parameters.
    class BeamRecommendationDock final : public QDockWidget
    {
    public:
        explicit BeamRecommendationDock(QWidget* parent);
        void setInput(const Beam::Input& input);

    private:
        void invalidate();
        void calculate();
        void createGeometry();
        void showResults(bool changeSection);
        void addCase(const Beam::LoadCase& load);
        void addSection(Beam::Section section);

        QTabWidget* tabs;
        BeamParameterPage* paramPage{ nullptr };
        QLineEdit *span, *width, *height, *modulus, *limit;
        QTableWidget *loads, *sections, *ranking, *responses;
        QLabel *summary, *details, *message;
        QPushButton *create, *view, *startButton;
        QWidget* resultBody;
        QLabel *verdict, *originalComparison, *caseStats, *emptyState;
        QComboBox *sectionChoice, *caseChoice;
        BeamProfile* profile;
        Beam::Input input;
        Beam::Result result;
    };
}
