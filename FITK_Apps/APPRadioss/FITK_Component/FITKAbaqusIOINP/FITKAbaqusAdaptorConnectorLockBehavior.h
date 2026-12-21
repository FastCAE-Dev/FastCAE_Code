/**
 * @file   FITKAbaqusAdaptorConnectorLockBehavior.h
 * @brief 连接器锁定行为 适配器
 * @author liuzhonghua (liuzhonghuaszch@163.com)
 * @date 2024-06-26
 */
#ifndef __FITKABAQUSADAPTORCONNECTORLOCKBEHAVIOR__H__
#define __FITKABAQUSADAPTORCONNECTORLOCKBEHAVIOR__H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

ForwardDeclarNS(Interface, FITKAbaConnectorSection)
ForwardDeclarNS(Interface, FITKAbaConnectorBehaviorLock)

namespace IO
{
    /**
     * @brief 连接器锁定行为 读写适配器
     * @author liuzhonghua (liuzhonghuaszch@163.com)
     * @date 2024-06-20
     */
    class FITKAbaqusAdaptorConnectorLockBehavior : public FITKAbaqusAbstractAdaptor
    {
    public:
        explicit FITKAbaqusAdaptorConnectorLockBehavior() = default;
        ~FITKAbaqusAdaptorConnectorLockBehavior() = default;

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
         * @param[i] lockData Interface::FITKAbaConnectorBehaviorLock*
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-27
         */
        void setWriteBehaviorData(Interface::FITKAbaConnectorBehaviorLock* lockData);

    private:
       /**
        * @brief 读取锁定数据
        * @return 状态 true成功， false失败
        * @author liuzhonghua (liuzhonghuaszch@163.com)
        * @date 2024-07-01
        */
        bool readLockData();

        /**
        * @brief 写出锁定行为
        * @return 状态 true成功， false失败
        * @author liuzhonghua (liuzhonghuaszch@163.com)
        * @date 2024-07-01
        */
        bool writeLockBehavior();

    private:
        /**
          * @brief 连接器数据
          * @author liuzhonghua (liuzhonghuaszch@163.com)
          * @date 2024-06-24
          */
        Interface::FITKAbaConnectorSection* _sectionConnectorData{};
        /**
         * @brief 连接器锁定行为数据
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-26
         */
        Interface::FITKAbaConnectorBehaviorLock* _lockBehaviorData{};
        /**
         * @brief 组件（力矩）的选项
         * @author liuzhonghua (liuzhonghuaszch@163.com)
         * @date 2024-06-27
         */
        int _component{ 0 };
    };
    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaConnectorBehaviorLock, FITKAbaqusAdaptorConnectorLockBehavior)
}

#endif