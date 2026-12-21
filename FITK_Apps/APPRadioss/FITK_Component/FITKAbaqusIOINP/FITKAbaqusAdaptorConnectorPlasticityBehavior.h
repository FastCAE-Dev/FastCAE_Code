/**
 * @file   FITKAbaqusAdaptorConnectorPlasticityBehavior.h
 * @brief 连接器塑性行为 适配器
 * @author liuzhonghua (liuzhonghuaszch@163.com)
 * @date 2024-06-26
 */
#ifndef __FITKABAQUSADAPTORCONNECTORPLASTICITYBEHAVIOR__H__
#define __FITKABAQUSADAPTORCONNECTORPLASTICITYBEHAVIOR__H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

ForwardDeclarNS(Interface, FITKAbaConnectorSection)
ForwardDeclarNS(Interface, FITKAbaConnectorBehaviorPlasticity)

namespace IO
{
    /**
     * @brief 单元 读写适配器
     * @author liuzhonghua (liuzhonghuaszch@163.com)
     * @date 2024-06-20
     */
    class FITKAbaqusAdaptorConnectorPlasticityBehavior : public FITKAbaqusAbstractAdaptor
    {
    public:
        explicit FITKAbaqusAdaptorConnectorPlasticityBehavior() = default;
        ~FITKAbaqusAdaptorConnectorPlasticityBehavior() = default;

        /**
         * @brief 获取适配器数据类型名
         * @return 适配器数据类型名
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-20
         */
        QString getAdaptorClass() override;

        /**
         * @brief 适配器读取
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-20
         */
        bool adaptR() override;

        /**
         * @brief 适配器写出
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-20
         */
        bool adaptW() override;

        /**
         * @brief 设置写出的行为数据
         * @param[i] elasticityData Interface::FITKAbaConnectorBehaviorElasticity*
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-27
         */
        void setWriteBehaviorData(Interface::FITKAbaConnectorBehaviorPlasticity* plasticityData);

    private:
        /**
         * @brief 读取各向同性硬化
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-28
         */
        bool readIsotropicHardening();
        /**
         * @brief 写出各向同性硬化
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-07-01
         */
        bool writeIsotropicHardening();
        /**
         * @brief 读取各向同性硬化:定义表格类型
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-28
         */
        bool readIsotropicHardeningTabular();
        /**
         * @brief 写出各向同性硬化:定义表格类型
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-07-01
         */
        bool writeIsotropicHardeningTabular();
        /**
         * @brief 读取各向同性硬化:定义指数定律类型
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-28
         */
        bool readIsotropicHardeningExponentialLaw();
        /**
         * @brief 写出各向同性硬化:定义指数定律类型
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-07-01
         */
        bool writeIsotropicHardeningExponentialLaw();
        /**
         * @brief 读取运动性硬化
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-28
         */
        bool readKinematicHardening();
        /**
         * @brief 写出运动性硬化
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-07-01
         */
        bool writeKinematicHardening();
        /**
         * @brief 读取力
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-28
         */
        bool readForcePotential();
        /**
         * @brief 写出力
         * @return 状态 true成功， false失败
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-07-01
         */
        bool writeForcePotential();

    private:
        /**
         * @brief 连接器数据
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-24
         */
        Interface::FITKAbaConnectorSection* _sectionConnectorData{};
        /**
         * @brief 连接器塑性行为数据
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-26
         */
        Interface::FITKAbaConnectorBehaviorPlasticity* _plasticityBehaviorData{};
        /**
         * @brief 变量个数
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-25
         */
        int _dependencies{ 0 };
        /**
         * @brief 组件（力矩）的选项
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-27
         */
        int _component{ 0 };
    };
    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaConnectorBehaviorPlasticity, FITKAbaqusAdaptorConnectorPlasticityBehavior)
}

#endif