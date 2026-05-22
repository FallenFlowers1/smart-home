#pragma execution_character_set("utf-8")
#include "DevieceCard.h"
#include <QDebug>
#include <QMessageBox>
#include <QDialog>
#include <QTimer>
#include <QStyle>
#include <QStyleOption>
#include <QPainter>
#include <QApplication>
#include <QGraphicsDropShadowEffect>
#include <QMouseEvent>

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
    , m_tempHumidityGauge(nullptr)
    , m_viewGaugeBtn(nullptr)
    , m_mainLayout(nullptr)
{
    setupUI();      // 1. 创建UI元素和布局
    updateUI();     // 2. 根据设备数据更新显示
    
    // 强制刷新样式
    this->style()->polish(this);
    this->update();
}

DeviceCard::~DeviceCard()
{
    qDebug() << "DeviceCard销毁:" << (m_device ? m_device->getName() : "未知设备");
}

void DeviceCard::disconnectDevice()
{
    if (m_device) {
        qDebug() << "断开设备连接:" << m_device->getName();
        m_device = nullptr;  // 安全地断开指针连接
    }
}

void DeviceCard::setBindFunctionVisible(bool visible)
{
    if (!visible)
    {
        // 测试模式：隐藏绑定按钮，自动设置为已绑定
        if (m_bindBtn) 
        {
            m_bindBtn->hide();
        }
        if (m_device && m_device->getType() != DeviceType::TEMP_HUMIDITY) 
        {
            m_device->setIsBound(true);  // 自动设置为已绑定
            if (m_toggleBtn)
            {
                m_toggleBtn->show();  // 显示开关按钮
            }
        }
        qDebug() << "测试模式：自动绑定设备";
    } else 
    {
        // 正常模式：根据绑定状态显示按钮
        updateUI();
    }
}

// ==================== UI初始化（只负责创建控件） ====================

void DeviceCard::setupUI()
{
    // 设置卡片固定大小为正方形（宽=高）
    setFixedSize(160, 200);
    
    // 设置对象名称以便样式表识别
    setObjectName("deviceCard");
    
    // 设置卡片外框样式 - 透明背景配色（适配渐变背景）+ 立体阴影
    this->setStyleSheet(
        "DeviceCard#deviceCard {"
        "   background: rgba(255, 255, 255, 0.1);"          // 轻微白色背景
        "   border: 2px solid rgba(255, 255, 255, 0.6);"    // 较细的白色边框
        "   border-radius: 16px;"                           // 现代圆角
        "   padding: 4px;"
        "}"
        "DeviceCard#deviceCard:hover {"
        "   background: rgba(255, 255, 255, 0.2);"          // 悬停时更明显的白色遮罩
        "   border: 2px solid rgba(255, 255, 255, 0.9);"    // 悬停时更亮的白色边框
        "}"
    );
    
    // 添加立体阴影效果（更柔和）
    QGraphicsDropShadowEffect* shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(12);                               // 阴影模糊半径（更小）
    shadow->setColor(QColor(0, 0, 0, 60));                  // 黑色半透明阴影（更淡）
    shadow->setOffset(0, 3);                                 // 阴影向下偏移（更小）
    this->setGraphicsEffect(shadow);
    
    // 1. 创建主布局
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(12, 12, 12, 12);  // 增加内边距
    m_mainLayout->setSpacing(6);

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
    m_nameLabel->setStyleSheet("font-weight: bold; font-size: 14px; color: white; text-shadow: 0 1px 2px rgba(0,0,0,0.3);");

    // 设备状态
    m_statusLabel = new QLabel(this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setStyleSheet("font-size: 12px; color: rgba(255, 255, 255, 0.85); text-shadow: 0 1px 2px rgba(0,0,0,0.3);");

    // 设备信息（温度、风速等）
    m_infoLabel = new QLabel(this);
    m_infoLabel->setAlignment(Qt::AlignCenter);
    m_infoLabel->setWordWrap(false);  // 禁用自动换行，保持单行显示
    m_infoLabel->setStyleSheet("font-size: 12px; color: rgba(255, 255, 255, 0.9); text-shadow: 0 1px 2px rgba(0,0,0,0.3);");

    // 开关按钮（大部分设备都有）
    m_toggleBtn = new QPushButton("开关", this);
    m_toggleBtn->setCheckable(true);
    m_toggleBtn->setFixedSize(70, 30);
    m_toggleBtn->setStyleSheet(
        "QPushButton {"
        "   background-color: #e0e0e0;"  // 关闭时：浅灰色
        "   color: #666;"
        "   border: none;"
        "   border-radius: 15px;"  // 圆角，像iOS开关
        "   font-weight: bold;"
        "   font-size: 12px;"
        "}"
        "QPushButton:hover {"
        "   background-color: #d0d0d0;"
        "}"
        "QPushButton:checked {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "       stop:0 #4facfe, stop:1 #00f2fe);"  // 开启时：蓝色渐变
        "   color: white;"
        "}"
        "QPushButton:checked:hover {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "       stop:0 #5dbaff, stop:1 #30f5ff);"
        "}"
    );

    // 绑定按钮（与开关按钮位置相同，根据绑定状态显示/隐藏）
    m_bindBtn = new QPushButton("绑定", this);
    m_bindBtn->setFixedSize(70, 30);
    m_bindBtn->setStyleSheet(
        "QPushButton {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "       stop:0 #56ab2f, stop:1 #a8e063);"  // 绿色渐变
        "   color: white;"
        "   border: none;"
        "   border-radius: 15px;"
        "   font-weight: bold;"
        "   font-size: 12px;"
        "}"
        "QPushButton:hover {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "       stop:0 #6bc13f, stop:1 #b8f073);"  // 悬停时更亮
        "}"
        "QPushButton:pressed {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "       stop:0 #4a9a25, stop:1 #98d053);"  // 按下时变深
        "}"
    );
    m_bindBtn->hide();  // 默认隐藏，根据设备状态显示

    // 移除按钮（所有设备都有）
    m_removeBtn = new QPushButton("移除", this);
    m_removeBtn->setFixedSize(70, 30);  // 与开关按钮相同大小
    m_removeBtn->setStyleSheet(
        "QPushButton {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "       stop:0 #ff9966, stop:1 #ff6b6b);"  // 暖橘色渐变（与蓝色呼应）
        "   color: white;"
        "   border: none;"
        "   border-radius: 15px;"  // 与开关按钮相同的圆角
        "   font-weight: bold;"
        "   font-size: 12px;"  // 与开关按钮相同的字体大小
        "}"
        "QPushButton:hover {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "       stop:0 #ffaa77, stop:1 #ff8787);"  // 悬停时更亮
        "}"
        "QPushButton:pressed {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "       stop:0 #ff8855, stop:1 #ee5a6f);"  // 按下时变深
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
        // 温湿度传感器：创建查看按钮
        m_toggleBtn->hide();
        m_viewGaugeBtn = new QPushButton("查看", this);
        m_viewGaugeBtn->setFixedSize(70, 30);
        m_viewGaugeBtn->setStyleSheet(
            "QPushButton {"
            "   background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
            "       stop:0 #4facfe, stop:1 #00f2fe);"  // 蓝色渐变
            "   color: white;"
            "   border: none;"
            "   border-radius: 15px;"
            "   font-weight: bold;"
            "   font-size: 12px;"
            "}"
            "QPushButton:hover {"
            "   background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
            "       stop:0 #5dbaff, stop:1 #30f5ff);"
            "}"
            "QPushButton:pressed {"
            "   background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
            "       stop:0 #3a9bef, stop:1 #00d2ee);"
            "}"
        );
        qDebug() << "创建温湿度查看按钮";
        break;
    
    case DeviceType::CAMERA:
        // 摄像头：将开关按钮改为"打开"按钮
        m_toggleBtn->setText("打开");
        m_toggleBtn->setCheckable(false);  // 不需要切换状态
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
    
    // 温湿度传感器不显示文字
    if (m_device->getType() != DeviceType::TEMP_HUMIDITY) {
        m_mainLayout->addWidget(m_infoLabel);
    } else {
        m_infoLabel->hide();  // 隐藏温湿度文字显示
    }

    // 第一行按钮布局
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(8);

    // 根据设备类型组装按钮
    switch (m_device->getType()) {
    case DeviceType::FAN:
        // 风扇：开关/绑定 + 移除
        buttonLayout->addWidget(m_bindBtn);   // 绑定按钮
        buttonLayout->addWidget(m_toggleBtn); // 开关按钮
        buttonLayout->addStretch();
        buttonLayout->addWidget(m_removeBtn);
        //m_mainLayout->addLayout(buttonLayout);
        {
            // 第二行：风速控制
            QHBoxLayout* fanSpeedLayout = new QHBoxLayout();
            fanSpeedLayout->setSpacing(22);
            fanSpeedLayout->addWidget(m_fanDecBtn);

            QLabel* speedLabel = new QLabel("风速", this);
            speedLabel->setAlignment(Qt::AlignCenter);
            speedLabel->setStyleSheet("color: white; font-size: 12px; text-shadow: 0 1px 2px rgba(0,0,0,0.3);");
            fanSpeedLayout->addWidget(speedLabel);

            fanSpeedLayout->addWidget(m_fanIncBtn);
            fanSpeedLayout->addStretch();
            m_mainLayout->addLayout(fanSpeedLayout);
        }
           
            m_mainLayout->addLayout(buttonLayout);
        break;

    case DeviceType::TEMP_HUMIDITY:
        // 温湿度：查看按钮 + 移除按钮
        buttonLayout->addWidget(m_viewGaugeBtn);  // 查看按钮
        buttonLayout->addStretch();
        buttonLayout->addWidget(m_removeBtn);
        m_mainLayout->addLayout(buttonLayout);
        break;

    default:
        // 其他设备：开关/绑定 + 移除（绑定按钮和开关按钮在同一位置，根据状态显示）
        buttonLayout->addWidget(m_bindBtn);   // 绑定按钮
        buttonLayout->addWidget(m_toggleBtn); // 开关按钮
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

    // 绑定按钮信号
    if (m_bindBtn) {
        connect(m_bindBtn, &QPushButton::clicked, this, &DeviceCard::onBindButtonClicked);
    }

    // 移除按钮信号
    connect(m_removeBtn, &QPushButton::clicked, this, &DeviceCard::onRemoveButtonClicked);

    // 风扇按钮信号
    if (m_fanIncBtn && m_fanDecBtn) {
        connect(m_fanIncBtn, &QPushButton::clicked, this, &DeviceCard::onFanIncreaseClicked);
        connect(m_fanDecBtn, &QPushButton::clicked, this, &DeviceCard::onFanDecreaseClicked);
    }
    
    // 温湿度查看按钮信号
    if (m_viewGaugeBtn) {
        connect(m_viewGaugeBtn, &QPushButton::clicked, this, &DeviceCard::onViewGaugeClicked);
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

    // 根据绑定状态显示/隐藏按钮（温湿度传感器除外）
    if (m_device->getType() != DeviceType::TEMP_HUMIDITY) 
    {
        if (m_device->isBound())
         {
            // 已绑定：显示开关按钮，隐藏绑定按钮
            if (m_bindBtn) m_bindBtn->hide();
            if (m_toggleBtn) m_toggleBtn->show();
        } else {
            // 未绑定：显示绑定按钮，隐藏开关按钮
            if (m_toggleBtn) m_toggleBtn->hide();
            if (m_bindBtn) m_bindBtn->show();
        }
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

    // 摄像头设备：按钮始终显示"打开"
    if (m_device->getType() == DeviceType::CAMERA) {
        m_toggleBtn->setText("打开");
        return;
    }

    // 其他设备：根据状态切换"开/关"文本
    bool isOn = m_device->isOn();
    m_toggleBtn->setText(isOn ? "开" : "关");
    m_toggleBtn->setChecked(isOn);
}

void DeviceCard::updateDeviceSpecificUI()
{
    if (!m_device) return;

    switch (m_device->getType()) 
    {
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

    // 摄像头设备：打开监控窗口（不切换状态）
    if (m_device->getType() == DeviceType::CAMERA)
    {
        qDebug() << "摄像头卡片点击开关，发出打开请求：" << m_device->getName();
        emit cameraOpenRequested(m_device->getId());
        return;  // 不执行后续的状态切换
    }

    // 其他设备：正常切换开关状态
    m_device->toggle();
    updateUI();

    emit deviceToggled(m_device->getId(), m_device->isOn());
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

void DeviceCard::onBindButtonClicked()
{
    if (!m_device) return;
    
    qDebug() << "点击绑定按钮，设备ID：" << m_device->getId();
    emit deviceBindRequested(m_device->getId());
}

void DeviceCard::onViewGaugeClicked()
{
    if (!m_device || m_device->getType() != DeviceType::TEMP_HUMIDITY) return;
    
    qDebug() << "点击查看仪表盘，设备：" << m_device->getName();
    
    // 创建对话框
    QDialog* gaugeDialog = new QDialog(this);
    gaugeDialog->setWindowTitle("温湿度仪表盘 - " + m_device->getName());
    gaugeDialog->resize(500, 300);
    
    // 创建布局
    QVBoxLayout* layout = new QVBoxLayout(gaugeDialog);
    
    // 创建仪表盘控件
    TempHumidityGauge* gauge = new TempHumidityGauge(gaugeDialog);
    layout->addWidget(gauge);
    
    // 设置当前温湿度值
    gauge->setTemperature(m_device->getTemperature());
    gauge->setHumidity(m_device->getHumidity());
    
    qDebug() << "显示温湿度：" << m_device->getTemperature() << "°C, " 
             << m_device->getHumidity() << "%";
    
    // 创建定时器，实时更新数据
    QTimer* updateTimer = new QTimer(gaugeDialog);
    connect(updateTimer, &QTimer::timeout, [this, gauge]() 
    {
        if (m_device) 
        {
            gauge->setTemperature(m_device->getTemperature());
            gauge->setHumidity(m_device->getHumidity());
            qDebug() << "仪表盘实时更新：" << m_device->getTemperature() << "°C, " 
                     << m_device->getHumidity() << "%";
        }
    });
    updateTimer->start(1000);  // 每1秒更新一次
    
    // 显示对话框（模态）
    gaugeDialog->exec();
    gaugeDialog->deleteLater();
}

void DeviceCard::paintEvent(QPaintEvent* event)
{
    // 支持样式表渲染
    QStyleOption opt;
    opt.initFrom(this); 
    QPainter p(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &p, this);
    
    QWidget::paintEvent(event);
}

void DeviceCard::mouseDoubleClickEvent(QMouseEvent* event)
{
    // 双击设备卡片时发出信号
    if (m_device) {
        qDebug() << "双击设备卡片:" << m_device->getName();
        emit deviceDoubleClicked(m_device->getId());
    }
    QWidget::mouseDoubleClickEvent(event);
}

