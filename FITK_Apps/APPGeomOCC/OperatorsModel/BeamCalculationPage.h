#pragma once

#include <QWidget>

class QComboBox;
class QLabel;
class QTableWidget;

namespace GUI
{
    class BeamParameterPage;
    class BeamLoadDiagram;

    class BeamCalculationPage final : public QWidget
    {
    public:
        BeamCalculationPage(const BeamParameterPage& parameters, const QTableWidget& loads);
        void refresh();

    private:
        void showCase(int row);

        const BeamParameterPage& parameters;
        const QTableWidget& loads;
        QLabel* dimensions;
        QComboBox* cases;
        BeamLoadDiagram* diagram;
        QLabel* loadDescription;
    };
}
