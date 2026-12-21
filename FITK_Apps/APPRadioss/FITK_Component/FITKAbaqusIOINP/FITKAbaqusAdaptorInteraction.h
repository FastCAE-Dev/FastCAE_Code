/*****************************************************************//**
 *
 * @file   FITKAbaqusAdaptorInteraction.h
 * @brief  Abaqus Interaction 适配器 用于读取INP过程中的Interaction解析。
 * @author fulipeng (flipengqd@yeah.net)
 * @date   2024-04-18
 *
 *********************************************************************/
#ifndef __FITKABAQUSADAPTORINTERACTION__H__
#define __FITKABAQUSADAPTORINTERACTION__H__
#include "FITKAbaqusIOINPAPI.h"
#include "FITKAbaqusAbstractAdaptor.h"
#include "FITKAbaqusGetInterfaceTool.h"
#include "FITK_Kernel/FITKAdaptor/FITKIOAdaptorFactory.h"

 //前置声明
ForwardDeclarNS(AbaqusData, FITKDataCase);
ForwardDeclarNS(Interface, FITKAbaAbstractStep);
ForwardDeclarNS(Interface, FITKAbaAssembly);
ForwardDeclarNS(Interface, FITKComponentManager);
ForwardDeclarNS(Interface, FITKAbaAbstractInteraction);
ForwardDeclarNS(Interface, FITKAbaInteractionPropertyManager);
ForwardDeclarNS(Interface, FITKAbaInteractionSurfToSurfExplicit);
ForwardDeclarNS(Interface, FITKAbaInteractionSurfToSurfStandard);
ForwardDeclarNS(Interface, FITKAbaInteractionGeneralContactExplicit);
ForwardDeclarNS(Interface, FITKAbaInteractionSurfaceFilmCondition);

namespace IO
{
    /**
     * @brief Abaqus 接触 读写适配器
     * @author fulipeng (fulipengqd@yeah.net)
     * @date 2024-03-26
     */
    class FITKAbaqusIOINPAPI FITKAbaqusAdaptorInteraction : public FITKAbaqusAbstractAdaptor
    {
    public:
        explicit FITKAbaqusAdaptorInteraction() = default;
        ~FITKAbaqusAdaptorInteraction() = default;


        /**
         * @brief 获取适配器数据类型名
         * @return 适配器数据类型名
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-26
         */
        QString getAdaptorClass() override;

        /**
         * @brief 设置算例数据对象
         * @param caseData
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-26
         */
        void setCaseData(AbaqusData::FITKDataCase* caseData);

        /**
         * @brief 设置分析步数据对象
         * @param caseData
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-26
         */
        void setStepData(Interface::FITKAbaAbstractStep* stepData);

        /**
         * @brief 适配器读取
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-26
         */
        bool adaptR() override;

        /**
         * @brief 适配器写出
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-26
         */
        bool adaptW() override;

    private:

        /**
         * @brief 读取接触
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-18
         */
        bool readContact();

        /**
         * @brief 读取面面接触
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-18
         */
        bool readContactPair();

        /**
         * @brief 读取通用接触
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-18
         */
        bool readContactInclusions();

        /**
         * @brief 读取接触任务属性
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-23
         */
        bool readContactPropertyAssignment();

        /**
         * @brief   读取表面热传导条件
         * @return  执行结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-14
         */
        bool readSfilm();

        /**
         * @brief 写出接触
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-18
         */
        bool writeContact();
        /**
         * @brief    面面接触写出
         * @return   bool                       是否成功
         * @author   BaGuijun (baguijun@163.com)
         * @date     2026-02-26
         */
        bool writeContactPair();

        /**
         * @brief 写出通用接触
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-18
         */
        bool writeContactInclusions();

        /**
         * @brief 写出接触任务属性
         * @return 状态 true成功， false失败
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-23
         */
        bool writeContactPropertyAssignment();

        /**
         * @brief   写出表面热传导条件
         * @return  执行结果：true成功，false失败
         * @author  lilongyuan (lilongyuan@diso.cn)
         * @date    2025-07-15
         */
        bool writeSfilm();

    private:

        /**
         * @brief 算例数据
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-13
         */
        AbaqusData::FITKDataCase* _caseData{};

        /**
         * @brief 分析步（Step）数据
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-03-15
         */
        Interface::FITKAbaAbstractStep* _stepData{};
        /**
         * @brief  当前分析步是否是初始分析步
         * @author BaGuijun (baguijun@163.com)
         * @date   2026-02-27
         */
        bool _curStepIsInitStep = false;
        /**
         * @brief 接触数据
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-12
         */
        Interface::FITKAbaAbstractInteraction* _iteractionData{};

        /**
         * @brief 所有part下的 集合管理器
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-17
         */
        QList<Interface::FITKComponentManager*> _setManagerList{};

        /**
         * @brief 相互作用属性管理器
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-23
         */
        Interface::FITKAbaInteractionPropertyManager* _interactionPropertyManager{};

        /**
         * @brief 是否显式分析
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-12
         */
        bool isExplicit = false;

        /**
         * @brief 获取接口 工具类
         * @author fulipeng (fulipengqd@yeah.net)
         * @date 2024-04-25
         */
        FITKAbaqusGetInterfaceTool tool;
    };

    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaInteractionSurfToSurfExplicit, FITKAbaqusAdaptorInteraction, 1);
    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaInteractionGeneralContactExplicit, FITKAbaqusAdaptorInteraction, 2);
    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaInteractionSurfaceFilmCondition, FITKAbaqusAdaptorInteraction, 3);
    Register2FITKIOAdaptorFactory(INP, Interface::FITKAbaInteractionSurfToSurfStandard, FITKAbaqusAdaptorInteraction, 4);
}

#endif