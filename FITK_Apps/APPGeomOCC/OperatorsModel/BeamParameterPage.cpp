/*
Copyright (c) 2020-2026, Qingdao Digital Intelligent Ship & Ocean Technology Co., Ltd.
All rights reserved.

This file is part of FastCAE and is distributed under the terms of the
BSD 3-Clause License. See the LICENSE file in the project root for details.
*/

#include "BeamParameterPage.h"

#include "FITK_Kernel/FITKAppFramework/FITKAppFramework.h"
#include "FITK_Kernel/FITKAppFramework/FITKGlobalData.h"
#include "FITK_Kernel/FITKAppFramework/FITKMessage.h"
#include "FITK_Kernel/FITKAppFramework/FITKRunTimeSetting.h"
#include "FITK_Kernel/FITKCore/FITKOperatorRepo.h"
#include "FITK_Interface/FITKInterfaceGeometry/FITKAbsGeoModelBox.h"
#include "FITK_Interface/FITKInterfaceGeometry/FITKGeoCommandList.h"
#include "FITK_Interface/FITKInterfaceGeometry/FITKGeoInterfaceFactory.h"
#include "GUIFrame/MainWindow.h"
#include "OperatorsInterface/GraphEventOperator.h"

#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStringList>
#include <QVBoxLayout>

#include <array>
#include <cmath>
#include <memory>

namespace GUI
{
    namespace
    {
        struct MaterialPreset
        {
            const char* label;
            const char* code;
            double E_MPa;
            double yield_MPa;
        };

        constexpr MaterialPreset kMaterials[] = {
            { "Q235 钢", "Q235", 200000.0, 235.0 },
            { "Q355 钢", "Q355", 206000.0, 355.0 },
            { "45 号钢", "45#", 210000.0, 355.0 },
            { "6061 铝合金", "6061-Al", 68900.0, 240.0 },
        };
        constexpr int kMaterialCount = static_cast<int>(sizeof(kMaterials) / sizeof(kMaterials[0]));

        QString formatInput(double value)
        {
            return QString::number(value, 'g', QLocale::FloatingPointShortest);
        }

        QString formatCompact(double value)
        {
            return QString::number(value, 'g', 10);
        }

        bool readPositive(const QString& text, double& out)
        {
            bool ok = false;
            const double val = text.trimmed().toDouble(&ok);
            if (!ok || !std::isfinite(val) || val <= 0.0) return false;
            out = val;
            return true;
        }
    }

    BeamParameterPage::BeamParameterPage(QWidget* mainWindow, QWidget* parent)
        : QWidget(parent)
        , m_mainWindow(mainWindow)
    {
        setObjectName("BeamParameterPage");

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(8);

        auto* heading = new QLabel(QStringLiteral("实心矩形梁  ·  两端铰支  ·  基础参数"));
        heading->setObjectName("heading");
        heading->setWordWrap(true);
        root->addWidget(heading);

        // 3 行 2 列紧凑表单（保留原对象名 L_mm / b_mm / h_mm / E_MPa / limit_mm 兼容推荐与测试）
        auto* fields = new QGridLayout;
        fields->setHorizontalSpacing(6);
        fields->setVerticalSpacing(6);
        fields->setColumnStretch(1, 1);
        fields->setColumnStretch(3, 1);
        root->addLayout(fields);

        auto addField = [&](int row, int col, const QString& label, const char* key) {
            auto* edit = new QLineEdit;
            edit->setObjectName(key);
            edit->setAccessibleName(label);
            fields->addWidget(new QLabel(label), row, col);
            fields->addWidget(edit, row, col + 1);
            return edit;
        };

        m_span = addField(0, 0, QStringLiteral("跨度 L (mm)"), "L_mm");
        m_limit = addField(0, 2, QStringLiteral("挠度限值 (mm)"), "limit_mm");
        m_width = addField(1, 0, QStringLiteral("原宽 b (mm)"), "b_mm");
        m_height = addField(1, 2, QStringLiteral("原高 h (mm)"), "h_mm");

        m_materialCombo = new QComboBox;
        m_materialCombo->setObjectName("materialPreset");
        m_materialCombo->setMinimumWidth(64);
        for (const auto& mat : kMaterials)
        {
            m_materialCombo->addItem(QString::fromUtf8(mat.label));
        }
        m_materialCombo->addItem(QStringLiteral("自定义"));
        fields->addWidget(new QLabel(QStringLiteral("材料预设")), 2, 0);
        fields->addWidget(m_materialCombo, 2, 1);

        m_modulus = addField(2, 2, QStringLiteral("模量 E (MPa)"), "E_MPa");

        // 实时截面属性与校验卡片（左右对齐网格布局）
        m_cardFrame = new QFrame;
        m_cardFrame->setObjectName("paramCard");
        auto* cardOuter = new QVBoxLayout(m_cardFrame);
        cardOuter->setContentsMargins(10, 9, 10, 9);
        cardOuter->setSpacing(6);

        m_cardError = new QLabel;
        m_cardError->setWordWrap(true);
        m_cardError->setTextFormat(Qt::PlainText);
        m_cardError->hide();
        cardOuter->addWidget(m_cardError);

        m_cardContent = new QWidget;
        auto* contentLayout = new QVBoxLayout(m_cardContent);
        contentLayout->setContentsMargins(0, 0, 0, 0);
        contentLayout->setSpacing(6);

        auto* headerRow = new QHBoxLayout;
        headerRow->setContentsMargins(0, 0, 0, 0);
        m_valSize = new QLabel;
        m_valSize->setTextFormat(Qt::PlainText);
        m_valSize->setTextInteractionFlags(Qt::TextSelectableByMouse);
        m_valSize->setStyleSheet("font-weight:600;");
        m_valMaterial = new QLabel;
        m_valMaterial->setTextFormat(Qt::PlainText);
        m_valMaterial->setTextInteractionFlags(Qt::TextSelectableByMouse);
        m_valMaterial->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        headerRow->addWidget(m_valSize);
        headerRow->addStretch();
        headerRow->addWidget(m_valMaterial);
        contentLayout->addLayout(headerRow);

        auto* divider = new QFrame;
        divider->setFixedHeight(1);
        divider->setStyleSheet("background:#bfe5d9;");
        contentLayout->addWidget(divider);

        auto* metricsGrid = new QGridLayout;
        metricsGrid->setContentsMargins(0, 0, 0, 0);
        metricsGrid->setHorizontalSpacing(6);
        metricsGrid->setVerticalSpacing(4);
        metricsGrid->setColumnStretch(1, 1);
        metricsGrid->setColumnMinimumWidth(2, 14);
        metricsGrid->setColumnStretch(4, 1);

        auto makeMetric = [&](int row, int col, const QString& title) -> QLabel* {
            auto* k = new QLabel(title);
            k->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            auto* v = new QLabel;
            v->setTextFormat(Qt::PlainText);
            v->setTextInteractionFlags(Qt::TextSelectableByMouse);
            v->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            v->setStyleSheet("font-weight:600;");
            metricsGrid->addWidget(k, row, col);
            metricsGrid->addWidget(v, row, col + 1);
            return v;
        };

        m_valArea = makeMetric(0, 0, QStringLiteral("截面积 A"));
        m_valInertia = makeMetric(0, 3, QStringLiteral("惯性矩 I"));
        m_valModulusW = makeMetric(1, 0, QStringLiteral("截面模量 W"));
        m_valRatio = makeMetric(1, 3, QStringLiteral("挠跨比"));
        contentLayout->addLayout(metricsGrid);

        cardOuter->addWidget(m_cardContent);
        root->addWidget(m_cardFrame);

        // 参数持久化按钮行
        m_saveBtn = new QPushButton(QStringLiteral("保存参数"));
        m_saveBtn->setObjectName("saveBeamParams");
        m_loadBtn = new QPushButton(QStringLiteral("读取上次"));
        m_loadBtn->setObjectName("loadBeamParams");
        m_resetBtn = new QPushButton(QStringLiteral("恢复默认"));
        m_resetBtn->setObjectName("resetBeamParams");

        auto* persistenceBar = new QHBoxLayout;
        persistenceBar->addWidget(m_saveBtn);
        persistenceBar->addWidget(m_loadBtn);
        persistenceBar->addWidget(m_resetBtn);
        root->addLayout(persistenceBar);

        // 主按钮：生成或原地更新原梁三维实体
        m_modelBtn = new QPushButton(QStringLiteral("生成 / 更新原梁模型"));
        m_modelBtn->setObjectName("makeOriginalBeam");
        root->addWidget(m_modelBtn);

        // 工作流引导按钮：下一步进入载荷设置
        m_nextBtn = new QPushButton(QStringLiteral("下一步：前往载荷设置  →"));
        m_nextBtn->setObjectName("goToBeamLoads");
        root->addWidget(m_nextBtn);

        m_statusLabel = new QLabel;
        m_statusLabel->setObjectName("paramMessage");
        m_statusLabel->setWordWrap(true);
        m_statusLabel->setTextFormat(Qt::PlainText);
        m_statusLabel->setStyleSheet("color:#415866; padding:3px;");
        root->addWidget(m_statusLabel);

        // 连接输入信号
        connect(m_span, &QLineEdit::textChanged, this, [this] { onFieldEdited(false); });
        connect(m_width, &QLineEdit::textChanged, this, [this] { onFieldEdited(false); });
        connect(m_height, &QLineEdit::textChanged, this, [this] { onFieldEdited(false); });
        connect(m_modulus, &QLineEdit::textChanged, this, [this] { onFieldEdited(true); });
        connect(m_limit, &QLineEdit::textChanged, this, [this] { onFieldEdited(false); });

        connect(m_materialCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, &BeamParameterPage::onMaterialPresetChanged);

        connect(m_saveBtn, &QPushButton::clicked, this, &BeamParameterPage::onSaveParams);
        connect(m_loadBtn, &QPushButton::clicked, this, &BeamParameterPage::onLoadParams);
        connect(m_resetBtn, &QPushButton::clicked, this, &BeamParameterPage::onResetDefaults);
        connect(m_modelBtn, &QPushButton::clicked, this, &BeamParameterPage::onCreateOrUpdateOriginalBeam);
        connect(m_nextBtn, &QPushButton::clicked, this, &BeamParameterPage::nextStepRequested);

        refreshLoadButtonState();
    }

    void BeamParameterPage::setFromInput(const Beam::Input& data)
    {
        {
            const QSignalBlocker b1(m_span);
            const QSignalBlocker b2(m_width);
            const QSignalBlocker b3(m_height);
            const QSignalBlocker b4(m_modulus);
            const QSignalBlocker b5(m_limit);
            m_span->setText(formatInput(data.L_mm));
            m_width->setText(formatInput(data.original.b_mm));
            m_height->setText(formatInput(data.original.h_mm));
            m_modulus->setText(formatInput(data.E_MPa));
            m_limit->setText(formatInput(data.limit_mm));
        }

        syncMaterialPresetFromModulus(data.E_MPa);
        updateSummaryAndState();
        refreshLoadButtonState();
    }

    bool BeamParameterPage::parseParams(CoreParams& out, QString& error) const
    {
        if (!readPositive(m_span->text(), out.L_mm)) { error = QStringLiteral("跨度 L 须为正数"); return false; }
        if (!readPositive(m_width->text(), out.b_mm)) { error = QStringLiteral("原宽 b 须为正数"); return false; }
        if (!readPositive(m_height->text(), out.h_mm)) { error = QStringLiteral("原高 h 须为正数"); return false; }
        if (!readPositive(m_modulus->text(), out.E_MPa)) { error = QStringLiteral("弹性模量 E 须为正数"); return false; }
        if (!readPositive(m_limit->text(), out.limit_mm)) { error = QStringLiteral("挠度限值须为正数"); return false; }
        return true;
    }

    void BeamParameterPage::onFieldEdited(bool fromModulus)
    {
        if (fromModulus)
        {
            double E = 0.0;
            if (readPositive(m_modulus->text(), E))
                syncMaterialPresetFromModulus(E);
            else
            {
                const QSignalBlocker blk(m_materialCombo);
                m_materialCombo->setCurrentIndex(kMaterialCount);
            }
        }

        updateSummaryAndState();
        emit parametersChanged();
    }

    void BeamParameterPage::onMaterialPresetChanged(int index)
    {
        if (index < 0 || index >= kMaterialCount) return;
        {
            const QSignalBlocker blk(m_modulus);
            m_modulus->setText(formatInput(kMaterials[index].E_MPa));
        }
        updateSummaryAndState();
        emit parametersChanged();
    }

    void BeamParameterPage::syncMaterialPresetFromModulus(double E_MPa)
    {
        const QSignalBlocker blk(m_materialCombo);
        for (int i = 0; i < kMaterialCount; ++i)
        {
            if (std::abs(E_MPa - kMaterials[i].E_MPa) <= 1e-6)
            {
                m_materialCombo->setCurrentIndex(i);
                return;
            }
        }
        m_materialCombo->setCurrentIndex(kMaterialCount);
    }

    void BeamParameterPage::updateSummaryAndState()
    {
        CoreParams p;
        QString error;
        if (!parseParams(p, error))
        {
            m_cardFrame->setStyleSheet(
                "QFrame#paramCard { background:#fdecec; border-radius:5px; }"
                "QFrame#paramCard QLabel { color:#9c2222; background:transparent; font-weight:600; }");
            m_cardContent->hide();
            m_cardError->setText(QStringLiteral("输入待修正：%1").arg(error));
            m_cardError->show();
            m_saveBtn->setEnabled(false);
            m_modelBtn->setEnabled(false);
            return;
        }

        const double area = p.b_mm * p.h_mm;
        const double inertia = area * p.h_mm * p.h_mm / 12.0;
        const double modulusW = area * p.h_mm / 6.0;
        const double ratio = p.L_mm / p.limit_mm;

        QString matTag = QStringLiteral("自定义材料");
        const int matIdx = m_materialCombo->currentIndex();
        if (matIdx >= 0 && matIdx < kMaterialCount)
        {
            matTag = QStringLiteral("%1（屈服 %2 MPa）")
                .arg(QString::fromUtf8(kMaterials[matIdx].code))
                .arg(formatCompact(kMaterials[matIdx].yield_MPa));
        }

        m_cardFrame->setStyleSheet(
            "QFrame#paramCard { background:#e1f5ee; border-radius:5px; }"
            "QFrame#paramCard QLabel { color:#07594c; background:transparent; }");
        m_cardError->hide();
        m_cardContent->show();

        m_valSize->setText(QStringLiteral("原梁 %1 × %2 × %3 mm")
            .arg(formatCompact(p.L_mm), formatCompact(p.b_mm), formatCompact(p.h_mm)));
        m_valMaterial->setText(matTag);
        m_valArea->setText(QStringLiteral("%1 mm²").arg(formatCompact(area)));
        m_valInertia->setText(QStringLiteral("%1 mm⁴").arg(formatCompact(inertia)));
        m_valModulusW->setText(QStringLiteral("%1 mm³").arg(formatCompact(modulusW)));
        m_valRatio->setText(QStringLiteral("L / %1").arg(QString::number(ratio, 'f', 0)));

        m_saveBtn->setEnabled(true);
        m_modelBtn->setEnabled(true);
        pushToRunTimeSetting(p);
    }

    void BeamParameterPage::pushToRunTimeSetting(const CoreParams& p)
    {
        auto* setting = FITKGLODATA ? FITKGLODATA->getRunTimeSetting() : nullptr;
        if (!setting) return;

        const int matIdx = m_materialCombo->currentIndex();
        const QString matCode = (matIdx >= 0 && matIdx < kMaterialCount)
            ? QString::fromUtf8(kMaterials[matIdx].code)
            : QStringLiteral("Custom");

        setting->setValue(QStringLiteral("Beam/L_mm"), p.L_mm);
        setting->setValue(QStringLiteral("Beam/b_mm"), p.b_mm);
        setting->setValue(QStringLiteral("Beam/h_mm"), p.h_mm);
        setting->setValue(QStringLiteral("Beam/E_MPa"), p.E_MPa);
        setting->setValue(QStringLiteral("Beam/limit_mm"), p.limit_mm);
        setting->setValue(QStringLiteral("Beam/material"), matCode);
        setting->setValue(QStringLiteral("Beam/original_cmd_id"), m_originalBeamCmdId);
    }

    QString BeamParameterPage::paramsFilePath() const
    {
        const QString appDir = QCoreApplication::applicationDirPath();
        return QDir::cleanPath(appDir + QStringLiteral("/../WorkDir/beam_params.json"));
    }

    void BeamParameterPage::refreshLoadButtonState()
    {
        const bool exists = QFileInfo::exists(paramsFilePath());
        m_loadBtn->setEnabled(exists);
        if (exists && m_statusLabel->text().isEmpty())
        {
            m_statusLabel->setText(QStringLiteral("检测到已保存的参数配置，可点击“读取上次”恢复。"));
        }
    }

    void BeamParameterPage::onSaveParams()
    {
        CoreParams p;
        QString error;
        if (!parseParams(p, error))
        {
            m_statusLabel->setText(QStringLiteral("保存失败：%1").arg(error));
            return;
        }

        const QString path = paramsFilePath();
        QDir().mkpath(QFileInfo(path).absolutePath());

        const int matIdx = m_materialCombo->currentIndex();
        const QString matCode = (matIdx >= 0 && matIdx < kMaterialCount)
            ? QString::fromUtf8(kMaterials[matIdx].code)
            : QStringLiteral("Custom");

        QJsonObject obj;
        obj.insert(QStringLiteral("L_mm"), p.L_mm);
        obj.insert(QStringLiteral("b_mm"), p.b_mm);
        obj.insert(QStringLiteral("h_mm"), p.h_mm);
        obj.insert(QStringLiteral("E_MPa"), p.E_MPa);
        obj.insert(QStringLiteral("limit_mm"), p.limit_mm);
        obj.insert(QStringLiteral("material"), matCode);
        obj.insert(QStringLiteral("original_cmd_id"), m_originalBeamCmdId);

        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            m_statusLabel->setText(QStringLiteral("无法写入文件：%1").arg(path));
            return;
        }
        const QByteArray payload = QJsonDocument(obj).toJson(QJsonDocument::Indented);
        const qint64 written = file.write(payload);
        file.close();
        if (written != payload.size())
        {
            m_statusLabel->setText(QStringLiteral("写入参数文件未完成：%1").arg(path));
            return;
        }

        pushToRunTimeSetting(p);
        refreshLoadButtonState();
        m_statusLabel->setText(QStringLiteral("参数已保存到 WorkDir/beam_params.json。"));
        AppFrame::FITKMessageNormal(
            QStringLiteral("横梁基础参数已保存: L=%1 mm, b=%2 mm, h=%3 mm, E=%4 MPa, limit=%5 mm (%6)")
                .arg(formatCompact(p.L_mm), formatCompact(p.b_mm), formatCompact(p.h_mm),
                     formatCompact(p.E_MPa), formatCompact(p.limit_mm), path));
    }

    void BeamParameterPage::onLoadParams()
    {
        QByteArray raw;
        {
            QFile file(paramsFilePath());
            if (!file.open(QIODevice::ReadOnly))
            {
                m_statusLabel->setText(QStringLiteral("未找到已保存的参数文件。"));
                refreshLoadButtonState();
                return;
            }
            raw = file.readAll();
            file.close();
        }

        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject())
        {
            m_statusLabel->setText(QStringLiteral("参数文件格式无效，请检查 WorkDir/beam_params.json。"));
            return;
        }

        const QJsonObject obj = doc.object();
        QStringList invalidFields;
        auto readJsonPositive = [&](const QString& key, const QString& label, double& out) {
            if (!obj.contains(key))
            {
                invalidFields << QStringLiteral("%1（缺失）").arg(label);
                return;
            }
            const QJsonValue val = obj.value(key);
            if (!val.isDouble())
            {
                invalidFields << QStringLiteral("%1（非数值）").arg(label);
                return;
            }
            const double num = val.toDouble();
            if (!std::isfinite(num) || num <= 0.0)
            {
                invalidFields << QStringLiteral("%1（须为正数）").arg(label);
                return;
            }
            out = num;
        };

        Beam::Input loaded;
        readJsonPositive(QStringLiteral("L_mm"), QStringLiteral("跨度 L"), loaded.L_mm);
        readJsonPositive(QStringLiteral("b_mm"), QStringLiteral("原宽 b"), loaded.original.b_mm);
        readJsonPositive(QStringLiteral("h_mm"), QStringLiteral("原高 h"), loaded.original.h_mm);
        readJsonPositive(QStringLiteral("E_MPa"), QStringLiteral("模量 E"), loaded.E_MPa);
        readJsonPositive(QStringLiteral("limit_mm"), QStringLiteral("挠度限值"), loaded.limit_mm);

        if (!invalidFields.isEmpty())
        {
            m_statusLabel->setText(
                QStringLiteral("读取失败，参数文件存在无效字段：%1。当前界面参数未改动。")
                    .arg(invalidFields.join(QStringLiteral("、"))));
            return;
        }

        setFromInput(loaded);
        emit parametersChanged();
        m_statusLabel->setText(QStringLiteral("已从 WorkDir/beam_params.json 恢复上次保存的参数。"));
    }

    void BeamParameterPage::onResetDefaults()
    {
        Beam::Input defaults;
        setFromInput(defaults);
        emit parametersChanged();
        m_statusLabel->setText(QStringLiteral("已恢复默认参数（1200 × 30 × 50 mm，Q235，限值 0.6 mm）。"));
    }

    void BeamParameterPage::onCreateOrUpdateOriginalBeam()
    {
        CoreParams p;
        QString error;
        if (!parseParams(p, error))
        {
            m_statusLabel->setText(QStringLiteral("无法建模：%1").arg(error));
            return;
        }

        auto* window = qobject_cast<MainWindow*>(m_mainWindow);
        if (!window || (window->getSketchAction() && window->getSketchAction()->isChecked()))
        {
            m_statusLabel->setText(QStringLiteral("请先退出草图模式再生成原梁模型。"));
            return;
        }

        auto* list = FITKGLODATA ? FITKGLODATA->getGeometryData<Interface::FITKGeoCommandList>() : nullptr;
        auto* graph = FITKOPERREPO->getOperatorT<EventOper::GraphEventOperator>("GraphPreprocess");
        auto* factory = Interface::FITKInterfaceGeometryFactory::getInstance();
        if (!list || !graph || !factory)
        {
            m_statusLabel->setText(QStringLiteral("几何建模环境尚未就绪。"));
            return;
        }

        std::array<double, 3> dims{ p.L_mm, p.b_mm, p.h_mm };
        std::array<double, 3> base{ 0.0, -p.b_mm / 2.0, -p.h_mm / 2.0 };
        using Box = Interface::FITKAbsGeoModelBox;

        Box* existing = (m_originalBeamCmdId > 0)
            ? dynamic_cast<Box*>(list->getDataByID(m_originalBeamCmdId))
            : nullptr;

        QString modelName;
        int cmdId = -1;
        bool updatedInPlace = false;

        if (existing)
        {
            existing->setPoint1(base.data());
            existing->setLength(dims.data());
            if (!existing->update() || !existing->getShapeAgent())
            {
                m_statusLabel->setText(QStringLiteral("原梁实体更新失败，请检查尺寸。"));
                return;
            }
            modelName = QStringLiteral("Beam-Original-%1x%2x%3")
                .arg(formatCompact(p.L_mm), formatCompact(p.b_mm), formatCompact(p.h_mm));
            existing->setDataObjectName(modelName);
            cmdId = existing->getDataObjectID();
            updatedInPlace = true;
        }
        else
        {
            std::unique_ptr<Box> box(
                factory->createCommandT<Box>(Interface::FITKGeoEnum::FITKGeometryComType::FGTBox));
            if (!box)
            {
                m_statusLabel->setText(QStringLiteral("无法创建矩形梁实体。"));
                return;
            }
            box->setPoint1(base.data());
            box->setLength(dims.data());
            if (!box->update() || !box->getShapeAgent())
            {
                m_statusLabel->setText(QStringLiteral("原梁实体生成失败，请检查尺寸。"));
                return;
            }
            modelName = list->checkName(
                QStringLiteral("Beam-Original-%1x%2x%3")
                    .arg(formatCompact(p.L_mm), formatCompact(p.b_mm), formatCompact(p.h_mm)));
            box->setDataObjectName(modelName);
            cmdId = box->getDataObjectID();
            list->appendDataObj(box.release());
        }

        m_originalBeamCmdId = cmdId;
        pushToRunTimeSetting(p);

        graph->updateGraph(cmdId);
        window->updateGeometryTree();
        if (auto* iso = window->findChild<QAction*>("actionGUIViewISO")) iso->trigger();
        graph->reRender(true);

        const QString actionWord = updatedInPlace ? QStringLiteral("已原地更新") : QStringLiteral("已生成");
        m_statusLabel->setText(QStringLiteral("%1原梁模型 %2，可在几何树与 3D 视图查看。").arg(actionWord, modelName));
        AppFrame::FITKMessageNormal(
            QStringLiteral("%1原梁三维模型: %2 (L=%3, b=%4, h=%5 mm)")
                .arg(actionWord, modelName, formatCompact(p.L_mm), formatCompact(p.b_mm), formatCompact(p.h_mm)));
    }
}
