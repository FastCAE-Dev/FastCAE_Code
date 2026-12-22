#pragma once
#include "BeamRecommendation.h"
#include <QWidget>
#include <QVector>
#include <functional>

class QComboBox;
class QLineEdit;
class QLabel;
class QPushButton;
namespace GUI
{
    class BeamLoadWidget final : public QWidget
    {
    public:
        BeamLoadWidget(QLineEdit* span, std::function<void()> changed);
        void setCases(const std::vector<Beam::LoadCase>& cases);
        std::vector<Beam::LoadCase> readCases();
        QString caseName(int index) const;

    private:
        // Keep incomplete edits when switching cases. Only validated values enter the solver.
        struct Draft { QString name, value, position; int unit, kind; };
        void select(int index);
        void updateCase();
        QString validate(int index, Beam::LoadCase& result) const;
        void refresh();

        QVector<Draft> rows;
        QLineEdit *span, *name, *force, *position;
        QComboBox *selector, *unit, *kind;
        QWidget *fields;
        QPushButton *copyButton, *removeButton;
        QLabel *status;
        std::function<void()> changed;
        bool loading = false;
    };
}
