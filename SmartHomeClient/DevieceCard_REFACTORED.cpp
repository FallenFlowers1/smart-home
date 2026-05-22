#pragma execution_character_set("utf-8")
#include "DevieceCard.h"
#include <QDebug>
#include <QMessageBox>

// ==================== 构造和析构 ====================

DeviceCard::DeviceCard(Device* device, QWidget* parent)
    : QWidget(parent)
    , m_device(device)
    , m_toggleBtn(nullptr)
    , m_fanIncBtn(nullptr)
    , m_fanDecBtn(nullptr)
    , m_iconLabel(nullptr)
    , m_nameLabel(nullptr)
    , m_statusLabel(nullptr)
    , m_infoLabel(nullptr)
    , m_removeBtn(nullptr)
    , m_mainLayout(nullptr)
{
    setupUI();      // 1. 创建UI元素和布局
    updateUI();     // 2. 根据设备数据更新显示
}

DeviceCard::~DeviceCard()
{
    qDebug() << "DeviceCard销毁:" << (m_device ? m_device->getName() : "未知设备");
}

// ==================== UI初始化（只负责创建控件） ====================

void DeviceCard::setupUI()
{
    // 1. 创建主布局
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(10, 10, 10, 10);
    m_mainLayout->setSpacing(5);

    // 2. 创建公共UI元素
    createCommonWidgets();

    // 3. 根据设备类型创建特定控件
    createDeviceSpecificWidgets();

    // 4. 组装布局
    assembleLayout();

    // 5. 连接信号槽
    connectSignals();
}

void DeviceCard::createCommonWidgets()
{
    // 设备图标
    m_iconLabel = new QLabel(this);
    m_iconLabel->setAlignment(Qt::AlignCenter);
    m_iconLabel->setFixedSize(60, 60);

    // 设备名称
    m_nameLabel = new QLabel(this);
    m_nameLabel->setAlignment(Qt::AlignCenter);
    m_nameLabel->setStyleSheet("font-weight: bold; font-size: 14px;");

    // 设备状态
    m_statusLabel = new QLabel(this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setStyleSheet("font-size: 12px; color: #666;");

    // 设备信息（温度、风速等）
    m_infoLabel = new QLabel(this);
    m_infoLabel->setAlignment(Qt::AlignCenter);
    m_infoLabel->setWordWrap(true);
    m_infoLabel->setStyleSheet("font-size: 12px; color: #888;");

    // 开关按钮（大部分设备都有）
    m_toggleBtn = new QPushButton("开关", this);
    m_toggleBtn->setCheckable(true);
    m_toggleBtn->setFixedSize(70, 30);

    // 移除按钮（所有设备都有）
    m_removeBtn = new QPushButton("移除", this);
    m_removeBtn->setFixedSize(60, 30);
    m_removeBtn->setStyleSheet(
        "QPushButton {"
        "   background-color: #ff4444;"
        "   color: white;"
        "   border: none;"
        "   border-radius: 4px;"
        "}"
        "QPushButton:hover {"
        "   background-color: #ff6666;"
        "}"
    );
}

void DeviceCard::createDeviceSpecificWidgets()
{
    if (!m_device) return;

    switch (m_device->getType()) {
    case DeviceType::FAN:
        // 风扇专属：增速减速按钮
        m_fanDecBtn = new QPushButton("-", this);
        m_fanIncBtn = new QPushButton("+", this);
        m_fanDecBtn->setFixedSize(35, 30);
        m_fanIncBtn->setFixedSize(35, 30);
        break;

    case DeviceType::TEMP_HUMIDITY:
        // 温湿度传感器没有开关按钮
        m_toggleBtn->hide();
        break;

    default:
        // 其他设备使用默认按钮
        break;
    }
}

void DeviceCard::assembleLayout()
{
    if (!m_device) return;

    // 添加公共元素
    m_mainLayout->addWidget(m_iconLabel);
    m_mainLayout->addWidget(m_nameLabel);
    m_mainLayout->addWidget(m_statusLabel);
    m_mainLayout->addWidget(m_infoLabel);

    // 第一行按钮布局
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(8);

    // 根据设备类型组装按钮
    switch (m_device->getType()) {
    case DeviceType::FAN:
        // 风扇：开关 + 移除
        buttonLayout->addWidget(m_toggleBtn);
        buttonLayout->addStretch();
        buttonLayout->addWidget(m_removeBtn);
        m_mainLayout->addLayout(buttonLayout);

        // 第二行：风速控制
        {
            QHBoxLayout* fanSpeedLayout = new QHBoxLayout();
            fanSpeedLayout->setSpacing(8);
            fanSpeedLayout->addWidget(m_fanDecBtn);
            
            QLabel* speedLabel = new QLabel("风速", this);
            speedLabel->setAlignment(Qt::AlignCenter);
            speedLabel->setStyleSheet("color: #666; font-size: 12px;");
            fanSpeedLayout->addWidget(speedLabel);
            
            fanSpeedLayout->addWidget(m_fanIncBtn);
            fanSpeedLayout->addStretch();
            
            m_mainLayout->addLayout(fanSpeedLayout);
        }
        break;

    case DeviceType::TEMP_HUMIDITY:
        // 温湿度：只有移除按钮
        buttonLayout->addStretch();
        buttonLayout->addWidget(m_removeBtn);
        m_mainLayout->addLayout(buttonLayout);
        break;

    default:
        // 其他设备：开关 + 移除
        buttonLayout->addWidget(m_toggleBtn);
        buttonLayout->addStretch();
        buttonLayout->addWidget(m_removeBtn);
        m_mainLayout->addLayout(buttonLayout);
        break;
    }
}

void DeviceCard::connectSignals()
{
    // 开关按钮信号
    if (m_toggleBtn && !m_toggleBtn->isHidden()) {
        connect(m_toggleBtn, &QPushButton::clicked, this, &DeviceCard::onToggleButtonClicked);
    }

    // 移除按钮信号
    connect(m_removeBtn, &QPushButton::clicked, this, &DeviceCard::onRemoveButtonClicked);

    // 风扇按钮信号
    if (m_fanIncBtn && m_fanDecBtn) {
        connect(m_fanIncBtn, &QPushButton::clicked, this, &DeviceCard::onFanIncreaseClicked);
        connect(m_fanDecBtn, &QPushButton::clicked, this, &DeviceCard::onFanDecreaseClicked);
    }
}

// ==================== UI更新（只负责更新显示） ====================

void DeviceCard::updateUI()
{
    if (!m_device) return;
    if (!m_nameLabel || !m_statusLabel) return;

    // 更新基本信息
    m_nameLabel->setText(m_device->getName());
    m_statusLabel->setText(m_device->getStatusString());
    m_infoLabel->setText(m_device->getSpecificInfo());

    // 更新图标
    QPixmap pixmap(m_device->getIconPath());
    if (!pixmap.isNull()) {
        m_iconLabel->setPixmap(pixmap.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    // 更新开关按钮状态
    updateToggleButton();

    // 更新设备特定UI
    updateDeviceSpecificUI();
}

void DeviceCard::updateToggleButton()
{
    if (!m_toggleBtn || m_toggleBtn->isHidden()) return;
    if (!m_device) return;

    bool isOn = m_device->isOn();
    m_toggleBtn->setText(isOn ? "开" : "关");
    m_toggleBtn->setChecked(isOn);

    // 统一的按钮样式
    QString style = isOn ?
        "QPushButton { background-color: #4CAF50; color: white; border: none; border-radius: 4px; }"
        "QPushButton:hover { background-color: #66BB6A; }" :
        "QPushButton { background-color: #f0f0f0; color: #333; border: 1px solid #ddd; border-radius: 4px; }"
        "QPushButton:hover { background-color: #e0e0e0; }";
    
    m_toggleBtn->setStyleSheet(style);
}

void DeviceCard::updateDeviceSpecificUI()
{
    if (!m_device) return;

    switch (m_device->getType()) {
    case DeviceType::FAN:
        // 更新风扇按钮可用状态
        if (m_fanIncBtn) m_fanIncBtn->setEnabled(m_device->getFanSpeed() < 3);
        if (m_fanDecBtn) m_fanDecBtn->setEnabled(m_device->getFanSpeed() > 0);
        break;

    default:
        break;
    }
}

// ==================== 事件处理 ====================

void DeviceCard::onToggleButtonClicked()
{
    if (!m_device) return;

    m_device->toggle();
    updateUI();

    emit deviceToggled(m_device->getId(), m_device->isOn());
    qDebug() << "设备切换:" << m_device->getName() << "状态:" << (m_device->isOn() ? "开" : "关");
}

void DeviceCard::onFanIncreaseClicked()
{
    if (!m_device || m_device->getType() != DeviceType::FAN) return;

    if (m_device->increaseFanSpeed()) {
        updateUI();
        emit fanSpeedChanged(m_device->getId(), m_device->getFanSpeed());
        qDebug() << "风扇加速:" << m_device->getName() << "速度:" << m_device->getFanSpeed();
    }
}

void DeviceCard::onFanDecreaseClicked()
{
    if (!m_device || m_device->getType() != DeviceType::FAN) return;

    if (m_device->decreaseFanSpeed()) {
        updateUI();
        emit fanSpeedChanged(m_device->getId(), m_device->getFanSpeed());
        qDebug() << "风扇减速:" << m_device->getName() << "速度:" << m_device->getFanSpeed();
    }
}

void DeviceCard::onRemoveButtonClicked()
{
    if (!m_device) return;

    // 弹出确认对话框
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "确认删除",
        QString("确定要移除设备 '%1' 吗？").arg(m_device->getName()),
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes) {
        qDebug() << "移除设备:" << m_device->getName();
        emit deviceRemoved(m_device->getId());
    }
}

