/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

#pragma once

#include "BeamRecommendation.h"
#include <QWidget>

class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;

namespace GUI
{
    /**
     * @brief 横梁设计侧边栏“参数设置”独立页面
     *
     * 提供材料预设、实时输入校验与截面几何属性计算、
     * 参数本地持久化（WorkDir/beam_params.json + FITKRunTimeSetting）
     * 以及原梁三维实体生成/原地更新，并与 BeamRecommendationDock 完全兼容。
     */
    class BeamParameterPage final : public QWidget
    {
        Q_OBJECT
    public:
        explicit BeamParameterPage(QWidget* mainWindow, QWidget* parent = nullptr);

        QLineEdit* spanEdit() const { return m_span; }
        QLineEdit* widthEdit() const { return m_width; }
        QLineEdit* heightEdit() const { return m_height; }
        QLineEdit* modulusEdit() const { return m_modulus; }
        QLineEdit* limitEdit() const { return m_limit; }

        void setFromInput(const Beam::Input& data);

    signals:
        void parametersChanged();
        void nextStepRequested();

    private:
        struct CoreParams
        {
            double L_mm = 1200.0;
            double b_mm = 30.0;
            double h_mm = 50.0;
            double E_MPa = 200000.0;
            double limit_mm = 0.6;
        };

        bool parseParams(CoreParams& out, QString& error) const;
        void onFieldEdited(bool fromModulus);
        void onMaterialPresetChanged(int index);
        void syncMaterialPresetFromModulus(double E_MPa);
        void updateSummaryAndState();
        void pushToRunTimeSetting(const CoreParams& params);

        void onSaveParams();
        void onLoadParams();
        void onResetDefaults();
        void onCreateOrUpdateOriginalBeam();

        QString paramsFilePath() const;
        void refreshLoadButtonState();

        QWidget* m_mainWindow{ nullptr };
        QComboBox* m_materialCombo{ nullptr };
        QLineEdit* m_span{ nullptr };
        QLineEdit* m_width{ nullptr };
        QLineEdit* m_height{ nullptr };
        QLineEdit* m_modulus{ nullptr };
        QLineEdit* m_limit{ nullptr };
        QFrame* m_cardFrame{ nullptr };
        QWidget* m_cardContent{ nullptr };
        QLabel* m_cardError{ nullptr };
        QLabel* m_valSize{ nullptr };
        QLabel* m_valMaterial{ nullptr };
        QLabel* m_valArea{ nullptr };
        QLabel* m_valInertia{ nullptr };
        QLabel* m_valModulusW{ nullptr };
        QLabel* m_valRatio{ nullptr };
        QLabel* m_statusLabel{ nullptr };
        QPushButton* m_saveBtn{ nullptr };
        QPushButton* m_loadBtn{ nullptr };
        QPushButton* m_resetBtn{ nullptr };
        QPushButton* m_modelBtn{ nullptr };
        QPushButton* m_nextBtn{ nullptr };
        int m_originalBeamCmdId{ -1 };
    };
}
