/*****************************************************************//**
 *
 * @file   FITKAbaqusAdaptorStep.h
 * @brief  Abaqus Step 适配器 用于读取INP过程中的Step解析。
 * @author fulipeng (flipengqd@yeah.net)
 * @date   2024-03-29
 *
 *********************************************************************/
#ifndef __FITKABAQUSADAPTORSTEPSTATIC__H__
#define __FITKABAQUSADAPTORSTEPSTATIC__H__

#include "FITKAbaqusAbstractAdaptor.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

 //前置声明
ForwardDeclarNS(AbaqusData, FITKDataCase)
ForwardDeclarNS(Interface, FITKAbaStepManager)
ForwardDeclarNS(Interface, FITKAbaStepGeneralStatic)

namespace IO
{
    /**
     * @brief Abaqus Step 读写适配器
     * @author fulipeng (fulipengqd@yeah.net)
     * @date 2024-03-29
     */
    class FITKAbaqusAdaptorStepStatic : public FITKAbaqusAbstractAdaptor
    {
    public:
        explicit FITKAbaqusAdaptorStepStatic() = default;
        ~FITKAbaqusAdaptorStepStatic() = default;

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
         * @brief       暂存最大增量。
         * @author      ChengHaotian (yeguangbaozi@foxmail.com)
         * @date        2026-03-23
         */
        void setMaxInc(int val);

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
         * @brief 读取初始分析类型
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool readInit();

        /**
         * @brief 读取静态分析类型
         * @param[i]  name step的名字
         * @param[i]  nlgeom 几何非线性状态
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool readStatic(QString name, bool nlgeom);

        /**
         * @brief 读取动态分析类型
         * @param[i]  name step的名字
         * @param[i]  nlgeom 几何非线性状态
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool readDynamic(QString name, bool nlgeom);

        /**
         * @brief 读取频率分析类型
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool readFrequency();

        /**
         * @brief 读取重开始结构
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool readRestart();

        /**
         * @brief 读取输出结构
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        bool readOutput();

    private:

        /**
         * @brief 分析步（Step）数据
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-15
         */
        Interface::FITKAbaStepGeneralStatic* _stepData{};

        /**
         * @brief 分析步（Step）管理器
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        Interface::FITKAbaStepManager* _stepDataManager{};

        /**
         * @brief 算例数据
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-29
         */
        AbaqusData::FITKDataCase* _caseData{};

        /**
         * @brief       最大增量。
         * @author      ChengHaotian (yeguangbaozi@foxmail.com)
         * @date        2026-03-23
         */
        int _maxInc = 100;

    };

    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaStepGeneralStatic, FITKAbaqusAdaptorStepStatic)
}

#endif