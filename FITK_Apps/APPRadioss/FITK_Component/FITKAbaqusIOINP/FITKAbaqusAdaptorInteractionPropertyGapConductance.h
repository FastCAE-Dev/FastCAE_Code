/*****************************************************************//**
 *
 * @file    FITKAbaqusAdaptorInteractionPropertyGapConductance.h
 * @brief   Abaqus接触热导属性行为步适配器，用于读取INP过程中的 *Gap Conductance项 解析。
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2025-07-11
 *
 *********************************************************************/
#ifndef __FITK_ABAQUS_ADAPTOR_INTERACTION_PROPERTY_GAP_CONDUCTANCE_H__
#define __FITK_ABAQUS_ADAPTOR_INTERACTION_PROPERTY_GAP_CONDUCTANCE_H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

namespace Interface
{
    class FITKAbaInteractionContactThermalConductanceBehavior;
}

namespace IO
{
    /**
     * @brief   Abaqus接触热导属性行为读写适配器
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2025-07-11
     */
    class FITKAbaqusAdaptorInteractionPropertyGapConductance : public FITKAbaqusAbstractAdaptor
    {
    public:
        /**
         * @brief   构造函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-11
         */
        explicit FITKAbaqusAdaptorInteractionPropertyGapConductance() = default;
        /**
         * @brief   析构函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-11
         */
        ~FITKAbaqusAdaptorInteractionPropertyGapConductance() = default;
        /**
         * @brief   获取适配器数据类型名
         * @return  适配器数据类型名
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-11
         */
        QString getAdaptorClass() override;
        /**
         * @brief   适配器读取操作
         * @return  执行结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-11
         */
        bool adaptR() override;
        /**
         * @brief   适配器写出操作
         * @return  执行结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-11
         */
        bool adaptW() override;
    private:
        /**
         * @brief     读取Gap Conductance项
         * @param[i]  line 输入行
         * @return    执行结果：true成功，false失败
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-11
         */
        bool readGapConductance(QString line);
        /**
         * @brief     读取间隙导热数据
         * @param[i]  line 输入行
         * @return    执行结果：true成功，false失败
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-11
         */
        bool readClaranceDependency(QString line);
        /**
         * @brief     读取压力导热数据
         * @param[i]  line 输入行
         * @return    执行结果：true成功，false失败
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-11
         */
        bool readPressureDependency(QString line);
        /**
         * @brief   写出Gap Conductance项
         * @return  执行结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-11
         */
        bool writeGapConductance();
        /**
         * @brief   写出间隙导热数据
         * @return  执行结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-11
         */
        bool writeClaranceDependency();
        /**
         * @brief   写出压力导热数据
         * @return  执行结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-11
         */
        bool writePressureDependency();
    private:
        /**
         * @brief   接触热传导数据对象
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-11
         */
        Interface::FITKAbaInteractionContactThermalConductanceBehavior* _data{};
        /**
         * @brief   标记位，用于判断导热依赖类型
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-11
         */
        int _sign = 0;
    };
    Register2FITKIOAdaptorFactory(INP, InteractionPropertyGapConductance, FITKAbaqusAdaptorInteractionPropertyGapConductance)
}

#endif  // __FITK_ABAQUS_ADAPTOR_INTERACTION_PROPERTY_GAP_CONDUCTANCE_H__
