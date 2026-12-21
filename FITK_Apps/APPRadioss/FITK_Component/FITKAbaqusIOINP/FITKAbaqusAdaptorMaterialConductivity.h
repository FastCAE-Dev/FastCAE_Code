/*****************************************************************//**
 *
 * @file    FITKAbaqusAdaptorMaterialConductivity.h
 * @brief   Abaqus Material Conductivity适配器，用于读取INP过程中的Material 导热系数项 解析。
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2025-07-08
 *
 *********************************************************************/
#ifndef __FITK_ABAQUS_ADAPTOR_MATERIAL_CONDUCTIVITY__H__
#define __FITK_ABAQUS_ADAPTOR_MATERIAL_CONDUCTIVITY__H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"
#include "FITK_Interface/FITKInterfaceStructural/FITKAbaMaterialBehavior.h"

 //前置声明
ForwardDeclarNS(AbaqusData, FITKDataCase)
ForwardDeclarNS(Interface, FITKAbaMaterial)
ForwardDeclarNS(Interface, FITKAbaMaterialConductivity)

namespace IO
{
    /**
     * @brief   Abaqus Material Conductivity 读写适配器
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2025-07-08
     */
    class FITKAbaqusAdaptorMaterialConductivity : public FITKAbaqusAbstractAdaptor
    {
    public:
        /**
         * @brief   构造函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-08
         */
        explicit FITKAbaqusAdaptorMaterialConductivity() = default;
        /**
         * @brief   析构函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-08
         */
        ~FITKAbaqusAdaptorMaterialConductivity() = default;
        /**
         * @brief   获取适配器数据类型名
         * @return  适配器数据类型名
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-08
         */
        QString getAdaptorClass() override;
        /**
         * @brief   适配器读取
         * @return  状态 true成功， false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-08
         */
        bool adaptR() override;
        /**
         * @brief   适配器写出
         * @return  状态 true成功， false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-08
         */
        bool adaptW() override;
    private:
        /**
         * @brief     检查关键字
         * @param[i]  word 关键字
         * @return    检查结果：true存在，false不存在
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-08
         */
        bool checkKeyWords(FITKAbaqusINPReader* reader, QString word);
        /**
         * @brief     获取材料属性行为
         * @param[i]  data 材料数据
         * @param[i]  type 材料属性行为类型
         * @param[i]  model 模式，0为读取，1为写出
         * @return    材料属性行为
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-08
         */
        Interface::FITKAbaMaterialBehavior* getMaterialBehavior(Interface::FITKAbaMaterial* data, Interface::FITKAbaMaterialBehaviorEnum::FITKAbaMaterialBehaviorType type, int model);
    private:
        /**
         * @brief   材料数据
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-08
         */
        Interface::FITKAbaMaterial* _materialData{};
    };
    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaMaterialConductivity, FITKAbaqusAdaptorMaterialConductivity)
}

#endif  // __FITK_ABAQUS_ADAPTOR_MATERIAL_CONDUCTIVITY__H__
