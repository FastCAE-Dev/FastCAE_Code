/*****************************************************************//**
 *
 * @file    FITKAbaqusAdaptorPhysicalConstants.h
 * @brief   Abaqus物理常数适配器，用于读取INP过程中的 ** PHYSICAL CONSTANTS项 解析。
 * @author  lilongyuan (lilongyuan@diso.cn)
 * @date    2025-07-14
 *
 *********************************************************************/
#ifndef __FITK_ABAQUS_ADAPTOR_PHYSICAL_CONSTANTS_H__
#define __FITK_ABAQUS_ADAPTOR_PHYSICAL_CONSTANTS_H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

namespace AbaqusData
{
    class FITKDataCase;
}

namespace IO
{
    /**
     * @brief   Abaqus物理常数读写适配器
     * @author  lilongyuan (lilongyuan@diso.cn)
     * @date    2025-07-14
     */
    class FITKAbaqusAdaptorPhysicalConstants : public FITKAbaqusAbstractAdaptor
    {
    public:
        /**
         * @brief   构造函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-14
         */
        explicit FITKAbaqusAdaptorPhysicalConstants() = default;
        /**
         * @brief   析构函数
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-14
         */
        ~FITKAbaqusAdaptorPhysicalConstants() = default;
        /**
         * @brief   获取适配器数据类型名
         * @return  适配器数据类型名
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-14
         */
        QString getAdaptorClass() override;
        /**
         * @brief   适配器读取操作
         * @return  执行结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-14
         */
        bool adaptR() override;
        /**
         * @brief   适配器写出操作
         * @return  执行结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-14
         */
        bool adaptW() override;
    private:
        /**
         * @brief     读取物理常数项
         * @param[i]  line  INP文件中的一行数据
         * @param[i]  data  数据对象
         * @return    执行结果：true成功，false失败
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-14
         */
        bool readPhysicalConstants(QString line, AbaqusData::FITKDataCase* data);
        /**
         * @brief     读取声波公式化表述
         * @param[i]  line  INP文件中的一行数据
         * @param[i]  data  数据对象
         * @return    执行结果：true成功，false失败
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-14
         */
        bool readAcousticWaveFormulation(QString line, AbaqusData::FITKDataCase* data);
        /**
         * @brief     写出物理常数项
         * @param[i]  data  数据对象
         * @return    执行结果：true成功，false失败
         * @author    lilongyuan (lilongyuan@diso.cn)
         * @date      2025-07-14
         */
        bool writePhysicalConstants(AbaqusData::FITKDataCase* data);
    };
    Register2FITKIOAdaptorFactory(INP, PhysicalConstants, FITKAbaqusAdaptorPhysicalConstants)
}

#endif  // __FITK_ABAQUS_ADAPTOR_PHYSICAL_CONSTANTS_H__
