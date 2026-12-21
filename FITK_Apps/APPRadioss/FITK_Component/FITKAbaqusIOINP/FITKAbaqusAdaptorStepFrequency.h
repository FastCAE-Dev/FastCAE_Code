/*****************************************************************//**
 *
 * @file   FITKAbaqusAdaptorStep.h
 * @brief  Abaqus Step 适配器 用于读取INP过程中的Step解析。
 * @author fulipeng (flipengqd@yeah.net)
 * @date   2024-03-26
 *
 *********************************************************************/
#ifndef __FITKABAQUSADAPTORSTEPFREQUENCY__H__
#define __FITKABAQUSADAPTORSTEPFREQUENCY__H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

 //前置声明
ForwardDeclarNS(AbaqusData, FITKDataCase)
ForwardDeclarNS(Interface, FITKAbaStepManager)
ForwardDeclarNS(Interface, FITKAbaStepFrequency)

namespace IO
{
    /**
     * @brief Abaqus Step 读写适配器
     * @author fulipeng (fulipengqd@yeah.net)
     * @date 2024-03-29
     */
    class FITKAbaqusAdaptorStepFrequency : public FITKAbaqusAbstractAdaptor
    {
    public:
        explicit FITKAbaqusAdaptorStepFrequency() = default;
        ~FITKAbaqusAdaptorStepFrequency() = default;

        /**
         * @brief 获取适配器数据类型名
         * @return 适配器数据类型名
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        QString getAdaptorClass() override;

        /**
         * @brief 设置算例数据对象
         * @param caseData 算例数据对象
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        void setCaseData(AbaqusData::FITKDataCase* caseData);

        /**
         * @brief 适配器读取
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool adaptR() override;

        /**
         * @brief 适配器写出
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool adaptW() override;


    private:

        /**
         * @brief 读取 Lanczos
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool readLanczos();
        /**
         * @brief 读取 AMS
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool readAMS();

        /**
         * @brief 读取 Subspace
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool readSubspace();

        /**
         * @brief 读取固定质量缩放
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool readFixedMassScaling();

        /**
         * @brief 写出 Lanczos
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool writeLanczos();
        /**
         * @brief 写出 AMS
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool writeAMS();

        /**
         * @brief 写出 Subspace
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool writeSubspace();

        /**
         * @brief 写出固定质量缩放
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool writeFixedMassScaling();

        /**
         * @brief 判断长度与是否为空 都符合则返回true 否则 false
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool processingLengthAndIsNull(QStringList strList, int index);


    private:

        /**
         * @brief 分析步（Step）数据
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        Interface::FITKAbaStepFrequency* _stepData{};

        /**
         * @brief 算例数据
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        AbaqusData::FITKDataCase* _caseData{};

        /**
         * @brief 写出标题行
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        QString titleLine;

        /**
         * @brief 写出值行
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        QString valueLine;
    };

    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaStepFrequency, FITKAbaqusAdaptorStepFrequency)
}

#endif