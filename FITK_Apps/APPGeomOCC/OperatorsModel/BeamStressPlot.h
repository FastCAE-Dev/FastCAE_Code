#pragma once

#include "BeamSolver.h"
#include <QPointer>
#include <AIS_ColorScale.hxx>
#include <Graphic3d_Group.hxx>
#include <Prs3d_Presentation.hxx>

namespace Interface { class FITKAbsGeoModelBox; }
namespace Render { class FITKGraph3DWindowOCC; }

namespace GUI
{
    // 仅持有原梁上的临时显示组和色标，不修改几何、材料或模型树。
    class BeamStressPlot final
    {
    public:
        enum class Field { Stress, Deflection };
        ~BeamStressPlot();
        void show(Interface::FITKAbsGeoModelBox& box, const Beam::Input& input,
                  const BeamSolver::Result& result, Field field = Field::Stress);
        bool isDisplayed() const;

    private:
        bool hasSurface() const;
        QPointer<Render::FITKGraph3DWindowOCC> m_window;
        Handle(Prs3d_Presentation) m_presentation;
        Handle(Graphic3d_Group) m_surface;
        Handle(AIS_ColorScale) m_legend;
    };
}
