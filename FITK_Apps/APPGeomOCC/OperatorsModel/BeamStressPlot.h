#pragma once

#include "BeamSolver.h"
#include <QPointer>
#include <QString>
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

        // 把当前三维视图导出为图片，供报告使用。返回是否成功。
        bool saveImage(const QString& path, int width = 1600, int height = 1000);

    private:
        bool hasSurface() const;
        QPointer<Render::FITKGraph3DWindowOCC> m_window;
        Handle(Prs3d_Presentation) m_presentation;
        Handle(Graphic3d_Group) m_surface;
        Handle(AIS_ColorScale) m_legend;
    };
}
