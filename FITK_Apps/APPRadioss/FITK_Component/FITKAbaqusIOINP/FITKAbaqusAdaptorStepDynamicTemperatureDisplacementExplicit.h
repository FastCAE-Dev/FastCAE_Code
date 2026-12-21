/*****************************************************************//**
 *
 * @file    FITKAbaqusAdaptorStepDynamicTemperatureDisplacementExplicit.h
 * @brief   Abaqus显式动态温度-位移分析步适配器，用于读取INP过程中的 *Dynamic Temperature-displacement, Explicit项 解析。
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2025-07-09
 *
 *********************************************************************/
#ifndef __FITK_ABAQUS_ADAPTOR_STEP_DYNAMIC_TEMPERATURE_DISPLACEMENT_EXPLICIT_H__
#define __FITK_ABAQUS_ADAPTOR_STEP_DYNAMIC_TEMPERATURE_DISPLACEMENT_EXPLICIT_H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

namespace Interface
{
    class FITKAbaStepDynamicTempDispExplicit;
}

namespace IO
{
    /**
     * @brief   Abaqus显式动态温度-位移分析步读写适配器
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2025-07-09
     */
    class FITKAbaqusAdaptorStepDynamicTemperatureDisplacementExplicit : public FITKAbaqusAbstractAdaptor
    {
    public:
        /**
         * @brief   构造函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-09
         */
        explicit FITKAbaqusAdaptorStepDynamicTemperatureDisplacementExplicit() = default;
        /**
         * @brief   析构函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-09
         */
        ~FITKAbaqusAdaptorStepDynamicTemperatureDisplacementExplicit() = default;
        /**
         * @brief   获取适配器数据类型名
         * @return  适配器数据类型名
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-09
         */
        QString getAdaptorClass() override;
        /**
         * @brief   适配器读取操作
         * @return  执行结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-09
         */
        bool adaptR() override;
        /**
         * @brief   适配器写出操作
         * @return  执行结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-09
         */
        bool adaptW() override;
    private:
        /**
         * @brief     读取显式动态温度-位移基础信息
         * @param     line 输入行
         * @return    读取结果：true成功，false失败
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-09
         */
        bool readBase(QString line);
        /**
         * @brief     读取显式动态温度-位移时间增量参数
         * @param[i]  line 行数据
         * @return    读取结果：true成功，false失败
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-09
         */
        bool readDynamicTemperatureDisplamentExplicit(QString line);
        /**
         * @brief     读取显式动态温度-位移体积粘度
         * @param[i]  line 行数据
         * @return    读取结果：true成功，false失败
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-09
         */
        bool readBulkViscosity(QString line);
        /**
         * @brief   写出显式动态温度-位移基础信息
         * @return  写出结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-10
         */
        //bool writeBase();
        /**
         * @brief   写出显式动态温度-位移时间增量参数
         * @return  写出结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-10
         */
        bool writeDynamicTemperatureDisplamentExplicit();
        /**
         * @brief   写出显式动态温度-位移体积粘度
         * @return  写出结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-10
         */
        bool writeBulkViscosity();
    private:
        /**
         * @brief   显式动态温度-位移数据指针
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-09
         */
        Interface::FITKAbaStepDynamicTempDispExplicit* _data{};
    };
    Register2FITKIOAdaptorFactory(INP, StepDynamicTemperatureDisplamentExplicit, FITKAbaqusAdaptorStepDynamicTemperatureDisplacementExplicit)
}

#endif  // __FITK_ABAQUS_ADAPTOR_STEP_DYNAMIC_TEMPERATURE_DISPLACEMENT_EXPLICIT_H__
