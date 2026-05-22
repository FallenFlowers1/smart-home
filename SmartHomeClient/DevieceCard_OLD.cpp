#pragma execution_character_set("utf-8")
#include "DevieceCard.h"
#include "LoginWidget.h"
#include <QDebug>
#include <QFile> 
#include <QMessageBox>


DeviceCard::DeviceCard(Device* device, QWidget* parent)
	:QWidget(parent)
	,m_device(device)
	, m_toggleBtn(nullptr)
	, m_fanIncBtn(nullptr)
	, m_fanDecBtn(nullptr)
{
	setupUI();
	updateUI();
}

DeviceCard::~DeviceCard()
{
	qDebug() << "~DeviceCard";
}

void DeviceCard::updateUI()
{
    if (!m_device) return;

    // 检查UI元素是否已初始化
    if (!m_nameLabel || !m_statusLabel) return;

    // 更新设备名称
    m_nameLabel->setText(m_device->getName());

    // 更新设备状态
	m_statusLabel->setText("状态: " + m_device->getStatusString()); //离线/在线/开/关

    // 更新设备图标
    QPixmap pixmap(m_device->getIconPath());
    m_iconLabel->setPixmap(pixmap.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    // 更新特定设备信息
    m_infoLabel->setText(m_device->getSpecificInfo());

    // 根据设备类型更新特定UI
    switch (m_device->getType())
    {
    case DeviceType::LIGHT:
        if (m_toggleBtn) 
        {
            m_toggleBtn->setText(m_device->isOn() ? "开" : "关");
            // 设置按钮背景颜色
            m_toggleBtn->setStyleSheet(m_device->isOn() ?
                "background-color: #4CAF50; color: white;" :
                "background-color: #f0f0f0; color: black;");
        }
        break;

    case DeviceType::FAN:
        if (m_toggleBtn) 
        {
            m_toggleBtn->setText(m_device->isOn() ? "开" : "关");
            m_toggleBtn->setStyleSheet(m_device->isOn() ?
                "background-color: #4CAF50; color: white;" :
                "background-color: #f0f0f0; color: black;");
        }
        if (m_fanIncBtn) m_fanIncBtn->setEnabled(m_device->getFanSpeed() < 3);
        if (m_fanDecBtn) m_fanDecBtn->setEnabled(m_device->getFanSpeed() > 0);
        break;

    case DeviceType::AIR_CONDITIONER:
        if (m_toggleBtn) 
        {
            m_toggleBtn->setText(m_device->isOn() ? "开" : "关");
            m_toggleBtn->setStyleSheet(m_device->isOn() ?
                "background-color: #4CAF50; color: white;" :
                "background-color: #f0f0f0; color: black;");
        }
        break;

    case DeviceType::CAMERA:
        if (m_toggleBtn) 
        {
            m_toggleBtn->setText(m_device->isOn() ? "开" : "关");
            m_toggleBtn->setStyleSheet(m_device->isOn() ?
                "background-color: #4CAF50; color: white;" :
                "background-color: #f0f0f0; color: black;");
        }
        break;

    case DeviceType::TEMP_HUMIDITY:
        // 温湿度传感器没有开关，只显示数据
        break;

    default:
        if (m_infoLabel) m_infoLabel->setText("未知设备类型");
        break;
    }
}

void DeviceCard::onToggleButtonClicked()
{
    if (!m_device) return;

    // 切换设备状态
    m_device->toggle();

    // 更新UI
    updateUI();

    // 发出信号
    emit deviceToggled(m_device->getId(), m_device->isOn());
}

void DeviceCard::onFanIncreaseClicked()
{
    if (!m_device || m_device->getType() != DeviceType::FAN) return;

    // 增加风扇速度
    if (m_device->increaseFanSpeed()) {
        // 更新UI
        updateUI();

        // 发出信号
        emit fanSpeedChanged(m_device->getId(), m_device->getFanSpeed());
    }
}

void DeviceCard::onFanDecreaseClicked()
{
    if (!m_device || m_device->getType() != DeviceType::FAN) return;

    // 减少风扇速度
    if (m_device->decreaseFanSpeed()) {
        // 更新UI
        updateUI();

        // 发出信号
        emit fanSpeedChanged(m_device->getId(), m_device->getFanSpeed());
    }
}

void DeviceCard::onRemoveButtonClicked()
{
    if (!m_device)
    {
        return;
    }

    QMessageBox::information(this, "提示", QString("已移除设备: %1").arg(m_device->getName()));

    // 发出设备移除信号
    emit deviceRemoved(m_device->getId());
}

// 初始化界面
void DeviceCard::setupUI()
{
    // 创建主布局
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(10, 10, 10, 10);
    m_mainLayout->setSpacing(5);

    // 创建设备图标标签
    m_iconLabel = new QLabel(this);
    m_iconLabel->setAlignment(Qt::AlignCenter); //居中对齐
    m_iconLabel->setFixedSize(60, 60);

    // 创建设备名称标签
    m_nameLabel = new QLabel(this);
	m_nameLabel->setAlignment(Qt::AlignCenter);//居中对齐
	m_nameLabel->setStyleSheet("font-weight: bold; font-size: 14px;"); //加粗字体

    // 创建设备状态标签
    m_statusLabel = new QLabel(this);
    m_statusLabel->setAlignment(Qt::AlignCenter);


    // 创建设备信息标签
    m_infoLabel = new QLabel(this);
    m_infoLabel->setAlignment(Qt::AlignCenter);
	m_infoLabel->setWordWrap(true); //允许换行

    // 创建设备控制按钮区域
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(8);

    // 创建开关按钮
    m_toggleBtn = new QPushButton("开关", this);
    m_toggleBtn->setCheckable(true);
    m_toggleBtn->setFixedSize(70, 30);

    // 创建移除按钮
    m_removeBtn = new QPushButton("移除", this);
    m_removeBtn->setFixedSize(60, 30);
    m_removeBtn->setStyleSheet("background-color: #ff4444; color: white;"); // 红色移除按钮

    // 添加所有控件到主布局
    m_mainLayout->addWidget(m_iconLabel);
    m_mainLayout->addWidget(m_nameLabel);
    m_mainLayout->addWidget(m_statusLabel);
    m_mainLayout->addWidget(m_infoLabel);
    m_mainLayout->addLayout(buttonLayout);

    // 连接信号槽
	connect(m_toggleBtn, &QPushButton::clicked, this, &DeviceCard::onToggleButtonClicked); //开关按钮
	connect(m_removeBtn, &QPushButton::clicked, this, &DeviceCard::onRemoveButtonClicked); //移除按钮
    
    // 3. 风扇专属：增速 / 减速按钮（初始隐藏）
    m_fanIncBtn = new QPushButton("+", this);
    m_fanDecBtn = new QPushButton("-", this);
    m_fanIncBtn->setFixedSize(30, 30);
    m_fanDecBtn->setFixedSize(30, 30);
    m_fanIncBtn->hide(); // 初始隐藏
    m_fanDecBtn->hide();

    // 根据设备类型添加按钮
    if (m_device->getType() == DeviceType::FAN) {
        // 风扇：第一行显示开关，第二行显示增速减速
        // 第一行：开关 + 移除按钮
        buttonLayout->addWidget(m_toggleBtn);
        buttonLayout->addStretch();
        buttonLayout->addWidget(m_removeBtn);

        // 第二行：风扇速度控制
        QHBoxLayout* fanSpeedLayout = new QHBoxLayout();
        fanSpeedLayout->setSpacing(8);
        fanSpeedLayout->addWidget(m_fanDecBtn);
        fanSpeedLayout->addWidget(new QLabel("风速", this));
        fanSpeedLayout->addWidget(m_fanIncBtn);
        fanSpeedLayout->addStretch();

        // 显示增速减速按钮
        m_fanDecBtn->show();
        m_fanIncBtn->show();

        // 连接信号槽
        connect(m_fanIncBtn, &QPushButton::clicked, this, &DeviceCard::onFanIncreaseClicked);
        connect(m_fanDecBtn, &QPushButton::clicked, this, &DeviceCard::onFanDecreaseClicked);

        // 将风扇速度控制布局添加到主布局
        m_mainLayout->addLayout(fanSpeedLayout);
    }

    else if (m_device->getType() == DeviceType::TEMP_HUMIDITY) {
        // 温湿度：无开关，只显示移除
        m_toggleBtn->hide();
        buttonLayout->addStretch();
        buttonLayout->addWidget(m_removeBtn);
    }
    else {
        // 其他设备（灯/空调）：开关 + 移除
        buttonLayout->addWidget(m_toggleBtn);
        buttonLayout->addStretch();
        buttonLayout->addWidget(m_removeBtn);
    }

    // 设置卡片样式
    setStyleSheet("DeviceCard {"
        "background-color: white;"
        "border: 1px solid #999; /* 深色边框，替代原有#ccc */"
        "border-radius: 8px;"
        "margin: 5px;"
        "padding: 12px; /* 增加内边距，内容不贴边 */"
        "}"
        "DeviceCard:hover {"
        "border-color: #4CAF50; /*  hover时变绿色边框 */"
        "background-color: #f9f9f9;"
        "}");

    // 根据设备类型设置特定的UI
    switch (m_device->getType()) {
    case DeviceType::LIGHT:
        setupLightCard();
        break;
    case DeviceType::FAN:
        setupFanCard();
        break;
    case DeviceType::AIR_CONDITIONER:
        setupAirCondCard();
        break;
    case DeviceType::CAMERA:
        setupCameraCard();
        break;
    case DeviceType::TEMP_HUMIDITY:
        setupTempHumCard();
        break;
    default:
        break;
    }
}

void DeviceCard::setupLightCard()
{
    QPixmap pixmap(m_device->getIconPath());
	m_iconLabel->setPixmap(pixmap.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation)); //保持宽高比/平滑变换

    // 设置开关按钮的文本
    m_toggleBtn->setText("开关");
}

void DeviceCard::setupFanCard()
{
    // 设置风扇的图标
    QPixmap pixmap(m_device->getIconPath());
    m_iconLabel->setPixmap(pixmap.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    // 创建风扇速度控制按钮
    m_fanIncBtn = new QPushButton("增速", this);
    m_fanIncBtn->setFixedSize(60, 30);

    m_fanDecBtn = new QPushButton("减速", this);
    m_fanDecBtn->setFixedSize(60, 30);

   
}

void DeviceCard::setupAirCondCard()
{
    // 设置空调的图标
    QPixmap pixmap(m_device->getIconPath());
    m_iconLabel->setPixmap(pixmap.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    // 设置开关按钮的文本
    m_toggleBtn->setText("开关");
}

void DeviceCard::setupCameraCard()
{
    // 设置摄像头的图标
    QPixmap pixmap(m_device->getIconPath());
    m_iconLabel->setPixmap(pixmap.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    // 设置开关按钮的文本
    m_toggleBtn->setText("开关");
}

void DeviceCard::setupTempHumCard()
{
    // 设置温湿度传感器的图标
    QPixmap pixmap(m_device->getIconPath());
    m_iconLabel->setPixmap(pixmap.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation));

    //隐藏开关按钮
    m_toggleBtn->hide();
}
