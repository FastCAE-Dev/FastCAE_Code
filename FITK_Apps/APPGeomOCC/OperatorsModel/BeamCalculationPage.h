#pragma once

#include <QWidget>
#include <QJsonArray>
#include <QJsonObject>
#include <QVector>

class QComboBox;
class QLabel;
class QPushButton;
class QProcess;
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
        QJsonObject readInputs(QString& error) const;
        void calculate();

        const BeamParameterPage& parameters;
        const QTableWidget& loads;
        QLabel* dimensions;
        QComboBox* cases;
        BeamLoadDiagram* diagram;
        QLabel* loadDescription;
        QPushButton* start;
        QLabel* status;
        QVector<QLabel*> values;
        QJsonObject inputs;
        QJsonArray results;
        QProcess* worker = nullptr;
    };
}
