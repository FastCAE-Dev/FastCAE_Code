#include "BeamStressPlot.h"

#include "FITK_Kernel/FITKAppFramework/FITKAppFramework.h"
#include "FITK_Kernel/FITKAppFramework/FITKGlobalData.h"
#include "FITK_Interface/FITKInterfaceGeometry/FITKAbsGeoModelBox.h"
#include "FITK_Component/FITKRenderWindowOCC/FITKGraph3DWindowOCC.h"
#include "FITK_Component/FITKOCCGraphAdaptor/FITKOCCGraphObject3D.h"
#include "GraphDataProvider/GraphProviderManager.h"
#include "GraphDataProvider/GraphModelProvider.h"
#include "GUIFrame/MainWindow.h"
#include "GUIFrame/RenderWidget.h"

#include <AIS_InteractiveContext.hxx>
#include <Graphic3d_ArrayOfTriangles.hxx>
#include <Graphic3d_ArrayOfPolylines.hxx>
#include <Graphic3d_AspectLine3d.hxx>
#include <Graphic3d_AspectFillArea3d.hxx>
#include <Graphic3d_TransformPers.hxx>
#include <QAction>
#include <QFileInfo>
#include <cmath>

namespace
{
    // 采用与参考图一致的蓝、青、绿、黄、红色带。负值受压，正值受拉。
    Quantity_Color color(double value)
    {
        const double hue = 120. * (1. - qBound(-1., value, 1.));
        return Quantity_Color(hue, 1., 1., Quantity_TOC_HLS);
    }

    using Field = GUI::BeamStressPlot::Field;

    Handle(AIS_ColorScale) legend(double limit, int height, Field field)
    {
        Handle(AIS_ColorScale) scale = new AIS_ColorScale;
        const bool deflection = field == Field::Deflection;
        const double minimum = deflection ? 0. : -limit;
        const int intervals = deflection ? 8 : 65;
        scale->SetTitle(deflection ? "Down (mm)" : "Sxx (MPa)");
        scale->SetRange(minimum, limit);
        scale->SetNumberOfIntervals(intervals);
        scale->SetColorType(Aspect_TOCSD_USER);
        scale->SetLabelType(Aspect_TOCSD_USER);
        scale->SetLabelAtBorder(true);
        scale->SetSmoothTransition(true);
        for (int i = 0; i < intervals; ++i)
            scale->SetIntervalColor(color(2. * i / (intervals - 1) - 1.), i + 1);
        for (int i = 0; i <= 8; ++i)
        {
            const double value = minimum + (limit - minimum) * i / 8.;
            scale->SetLabel(QString::number(value, 'g', 4).toLatin1().constData(), i + 1);
        }
        scale->SetTextHeight(16);
        scale->SetSize(128, height);
        scale->SetColor(Quantity_NOC_WHITE);
        scale->SetTransformPersistence(new Graphic3d_TransformPers(
            Graphic3d_TMF_2d, Aspect_TOTP_LEFT_UPPER, Graphic3d_Vec2i(22, height + 24)));
        scale->SetZLayer(Graphic3d_ZLayerId_TopOSD);
        return scale;
    }

    Handle(Graphic3d_ArrayOfTriangles) surface(const double base[3], const double size[3],
                                               const BeamSolver::Result& result, Field field)
    {
        // 沿每个单元线性插值弯矩，沿高度按 σx = -M(x)·z/I 分布。细分仅用于显示。
        constexpr int subdivisions = 4;
        const bool deflection = field == Field::Deflection;
        const int levels = deflection ? 1 : 16;
        const int steps = (result.nodeXMm.size() - 1) * subdivisions;
        const int ring = 2 * (levels + 1);
        Handle(Graphic3d_ArrayOfTriangles) mesh = new Graphic3d_ArrayOfTriangles(
            (steps + 1) * ring, (steps * ring + 2 * levels) * 6, false, true);
        auto quad = [&](int a, int b, int c, int d) {
            mesh->AddEdges(a, b, c);
            mesh->AddEdges(a, c, d);
        };
        // 每个截面从 y 最小的底边起，沿两侧面、顶面和底面围成一圈。
        for (int i = 0; i <= steps; ++i)
        {
            const int j = qMin(i / subdivisions, result.nodeXMm.size() - 2);
            const double t = double(i - j * subdivisions) / subdivisions;
            auto sample = [&](const QVector<double>& v) { return (1. - t) * v[j] + t * v[j + 1]; };
            const double x = base[0] + sample(result.nodeXMm);
            const double normalized = deflection ? 2. * (sample(result.nodeDownMm) / result.peakMm) - 1.
                                                 : sample(result.bottomStressMPa) / result.maxAbsStressMPa;
            for (int k = 0; k < ring; ++k)
            {
                const bool back = k > levels;
                const double z = double(back ? ring - 1 - k : k) / levels;
                mesh->AddVertex(gp_Pnt(x, base[1] + (back ? size[1] : 0.), base[2] + z * size[2]),
                                color(deflection ? normalized : (1. - 2. * z) * normalized));
            }
            const int first = 1 + i * ring; // OCC 顶点从 1 开始
            if (i > 0)
                for (int k = 0; k < ring; ++k)
                {
                    const int a = first + k, b = first + (k + 1) % ring;
                    quad(a - ring, a, b, b - ring);
                }
            if (i == 0 || i == steps)
                for (int k = 0; k < levels; ++k)
                {
                    const int a = first + k, b = first + ring - 1 - k;
                    if (i == 0) quad(a, a + 1, b - 1, b);
                    else quad(a, b, b - 1, a + 1);
                }
        }
        return mesh;
    }
}

namespace GUI
{
    void BeamStressPlot::show(Interface::FITKAbsGeoModelBox& box, const Beam::Input& in,
                              const BeamSolver::Result& result, Field field)
    {
        double base[3], size[3];
        box.getPoint1(base);
        box.getLength(size);
        if (!qFuzzyCompare(size[0], in.L_mm) || !qFuzzyCompare(size[1], in.original.b_mm)
            || !qFuzzyCompare(size[2], in.original.h_mm))
            throw QString("原梁尺寸已改变，请更新模型并重新求解。");
        const bool deflection = field == Field::Deflection;
        const auto& values = deflection ? result.nodeDownMm : result.bottomStressMPa;
        const double limit = deflection ? result.peakMm : result.maxAbsStressMPa;
        if (result.nodeXMm.size() < 2 || result.nodeXMm.size() != values.size()
            || !std::isfinite(limit) || limit <= 0.)
            throw QString("没有可用的云图数据，请重新求解。");
        for (int index = 0; index < values.size(); ++index)
            if (!std::isfinite(values[index]) || !std::isfinite(result.nodeXMm[index]))
                throw QString("云图数据包含无效数值，请重新求解。");

        auto* main = FITKGLODATA->getMainWindowT<GUI::MainWindow>();
        if (main && main->getSketchAction() && main->getSketchAction()->isChecked())
            throw QString("请先退出草图模式。");
        auto* render = main ? main->getRenderWidget() : nullptr;
        m_window = render ? dynamic_cast<Render::FITKGraph3DWindowOCC*>(render->getGraph3DWidget()) : nullptr;
        if (!m_window || !m_window->getContext()) throw QString("三维窗口尚未就绪。");

        try
        {
            // 找到原梁自己的 OCC 显示对象，附加临时绘制组，保持拾取、相机和模型 ID。
            auto* provider = GRAPH_PROVIDER_MGR->getModelProvider(m_window);
            auto* obj = provider ? provider->getModelGraphObject(box.getDataObjectID()) : nullptr;
            if (!obj || !obj->getVisibility() || !obj->getNumberOfInteractiveObjs())
                throw QString("请先在几何树中显示原梁模型。");
            auto shape = obj->getInteractiveObjAt(0);
            if (shape.IsNull() || !shape->HasPresentation())
                throw QString("无法获取原梁的三维显示对象。");
            m_presentation = shape->Presentation();
            if (m_presentation.IsNull() || m_presentation->IsDeleted())
                throw QString("原梁显示已更新，请重新选择云图。");
            Handle(Graphic3d_AspectFillArea3d) style = new Graphic3d_AspectFillArea3d;
            style->SetInteriorStyle(Aspect_IS_SOLID);
            style->SetInteriorColor(Quantity_NOC_WHITE);
            style->SetShadingModel(Graphic3d_TOSM_UNLIT);
            style->SetPolygonOffsets(Aspect_POM_Fill, 0.35f, -2.f);
            m_surface = m_presentation->NewGroup();
            m_surface->SetGroupPrimitivesAspect(style);
            m_surface->AddPrimitiveArray(surface(base, size, result, field));
            if (deflection)
            {
                const double peakX = base[0] + result.peakXMm;
                Handle(Graphic3d_ArrayOfPolylines) marker = new Graphic3d_ArrayOfPolylines(5);
                marker->AddVertex(gp_Pnt(peakX, base[1], base[2]));
                marker->AddVertex(gp_Pnt(peakX, base[1] + size[1], base[2]));
                marker->AddVertex(gp_Pnt(peakX, base[1] + size[1], base[2] + size[2]));
                marker->AddVertex(gp_Pnt(peakX, base[1], base[2] + size[2]));
                marker->AddVertex(gp_Pnt(peakX, base[1], base[2]));
                m_surface->SetPrimitivesAspect(new Graphic3d_AspectLine3d(Quantity_NOC_BLACK, Aspect_TOL_SOLID, 3.));
                m_surface->AddPrimitiveArray(marker);
            }
            m_legend = legend(limit, qBound(180, m_window->height() - 85, 320), field);
            m_window->getContext()->Display(m_legend, 0, -1, false);
            m_window->reRender();
        }
        catch (const Standard_Failure&)
        {
            throw QString("三维云图显示失败，请检查原梁及三维窗口。");
        }
    }

    bool BeamStressPlot::hasSurface() const
    {
        if (m_presentation.IsNull() || m_presentation->IsDeleted() || m_surface.IsNull())
            return false;
        // OCC 重算显示时可以保留同一个 presentation，但替换其中所有绘制组。
        for (const auto& group : m_presentation->Groups())
            if (group == m_surface) return !group->IsDeleted();
        return false;
    }

    bool BeamStressPlot::isDisplayed() const
    {
        return m_window && hasSurface() && m_presentation->IsDisplayed() && m_presentation->IsVisible();
    }

    bool BeamStressPlot::saveImage(const QString& path, int width, int height)
    {
        if (!m_window || path.isEmpty()) return false;
        m_window->saveImage(path, width, height);
        return QFileInfo::exists(path);
    }

    BeamStressPlot::~BeamStressPlot()
    {
        if (!m_window || !m_window->getContext()) return;
        try
        {
            if (!m_legend.IsNull()) m_window->getContext()->Remove(m_legend, false);
            if (hasSurface()) m_surface->Remove();
            m_window->reRender();
        }
        catch (const Standard_Failure&) {} // 退出程序时 OCC 视图可能已释放。
    }
}
