/*****************************************************************//**
 *
 * @file   FITKAbaqusAdaptorMaterialDamping.h
 * @brief  Abaqus Material Damping 适配器：读/写 INP 中的材料阻尼项。
 * @author
 * @date   2025-08-08
 *
 *********************************************************************/
#ifndef __FITKABAQUSADAPTORMATERIALDAMPING__H__
#define __FITKABAQUSADAPTORMATERIALDAMPING__H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

// 前置声明
ForwardDeclarNS(Interface, FITKAbaMaterial)
ForwardDeclarNS(Interface, FITKAbaMaterialDamping)

namespace IO
{
    /**
     * @brief Abaqus Material Damping 读写适配器
     */
    class FITKAbaqusAdaptorMaterialDamping : public FITKAbaqusAbstractAdaptor
    {
    public:
        explicit FITKAbaqusAdaptorMaterialDamping() = default;
        ~FITKAbaqusAdaptorMaterialDamping() = default;

        // 获取适配器数据类型名
        QString getAdaptorClass() override;

        // 适配器读取
        bool adaptR() override;

        // 适配器写出
        bool adaptW() override;

    private:
        // 材料数据
        Interface::FITKAbaMaterial* _materialData{};
    };

    // 注册到IO适配器工厂（INP，材料阻尼行为）
    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaMaterialDamping, FITKAbaqusAdaptorMaterialDamping)

}

#endif // __FITKABAQUSADAPTORMATERIALDAMPING__H__
