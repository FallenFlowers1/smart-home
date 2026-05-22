#pragma execution_character_set("utf-8")
#include "MainWidget.h"
#include "ui_MainWidget.h"
#include "TempHumidityChartDialog.h"  // 温湿度图表对话框
#include "ForgotPasswordWidget.h"  // 忘记密码窗口（复用于修改密码）
#include "FingerprintDialog.h"  // 指纹管理对话框
#include "FaceRecognitionDialog.h"  // 人脸识别管理对话框
#include "DeviceScanDialog.h"  // 设备扫描对话框
#include <QFile>
#include <QDebug>
#include <QStyle>
#include <QIcon>
#include <QInputDialog>
#include <QLineEdit>
#include <QTime>
#include <QTimer>
#include <QDateTime>
#include <QMessageBox>
#include <QRandomGenerator>  // 随机数生成器
#include <QStorageInfo>      // 存储设备信息
#include <QTextStream>       // 文本流（用于写CSV文件）
#include <QStringConverter>  // 字符串编码转换（Qt6）
#include <QDir>              // 目录操作
#include <QSettings>         // 用于保存设备绑定状态
#include <QCoreApplication> // 用于处理事件
#include <QGraphicsDropShadowEffect>  
#ifdef Q_OS_WIN
#include <windows.h>         // Windows API
#include <dbt.h>             // 设备广播消息（Device Broadcast）
#include <QByteArray>
#endif

MainWidget::MainWidget(const QString& username, const QString& userKey, const QString& password, const QJsonArray& roomsData, NetworkManager* networkManager, QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::MainWidgetClass)
    , m_currentPage(0)
    , m_currentRoom("卧室")

    , m_networkManager(networkManager)  // 使用传入的NetworkManager
    , m_currentUsername(username)     // 从登录界面接收用户名
    , m_currentUserKey(userKey)       // 从登录界面接收密钥
    , m_currentPassword(password)     //密码
    , m_tempHumidityTimer(nullptr)
    //    true  = 模拟数据（客户端自动生成随机温湿度）
    //    false = 服务器数据（接收服务器推送的真实温湿度）
    , m_useMockData(false)             //  修改这里：true=模拟数据，false=服务器数据
    , m_maxHistoryPoints(100)         // 最多保存100个历史数据点
    , m_autoExportEnabled(true)       // 启用U盘自动导出功能
    , m_currentRequest(REQUEST_NONE)
{
    ui->setupUi(this);

    setAttribute(Qt::WA_DeleteOnClose);
    
    // 设置窗口
    setFixedSize(400, 700);
    setWindowTitle(QString("智能家居 - %1").arg(username));  // 在标题显示用户名
    
    // 打印接收到的用户信息（调试用）
    qDebug() << "=== MainWidget 初始化 ===";
    qDebug() << "用户名：" << m_currentUsername;
    qDebug() << "密钥：" << m_currentUserKey;
    qDebug() << "密钥长度：" << m_currentUserKey.length();
    qDebug() << "密钥是否为空：" << (m_currentUserKey.isEmpty() ? "是" : "否");
    
    
    // 连接特定响应信号
    connect(m_networkManager, &NetworkManager::logoutResponse,
        this, &MainWidget::onLogoutResponse);
    connect(m_networkManager, &NetworkManager::cancelAccountResponse,
        this, &MainWidget::onCancelAccountResponse);
    connect(m_networkManager, &NetworkManager::addRoomResponse,
        this, &MainWidget::onAddRoomResponse);
    connect(m_networkManager, &NetworkManager::deleteRoomResponse,
        this, &MainWidget::onDeleteRoomResponse);
    connect(m_networkManager, &NetworkManager::addDeviceResponse,
        this, &MainWidget::onAddDeviceResponse);
    connect(m_networkManager, &NetworkManager::deleteDeviceResponse,
        this, &MainWidget::onDeleteDeviceResponse);
    connect(m_networkManager, &NetworkManager::deviceScanResponse,
        this, &MainWidget::onDeviceScanResponse);
    
    // 连接设备控制响应信号
    connect(m_networkManager, &NetworkManager::deviceControlResponse,
        this, &MainWidget::onDeviceControlResponse);
    connect(m_networkManager, &NetworkManager::fanSpeedControlResponse,
        this, &MainWidget::onFanSpeedControlResponse);
    
    // 连接设备状态更新信号
    bool connected = connect(m_networkManager, &NetworkManager::deviceStatusUpdate,
        this, &MainWidget::onDeviceStatusUpdate);
    qDebug() << "设备状态更新信号连接结果：" << (connected ? "成功" : "失败");

    // 连接基础网络信号
    connect(m_networkManager, &NetworkManager::connected,
        this, &MainWidget::onNetworkConnected);
    connect(m_networkManager, &NetworkManager::disconnected,
        this, &MainWidget::onNetworkDisconnected);
    connect(m_networkManager, &NetworkManager::errorOccurred,
        this, &MainWidget::onNetworkError);
    connect(m_networkManager, &NetworkManager::dataReceived,
        this, &MainWidget::onNetworkDataReceived);
    connect(m_networkManager, &NetworkManager::accountKickedOut,
        this, &MainWidget::onAccountKickedOut);

    // 设置对象名
    ui->navBar->setObjectName("navBar");
    ui->btnHome->setObjectName("btnHome");
    ui->btnProfile->setObjectName("btnProfile");
    ui->homePage->setObjectName("homeWidget");
    ui->profilePage->setObjectName("profileWidget");
    ui->btnUserLogout->setObjectName("btnUserLogout");
    ui->btnDeleteAccount->setObjectName("btnDeleteAccount");
    ui->btnUserManagement->setObjectName("btnUserManagement");
	// 将现有的房间按钮添加到列表
    m_roomButtons.append(ui->btnBathRoom);
	m_roomButtons.append(ui->btnBedroom);
    m_roomButtons.append(ui->btnKitchen);
    m_roomButtons.append(ui->btnLivingRoom);

    // 设置默认选中"家"按钮
    ui->btnHome->setProperty("selected", true);
    ui->btnProfile->setProperty("selected", false);
    
    // 设置默认显示第一页
    ui->stackedWidget->setCurrentIndex(0);
   
    // 初始化设备数据
    if (!roomsData.isEmpty()) {
        // 从服务器数据加载房间和设备
        qDebug() << "=== 从服务器数据加载房间和设备 ===";
        qDebug() << "服务器返回房间数量：" << roomsData.size();
        loadRoomsFromServer(roomsData);
    } else 
    {
        // 测试模式：创建默认模拟设备
        qDebug() << "=== 测试模式：创建默认模拟设备 ===";
        initializeDevices();  // 创建默认的测试设备
    }

    // 加载默认房间的设备（如果有房间）
    if (!m_roomDevices.isEmpty()) {
        m_currentRoom = m_roomDevices.firstKey();  // 使用第一个房间
        loadRoomDevices(m_currentRoom);
    }
    
	// 设置信号槽连接
    setupConnections();
    
	// 加载样式表
    loadStyleSheet();
    
    // 为"我的"页面按钮添加立体阴影效果
    setupProfileButtonShadows();
    
    // ========== 温湿度数据模式设置 ==========
    // m_useMockData 在构造函数初始化列表中设置：
    //   true  = 模拟数据模式（客户端自动生成随机温湿度数据）
    //   false = 服务器数据模式（接收服务器推送的真实温湿度数据）
    // 
    // 切换模式
    //   1. 找到构造函数初始化列表中的 m_useMockData(true)
    //   2. 改为 m_useMockData(false) 即可切换到服务器数据模式
    //   3. 重新编译运行
    // ========================================
    
    //  初始化温湿度模拟数据定时器
    if (m_useMockData) {
        m_tempHumidityTimer = new QTimer(this);
        connect(m_tempHumidityTimer, &QTimer::timeout, this, &MainWidget::updateMockTemperatureHumidity);
        m_tempHumidityTimer->start(3000);  // 每3秒更新一次温湿度数据
        qDebug() << "温湿度数据模式：模拟数据（每3秒自动生成）";
    } else {
        qDebug() << " 温湿度数据模式：服务器数据（等待服务器推送）";
    }
    
    //  初始化U盘检测功能
    m_previousDrives = getRemovableDrives();  // 记录当前已插入的U盘
    qDebug() << " U盘检测功能已启动，当前检测到" << m_previousDrives.size() << "个可移动磁盘";
    
    qDebug() << "MainWidget 初始化完成";
}

MainWidget::~MainWidget()
{
    qDebug() << "[MainWidget] 开始销毁";
    
    // 停止所有定时器
    if (m_tempHumidityTimer) {
        m_tempHumidityTimer->stop();
        delete m_tempHumidityTimer;
        m_tempHumidityTimer = nullptr;
    }
    
    // 断开所有网络信号连接（避免在析构时收到信号）
    if (m_networkManager) {
        disconnect(m_networkManager, nullptr, this, nullptr);
        // 跨线程安全地断开连接
        m_networkManager->disconnectFromServer();
    }
    
    delete ui;
    qDebug() << "[MainWidget] 销毁完成";
}

// ==================== 信号槽连接 ====================

void MainWidget::setupConnections()
{
    // 底部导航栏按钮
    connect(ui->btnHome, &QToolButton::clicked, this, &MainWidget::onHomeButtonClicked);
    connect(ui->btnProfile, &QToolButton::clicked, this, &MainWidget::onProfileButtonClicked);

    // 房间切换按钮
    connect(ui->btnBedroom, &QPushButton::clicked, this, &MainWidget::onRoomButtonClicked);
    connect(ui->btnKitchen, &QPushButton::clicked, this, &MainWidget::onRoomButtonClicked);
    connect(ui->btnBathRoom, &QPushButton::clicked, this, &MainWidget::onRoomButtonClicked);
    connect(ui->btnLivingRoom, &QPushButton::clicked, this, &MainWidget::onRoomButtonClicked);

    // 添加房间按钮
    connect(ui->btnAddRoom, &QToolButton::clicked, this, &MainWidget::onAddRoomButtonClicked);

    // 我的页面按钮连接 
    connect(ui->btnUserLogout, &QPushButton::clicked, this, &MainWidget::onUserLogoutClicked);
    connect(ui->btnDeleteAccount, &QPushButton::clicked, this, &MainWidget::onDeleteAccountClicked);
    connect(ui->btnUserManagement, &QPushButton::clicked, this, &MainWidget::onUserManagementClicked);
    connect(ui->btnFingerprintManagement, &QPushButton::clicked, this, &MainWidget::onFingerprintManagementClicked);
    connect(ui->btnFaceRecognitionManagement, &QPushButton::clicked, this, &MainWidget::onFaceRecognitionManagementClicked);  

    qDebug() << "信号槽连接完成";
}

// ==================== 导航栏按钮事件 ====================

void MainWidget::onHomeButtonClicked() 
{
    qDebug() << "切换到：家页面";
    ui->stackedWidget->setCurrentIndex(0);
}

void MainWidget::onProfileButtonClicked()
{
    qDebug() << "切换到：我的页面";
    ui->stackedWidget->setCurrentIndex(1);
}

// ==================== 样式表加载 ====================

void MainWidget::loadStyleSheet() 
{
    QFile file(":/MainWidget/main_style.qss");
    if (file.open(QFile::ReadOnly))
    {
        setStyleSheet(QLatin1String(file.readAll()));
        file.close();
        qDebug() << "样式表加载成功";
    }
    else 
    {
        qDebug() << "样式表加载失败";
    }
}

void MainWidget::setupProfileButtonShadows()
{
    // 为"我的"页面的按钮添加立体阴影效果
    QList<QPushButton*> profileButtons = {
        ui->btnUserManagement,
        ui->btnDeleteAccount,
        ui->btnUserLogout,
        ui->btnFingerprintManagement,
        ui->btnFaceRecognitionManagement
    };
    
    for (QPushButton* btn : profileButtons) {
        if (btn) {
            // 创建阴影效果
            QGraphicsDropShadowEffect* shadow = new QGraphicsDropShadowEffect(btn);
            shadow->setBlurRadius(12);                      // 阴影模糊半径
            shadow->setColor(QColor(0, 0, 0, 60));         // 黑色半透明阴影
            shadow->setOffset(0, 3);                        // 阴影向下偏移3px
            btn->setGraphicsEffect(shadow);
        }
    }
    
    qDebug() << " 我的页面按钮立体阴影效果已设置";
}

void MainWidget::initializeDevices()
{

    qDebug() << "初始化设备数据...";

    // ========== 创建卧室设备 ==========
    QList<Device*> bedroomDevices;

    // 卧室灯光
    Device* bedroomLight = new Device();
    bedroomLight->setId("bedroom_light_1");
    bedroomLight->setName("卧室灯光");
    bedroomLight->setType(DeviceType::LIGHT);
    bedroomLight->setRoomId("卧室");
    bedroomLight->setStatus(DeviceStatus::ONLINE);
    bedroomLight->setIsOn(true);
    bedroomDevices.append(bedroomLight);

    // 风扇
    Device* bedroomFan = new Device();
    bedroomFan->setId("bedroom_fan_1");
    bedroomFan->setName("风扇");
    bedroomFan->setType(DeviceType::FAN);
    bedroomFan->setRoomId("卧室");
    bedroomFan->setStatus(DeviceStatus::ONLINE);
    bedroomFan->setIsOn(false);
    bedroomFan->setFanSpeed(1);
    bedroomDevices.append(bedroomFan);

    // 空调
    Device* bedroomAC2 = new Device();
    bedroomAC2->setId("living_ac_2");
    bedroomAC2->setName("格力空调");
    bedroomAC2->setType(DeviceType::AIR_CONDITIONER);
    bedroomAC2->setRoomId("卧室");
    bedroomAC2->setStatus(DeviceStatus::ONLINE);
    bedroomAC2->setIsOn(false);
    bedroomDevices.append(bedroomAC2);

    //  温湿度传感器（新添加）
    Device* bedroomTempHum = new Device();
    bedroomTempHum->setId("bedroom_temp_hum_1");        // 设备唯一ID
    bedroomTempHum->setName("卧室温湿度传感器");         // 设备名称
    bedroomTempHum->setType(DeviceType::TEMP_HUMIDITY); // 设备类型
    bedroomTempHum->setRoomId("卧室");                  // 所属房间
    bedroomTempHum->setStatus(DeviceStatus::ONLINE);    // 在线状态
    bedroomTempHum->setIsOn(true);                      // 传感器默认开启
    bedroomTempHum->setTemperature(22.5);               // 初始温度：22.5°C
    bedroomTempHum->setHumidity(55.0);                  // 初始湿度：55%
    bedroomDevices.append(bedroomTempHum);              // 添加到卧室设备列表

    m_roomDevices["卧室"] = bedroomDevices;

    // ========== 创建厨房设备 ==========
    QList<Device*> kitchenDevices;

    // 厨房灯光
    Device* kitchenLight = new Device();
    kitchenLight->setId("kitchen_light_1");
    kitchenLight->setName("厨房灯光");
    kitchenLight->setType(DeviceType::LIGHT);
    kitchenLight->setRoomId("厨房");
    kitchenLight->setStatus(DeviceStatus::ONLINE);
    kitchenLight->setIsOn(false);
    kitchenDevices.append(kitchenLight);

    // 排气扇
    Device* kitchenFan = new Device();
    kitchenFan->setId("bedroom_fan_1");
    kitchenFan->setName("排气扇");
    kitchenFan->setType(DeviceType::FAN);
    kitchenFan->setRoomId("厨房");
    kitchenFan->setStatus(DeviceStatus::ONLINE);
    kitchenFan->setIsOn(false);
    kitchenFan->setFanSpeed(1);
    kitchenDevices.append(kitchenFan);

    m_roomDevices["厨房"] = kitchenDevices;

    // ========== 创建卫生间设备 ==========
    QList<Device*> bathroomDevices;

    // 卫生间灯光
    Device* bathroomLight = new Device();
    bathroomLight->setId("bathroom_light_1");
    bathroomLight->setName("卫生间灯光");
    bathroomLight->setType(DeviceType::LIGHT);
    bathroomLight->setRoomId("卫生间");
    bathroomLight->setStatus(DeviceStatus::ONLINE);
    bathroomLight->setIsOn(false);
    bathroomDevices.append(bathroomLight);

    m_roomDevices["卫生间"] = bathroomDevices;

    // ========== 创建客厅设备 ==========
    QList<Device*> livingRoomDevices;

    // 客厅主灯
    Device* livingLight = new Device();
    livingLight->setId("living_light_1");
    livingLight->setName("客厅主灯");
    livingLight->setType(DeviceType::LIGHT);
    livingLight->setRoomId("客厅");
    livingLight->setStatus(DeviceStatus::ONLINE);
    livingLight->setIsOn(true);
    livingRoomDevices.append(livingLight);

    // 空调
    Device* livingAC = new Device();
    livingAC->setId("living_ac_1");
    livingAC->setName("空调");
    livingAC->setType(DeviceType::AIR_CONDITIONER);
    livingAC->setRoomId("客厅");
    livingAC->setStatus(DeviceStatus::ONLINE);
    livingAC->setIsOn(false);
    livingRoomDevices.append(livingAC);

    // 监控摄像头
    Device* livingCamera = new Device();
    livingCamera->setId("living_camera_1");
    livingCamera->setName("监控摄像头");
    livingCamera->setType(DeviceType::CAMERA);
    livingCamera->setRoomId("客厅");
    livingCamera->setStatus(DeviceStatus::ONLINE);
    livingCamera->setIsOn(true);
    livingRoomDevices.append(livingCamera);

    m_roomDevices["客厅"] = livingRoomDevices;

    qDebug() << "设备数据初始化完成，共" << m_roomDevices.size() << "个房间";
}

void MainWidget::loadRoomDevices(const QString& roomName)
{
        qDebug() << "加载房间设备：" << roomName;

        // 清空之前的设备卡片
        clearDeviceCards();

        // 获取网格布局
        QGridLayout* gridLayout = qobject_cast<QGridLayout*>(ui->scrollAreaWidgetContents->layout());
        if (!gridLayout) 
        {
            qDebug() << "错误：无法获取网格布局";
            return;
        }

        // 获取该房间的设备列表
        QList<Device*> devices = m_roomDevices.value(roomName);

    if (devices.isEmpty())
    {
        // 没有设备，显示扫描按钮和添加设备按钮
        QPushButton* scanButton = createScanDeviceButton();
        gridLayout->addWidget(scanButton, 0, 0, Qt::AlignTop);
        
        QPushButton* addButton = createAddDeviceButton();
        gridLayout->addWidget(addButton, 0, 1, Qt::AlignTop);
        
        qDebug() << "房间" << roomName << "没有设备，显示扫描和添加按钮";
        return;
    }

        // 添加设备卡片到网格布局（2列布局）
        int row = 0;
        int col = 0;
		for (Device* device : devices)  // 遍历设备列表  元素类型 + 元素名称 ： 容器
        {
            DeviceCard* card = new DeviceCard(device, this);
            
            // 设置绑定功能可见性（测试模式下自动绑定，不显示绑定按钮）
            card->setBindFunctionVisible(!m_useMockData);

            // 连接设备卡片的信号到主窗口
            connect(card, &DeviceCard::deviceToggled, this, &MainWidget::onDeviceToggled);
            connect(card, &DeviceCard::fanSpeedChanged, this, &MainWidget::onFanSpeedChanged);
            connect(card, &DeviceCard::deviceRemoved, this, &MainWidget::onDeviceRemoved);
            connect(card, &DeviceCard::deviceDoubleClicked, this, &MainWidget::onDeviceDoubleClicked);
            connect(card, &DeviceCard::deviceBindRequested, this, &MainWidget::onDeviceBindRequested);
            
            // 连接摄像头打开请求信号（点击摄像头开关按钮时）
            connect(card, &DeviceCard::cameraOpenRequested, this, &MainWidget::onDeviceDoubleClicked);

            // 添加到布局，设置顶部对齐，防止拉伸
            gridLayout->addWidget(card, row, col, Qt::AlignTop);
			m_deviceCards.append(card);  // 记录当前显示的设备卡片

            // 计算下一个位置
            col++;
            if (col >= 2) 
            {  // 每行2个设备卡片
                col = 0;
                row++;
            }
        }

        // 添加"扫描设备"按钮
        QPushButton* scanButton = createScanDeviceButton();
        gridLayout->addWidget(scanButton, row, col, Qt::AlignTop);
        
        // 移动到下一列
        col++;
        if (col >= 2) {
            col = 0;
            row++;
        }
        
        // 添加"添加设备"按钮
        QPushButton* addButton = createAddDeviceButton();
        gridLayout->addWidget(addButton, row, col, Qt::AlignTop);
        
       
        qDebug() << "已加载" << devices.size() << "个设备";
}

void MainWidget::clearDeviceCards()
{
    qDebug() << "=== 开始清空设备卡片，当前数量：" << m_deviceCards.size() << " ===";
    
    // 第一步：断开卡片与设备的连接，防止访问已删除的设备对象
    for (DeviceCard* card : m_deviceCards) {
        if (card) {
            card->disconnectDevice();  
            card->blockSignals(true);
            disconnect(card, nullptr, nullptr, nullptr);
        }
    }
    
    
    m_deviceCards.clear();
    qDebug() << "已清空设备卡片列表";
    

    QGridLayout* gridLayout = qobject_cast<QGridLayout*>(ui->scrollAreaWidgetContents->layout());
    if (gridLayout) {
        QLayoutItem* item;
        while ((item = gridLayout->takeAt(0)) != nullptr) {
            if (item->widget()) {
                QWidget* widget = item->widget();
                
                // 关键修复：禁用可访问性，防止 Qt 内部断言失败
                widget->setAccessibleName("");
                widget->setAccessibleDescription("");
                widget->setAttribute(Qt::WA_DeleteOnClose, false);
                
                // 阻止信号和事件
                widget->blockSignals(true);
                widget->setEnabled(false);
                widget->hide();
                
                // 从父对象中移除
                widget->setParent(nullptr);
                
                // 使用 deleteLater 而不是直接 delete，避免可访问性错误
                widget->deleteLater();
            }
            delete item;
        }
    }
    
    qDebug() << "=== 设备卡片清空完成 ===";
}



// ==================== 设备事件处理（接收来自DeviceCard的信号） ====================

void MainWidget::onDeviceToggled(const QString& deviceId, bool isOn)
{
    qDebug() << "=== 设备开关控制 ===";
    qDebug() << "设备ID:" << deviceId;
    qDebug() << "目标状态:" << (isOn ? "开启" : "关闭");
    
    // 1. 查找设备对象
    Device* device = findDeviceById(deviceId);
    if (!device) {
        qWarning() << "未找到设备:" << deviceId;
        return;
    }
    
    // 2. 保存原状态
    PendingDeviceOperation operation;
    operation.deviceId = deviceId;
    operation.oldState = device->isOn();  // 保存当前的开关状态
    operation.oldSpeed = device->getFanSpeed();  // 保存风扇速度
    m_pendingOperations[deviceId] = operation;
    
    qDebug() << "保存原状态 - 开关:" << operation.oldState;
    
    device->setIsOn(isOn);
    qDebug() << "设备状态已更新";
    
    // 4. 发送网络请求到服务器
    m_networkManager->requestDeviceControl(m_currentUserKey, deviceId, isOn);
    qDebug() << "已发送控制请求到服务器";
}

void MainWidget::onFanSpeedChanged(const QString& deviceId, int speed)
{
    qDebug() << "=== 风扇速度控制 ===";
    qDebug() << "设备ID:" << deviceId;
    qDebug() << "目标速度:" << speed;
    
    // 1. 查找设备对象
    Device* device = findDeviceById(deviceId);
    if (!device) {
        qWarning() << "未找到设备:" << deviceId;
        return;
    }
    
    // 2. 检查是否是风扇类型
    if (device->getType() != DeviceType::FAN) {
        qWarning() << "设备不是风扇类型:" << deviceId;
        return;
    }
    
    // 3. 保存原状态（用于失败时恢复）
    PendingDeviceOperation operation;
    operation.deviceId = deviceId;
    operation.oldState = device->isOn();
    operation.oldSpeed = device->getFanSpeed();  // 保存当前风扇速度
    m_pendingOperations[deviceId] = operation;
    
    qDebug() << "保存原状态 - 速度:" << operation.oldSpeed;
    
    device->setFanSpeed(speed);
    // 如果速度为0，设备关闭 否则打开
    device->setIsOn(speed > 0);
    qDebug() << "设备状态已更新";
    
    // 5. 发送网络请求到服务器
    m_networkManager->requestFanSpeedControl(m_currentUserKey, deviceId, speed);
    qDebug() << "已发送风扇速度控制请求到服务器";
}

void MainWidget::onDeviceRemoved(const QString& deviceId)
{
    qDebug() << "设备移除请求:" << deviceId;
    
    // 查找设备信息用于确认对话框
    Device* device = nullptr;
    for (auto it = m_roomDevices.begin(); it != m_roomDevices.end(); ++it) {
        for (Device* dev : it.value()) {
            if (dev->getId() == deviceId) {
                device = dev;
                break;
            }
        }
        if (device) break;
    }
    
    if (!device) {
        qWarning() << "未找到要移除的设备:" << deviceId;
        return;
    }
    
    // 弹出确认对话框
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "确认删除",
        QString("确定要删除设备 \"%1\" 吗？").arg(device->getName()),
        QMessageBox::Yes | QMessageBox::No
    );
    
    if (reply != QMessageBox::Yes) {
        return;
    }
    
    // 保存设备ID
    m_tempDeviceId = deviceId;
    
    // 设置请求类型
    m_currentRequest = REQUEST_DELETE_DEVICE;
    
    qDebug() << "准备删除设备：" << deviceId;
    
    //  直接发送请求（长连接已建立）
    m_networkManager->requestDeleteDevice(m_currentUserKey, m_tempDeviceId);
}

// 处理设备绑定请求
void MainWidget::onDeviceBindRequested(const QString& deviceId)
{
    qDebug() << "=== 设备绑定请求：" << deviceId << " ===";
    
    // 查找设备信息
    Device* device = nullptr;
    for (auto it = m_roomDevices.begin(); it != m_roomDevices.end(); ++it) {
        for (Device* dev : it.value()) {
            if (dev->getId() == deviceId) {
                device = dev;
                break;
            }
        }
        if (device) break;
    }
    
    if (!device) {
        qWarning() << "未找到要绑定的设备：" << deviceId;
        return;
    }
    
    // 转换设备类型为字符串
    QString typeStr;
    QString typeName; // 中文显示名
    switch (device->getType()) {
    case DeviceType::LIGHT:
        typeStr = "LIGHT";
        typeName = "灯";
        break;
    case DeviceType::FAN:
        typeStr = "FAN";
        typeName = "风扇";
        break;
    case DeviceType::CAMERA:
        typeStr = "CAMERA";
        typeName = "摄像头";
        break;
    case DeviceType::AIR_CONDITIONER:
        typeStr = "AIR_CONDITIONER";
        typeName = "空调";
        break;
    case DeviceType::TEMP_HUMIDITY:
        typeStr = "TEMP_HUMIDITY";
        typeName = "温湿度传感器";
        break;
    default:
        typeStr = "UNKNOWN";
        typeName = "未知设备";
        break;
    }
    
    // 弹出对话框，让用户输入设备名称
    bool ok;
    QString defaultName = device->getName().isEmpty() 
                         ? QString("%1_%2").arg(typeName).arg(QTime::currentTime().toString("HHmmss"))
                         : device->getName();
    
    QString deviceName = QInputDialog::getText(
        this,
        "绑定设备",
        QString("请为设备设置名称：\n\n设备ID: %1\n设备类型: %2\n房间: %3")
            .arg(deviceId)
            .arg(typeName)
            .arg(device->getRoomId()),
        QLineEdit::Normal,
        defaultName,  // 默认名称
        &ok
    );
    
    // 用户取消输入
    if (!ok || deviceName.trimmed().isEmpty()) {
        qDebug() << "用户取消绑定设备";
        return;
    }
    
    // 保存设备信息（用于发送绑定请求）
    m_tempBindDeviceId = deviceId;
    m_tempDeviceId = deviceId;
    m_tempDeviceName = deviceName.trimmed();  // 使用用户输入的名称
    m_tempDeviceRoom = device->getRoomId();
    m_tempDeviceType = typeStr;
    
    // 更新本地设备名称（立即在界面显示）
    device->setName(deviceName.trimmed());
    
    // 查找对应的设备卡片并立即更新UI
    for (DeviceCard* card : m_deviceCards) {
        if (card->getDevice() && card->getDevice()->getId() == deviceId) {
            card->updateUI();  // 立即更新卡片上的名称显示
            qDebug() << "已更新设备卡片名称显示：" << deviceName.trimmed();
            break;
        }
    }
    
    // 设置请求类型
    m_currentRequest = REQUEST_BIND_DEVICE;
    
    qDebug() << "==============================================";
    qDebug() << "准备绑定设备（使用添加设备格式）";
    qDebug() << "设备名：" << m_tempDeviceName;  // 显示用户输入的名称
    qDebug() << "设备ID：" << deviceId;
    qDebug() << "设备类型：" << typeStr;
    qDebug() << "房间：" << m_tempDeviceRoom;
    qDebug() << "Token：" << m_currentUserKey;
    qDebug() << "==============================================";
    
    //  长连接模式：无需重复连接，直接发送请求即可
}

void MainWidget::onAddRoomButtonClicked()
{
    qDebug() << "点击房间管理按钮";
    
    // 第一步：弹出选择对话框，选择添加或删除房间
    QStringList options;
    options << "添加房间" << "删除房间";
    
    bool ok;
    QString selectedOption = QInputDialog::getItem
    (
        this,
        "房间管理",
        "请选择操作：",
        options,
        0,
        false,
        &ok
    );
    
    if (!ok || selectedOption.isEmpty())
    {
        return;
    }
    
    // 根据用户选择执行对应操作
    if (selectedOption == "添加房间")
    {
        // 第二步：输入房间名称
        QString roomName = QInputDialog::getText
        (
            this,
            "添加房间",
            "请输入房间名称：",
            QLineEdit::Normal,
            "",
            &ok
        );
        
        if (!ok || roomName.isEmpty())
        {
            return;
        }
        
        // 检查房间是否已存在
        if (m_roomDevices.contains(roomName))
        {
            QMessageBox::warning(this, "提示", "该房间已存在！");
            return;
        }
        
        // 第三步：输入房间类型
        QString roomType = QInputDialog::getText
        (
            this,
            "添加房间",
            "请输入房间类型：",
            QLineEdit::Normal,
            "",
            &ok
        );
        
        if (!ok || roomType.isEmpty())
        {
            return;
        }
        
        // 保存临时信息
        m_tempRoomName = roomName;
        m_tempRoomType = roomType;
        
        // 设置请求类型
        m_currentRequest = REQUEST_ADD_ROOM;
        
        qDebug() << "准备添加房间：" << roomName << "类型：" << roomType;
        
        // 直接发送请求（长连接已建立）
        m_networkManager->requestAddRoom(m_currentUserKey, m_tempRoomName, m_tempRoomType);
    }
    else if (selectedOption == "删除房间")
    {
        // 获取当前所有房间列表（排除默认房间）
        QStringList roomList;
        for (auto it = m_roomDevices.begin(); it != m_roomDevices.end(); ++it)
        {
            roomList.append(it.key());
        }
        
        if (roomList.isEmpty())
        {
            QMessageBox::information(this, "提示", "暂无可删除的房间！");
            return;
        }
        
        // 让用户选择要删除的房间
        QString roomToDelete = QInputDialog::getItem
        (
            this,
            "删除房间",
            "请选择要删除的房间：",
            roomList,
            0,
            false,
            &ok
        );
        
        if (!ok || roomToDelete.isEmpty())
        {
            return;
        }
        
        // 二次确认
        QMessageBox::StandardButton reply = QMessageBox::warning
        (
            this,
            "确认删除",
            QString("确定要删除房间 \"%1\" 吗？\n该房间的所有设备也将被删除！").arg(roomToDelete),
            QMessageBox::Yes | QMessageBox::No
        );
        
        if (reply != QMessageBox::Yes)
        {
            return;
        }
        
        // 保存临时信息
        m_tempRoomName = roomToDelete;
        
        // 设置请求类型
        m_currentRequest = REQUEST_DELETE_ROOM;
        
        qDebug() << "准备删除房间：" << roomToDelete;
        
        //  直接发送请求（长连接已建立）
        m_networkManager->requestDeleteRoom(m_currentUserKey, m_tempRoomName);
    }
}

void MainWidget::onDeleteAccountClicked()
{
    qDebug() << "用户点击注销账号";
    
    // 第一步：验证密码
    bool ok;
    QString inputPassword = QInputDialog::getText(
        this,
        "身份验证",
        "请输入您的登录密码以继续：",
        QLineEdit::Password,  // 密码模式，输入时显示为 ****
        "",
        &ok
    );
    
    if (!ok || inputPassword.isEmpty()) {
        QMessageBox::information(this, "提示", "已取消注销操作");
        return;
    }
    

    QByteArray password = inputPassword.toUtf8();

    QByteArray base64data = password.toBase64();

    QString base64pass = QString(base64data);
    // 保存用户输入的密码（用于发送给服务端验证）
    m_tempInputPassword = base64pass;
    qDebug() << "已保存用户输入的密码，将发送给服务端验证";
    
    // 第二步：第一次确认
    QMessageBox::StandardButton reply1 = QMessageBox::warning
    (
        this,
        "注销账号",
        "注销账号将删除您的所有数据，此操作不可恢复！\n确定要继续吗？",
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply1 == QMessageBox::No)
    {
        return;
    }

    // 第三步：最后确认
    QMessageBox::StandardButton reply2 = QMessageBox::critical
    (
        this,
        "最后确认",
        "这是最后一次确认！\n注销后将无法恢复，确定要注销账号吗？",
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply2 == QMessageBox::Yes)
    {
        qDebug() << "用户确认注销账号，开始网络请求";
        
        // 设置当前请求类型
        m_currentRequest = REQUEST_CANCEL_ACCOUNT;
        
        // 直接发送请求（长连接已建立）
        m_networkManager->requestCancelAccount(m_currentUsername, m_currentUserKey, m_tempInputPassword);
    }
}

void MainWidget::onUserManagementClicked()
{
    qDebug() << "用户点击用户管理";
   
    // 直接调用修改密码功能
    onChangePasswordClicked();
}

// 修改密码功能
void MainWidget::onChangePasswordClicked()
{
    qDebug() << "用户点击修改密码";
    
    // 复用忘记密码界面，以修改密码模式打开
    ForgotPasswordWidget* changePasswordWidget = new ForgotPasswordWidget(
        ForgotPasswordWidget::MODE_CHANGE_PASSWORD,  // 修改密码模式
        m_currentUsername,  // 当前用户邮箱
        nullptr  // 独立窗口，不覆盖主界面
    );
    
    // 设置为独立的顶层窗口
    changePasswordWidget->setWindowFlags(Qt::Window);
    changePasswordWidget->setAttribute(Qt::WA_DeleteOnClose);  // 关闭时自动删除
    
    // 修改密码成功后不需要做额外处理，直接关闭窗口即可
    // 用户保持在主界面
    
    changePasswordWidget->show();
    
    qDebug() << "打开修改密码界面（独立窗口），邮箱：" << m_currentUsername;
}

// 指纹管理功能
void MainWidget::onFingerprintManagementClicked()
{
    qDebug() << "用户点击指纹管理";
    
    // 创建指纹管理对话框
    FingerprintDialog* fingerprintDialog = new FingerprintDialog(this);
    
    // 阻塞主窗口，直到指纹管理对话框关闭
    fingerprintDialog->exec();
    
    // 对话框关闭后自动删除
    delete fingerprintDialog;
    
    qDebug() << "指纹管理对话框已关闭";
}

// 人脸识别管理功能
void MainWidget::onFaceRecognitionManagementClicked()
{
    qDebug() << "用户点击人脸识别管理";
    
    // 创建人脸识别管理对话框
    FaceRecognitionDialog* faceDialog = new FaceRecognitionDialog(this);
    
    // 设置用户Token
    faceDialog->setUserToken(m_currentUserKey);
    
    // 阻塞主窗口，直到人脸识别对话框关闭
    faceDialog->exec();
    
  
    faceDialog->deleteLater();
    
    qDebug() << "人脸识别管理对话框已关闭";
}


void MainWidget::onRoomButtonClicked()
{
    // 获取发送信号的按钮
    QPushButton* button = qobject_cast<QPushButton*>(sender());
    if (!button) return;

    // 获取按钮文本作为房间名
    QString roomName = button->text();

    if (roomName != m_currentRoom) {
        qDebug() << "切换房间：" << m_currentRoom << " -> " << roomName;
        m_currentRoom = roomName;
        loadRoomDevices(roomName);
    }
}

// ==================== 添加设备功能 ====================

QPushButton* MainWidget::createAddDeviceButton()
{
    QPushButton* addButton = new QPushButton(this);
    addButton->setText("+ 添加设备");
    addButton->setFixedSize(160, 200);  // 与设备卡片相同大小
    
    // 设置透明渐变样式 - 适配新的背景
    addButton->setStyleSheet(
        "QPushButton {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:1, "
        "               stop:0 rgba(255, 107, 107, 0.8),"      // 珊瑚红
        "               stop:0.5 rgba(255, 154, 158, 0.8),"    // 粉红
        "               stop:1 rgba(250, 177, 160, 0.8));"     // 桃橙
        "   border: 2px solid rgba(255, 255, 255, 0.5);"       // 白色边框
        "   border-radius: 16px;"                              // 圆角
        "   color: white;"
        "   font-size: 16px;"
        "   font-weight: 700;"                                 // 更粗字体
        "   text-shadow: 0 1px 3px rgba(0,0,0,0.3);"         // 文字阴影
        "}"
        "QPushButton:hover {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:1, "
        "               stop:0 rgba(255, 61, 87, 0.9),"        // 更鲜艳的红
        "               stop:0.5 rgba(255, 121, 198, 0.9),"    // 亮粉
        "               stop:1 rgba(247, 159, 31, 0.9));"      // 橙黄
        "   border: 2px solid rgba(255, 255, 255, 0.8);"
        "   transform: scale(1.05);"                           // 悬停放大
        "}"
        "QPushButton:pressed {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:1, "
        "               stop:0 rgba(231, 76, 60, 1.0),"        // 深红
        "               stop:0.5 rgba(192, 57, 43, 1.0),"      // 深红
        "               stop:1 rgba(230, 126, 34, 1.0));"      // 深橙
        "   border: 2px solid white;"
        "   transform: scale(0.95);"                           // 按下缩小
        "}"
    );
    
    // 连接点击信号
    connect(addButton, &QPushButton::clicked, this, &MainWidget::onAddDeviceButtonClicked);
    
    return addButton;
}

// 创建扫描设备按钮
QPushButton* MainWidget::createScanDeviceButton()
{
    QPushButton* scanButton = new QPushButton(this);
    scanButton->setText("🔍 扫描设备");
    scanButton->setFixedSize(160, 200);  // 与设备卡片相同大小
    
    // 设置蓝绿色渐变样式
    scanButton->setStyleSheet(
        "QPushButton {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:1, "
        "               stop:0 rgba(72, 219, 251, 0.8),"       // 天蓝色
        "               stop:0.5 rgba(101, 198, 247, 0.8),"    // 淡蓝色
        "               stop:1 rgba(118, 184, 244, 0.8));"     // 深蓝色
        "   border: 2px solid rgba(255, 255, 255, 0.5);"
        "   border-radius: 16px;"
        "   color: white;"
        "   font-size: 16px;"
        "   font-weight: 700;"
        "   text-shadow: 0 1px 3px rgba(0,0,0,0.3);"
        "}"
        "QPushButton:hover {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:1, "
        "               stop:0 rgba(52, 211, 253, 0.9),"        // 更亮的蓝
        "               stop:0.5 rgba(79, 195, 247, 0.9),"
        "               stop:1 rgba(94, 175, 239, 0.9));"
        "   border: 2px solid rgba(255, 255, 255, 0.8);"
        "}"
        "QPushButton:pressed {"
        "   background: qlineargradient(x1:0, y1:0, x2:1, y2:1, "
        "               stop:0 rgba(41, 128, 185, 1.0),"        // 深蓝
        "               stop:0.5 rgba(52, 152, 219, 1.0),"
        "               stop:1 rgba(46, 134, 193, 1.0));"
        "   border: 2px solid white;"
        "}"
    );
    
    // 连接点击信号
    connect(scanButton, &QPushButton::clicked, this, &MainWidget::onScanDeviceButtonClicked);
    
    return scanButton;
}

void MainWidget::onAddDeviceButtonClicked()
{
    qDebug() << "点击添加设备按钮，当前房间：" << m_currentRoom;
    
    // 弹出设备类型选择对话框
    QStringList deviceTypes;
    deviceTypes << "智能灯泡" << "智能风扇" << "摄像头" << "空调" << "温湿度传感器";
    
    bool ok;
    QString selectedType = QInputDialog::getItem(
        this,
        "选择设备类型",
        "请选择要添加的设备类型：",
        deviceTypes,
        0,
        false,
        &ok
    );
    
    if (!ok || selectedType.isEmpty()) {
        return;  // 用户取消了选择
    }
    
    // 输入设备名称
    QString deviceName = QInputDialog::getText(
        this,
        "输入设备名称",
        QString("请为新的%1输入名称：").arg(selectedType),
        QLineEdit::Normal,
        QString("%1_%2").arg(selectedType).arg(QTime::currentTime().toString("hhmmss")),
        &ok
    );
    
    if (!ok || deviceName.isEmpty()) {
        return;  // 用户取消了输入
    }
    
    //发送给服务器的字符串类型
    QString deviceTypeStr;
    if (selectedType == "智能灯泡") deviceTypeStr = "LIGHT";
    else if (selectedType == "智能风扇") deviceTypeStr = "FAN";
    else if (selectedType == "摄像头") deviceTypeStr = "CAMERA";
    else if (selectedType == "空调") deviceTypeStr = "AIR_CONDITIONER";
    else if (selectedType == "温湿度传感器") deviceTypeStr = "TEMP_HUMIDITY";
    
    // 生成临时设备ID（后续由服务器分配正式ID）
    QString tempDeviceId = QString("device_%1_%2").arg(m_currentRoom).arg(QDateTime::currentMSecsSinceEpoch());
    
    // 保存临时信息
    m_tempDeviceId = tempDeviceId;
    m_tempDeviceName = deviceName;
    m_tempDeviceType = deviceTypeStr;
    m_tempDeviceRoom = m_currentRoom;
    
    // 设置请求类型
    m_currentRequest = REQUEST_ADD_DEVICE;
    
    qDebug() << "准备添加设备：" << deviceName << "类型：" << deviceTypeStr << "房间：" << m_currentRoom;
    
    // 直接发送请求（长连接已建立）
    m_networkManager->requestAddDevice(m_currentUserKey, m_tempDeviceRoom, 
                                      m_tempDeviceId, m_tempDeviceName, m_tempDeviceType);
}

// 扫描设备按钮点击处理
void MainWidget::onScanDeviceButtonClicked()
{
    qDebug() << "=== 点击扫描设备按钮，当前房间：" << m_currentRoom << " ===";
    qDebug() << "当前用户密钥：" << m_currentUserKey;
    qDebug() << "密钥长度：" << m_currentUserKey.length();
    qDebug() << "密钥是否为空：" << (m_currentUserKey.isEmpty() ? "是" : "否");
    
    // 设置请求类型为设备扫描
    m_currentRequest = REQUEST_DEVICE_SCAN;
    
    // 如果已连接，直接发送扫描请求
    if (m_networkManager->isConnected()) {
        qDebug() << "网络已连接，直接发送扫描请求";
        qDebug() << "准备发送的 Token：" << m_currentUserKey;
        m_networkManager->requestDeviceScan(m_currentUserKey);
    } else {
        //  长连接模式：如果未连接，使用配置文件连接
        qDebug() << "网络未连接，从配置文件连接服务器";
        m_networkManager->connectToServer();
    }
}

void MainWidget::addDevice(const QString& roomName, const QString& deviceName, DeviceType deviceType)
{
    qDebug() << "添加设备到房间：" << roomName << "设备名：" << deviceName;
    
    // 生成唯一ID
    QString deviceId = QString("device_%1_%2").arg(roomName).arg(QDateTime::currentMSecsSinceEpoch());
    
    // 创建新设备 - 使用默认构造函数，然后设置属性
    Device* newDevice = new Device();
    newDevice->setId(deviceId);
    newDevice->setName(deviceName);
    newDevice->setType(deviceType);
    newDevice->setRoomId(roomName);
    newDevice->setStatus(DeviceStatus::ONLINE);  // 新设备默认在线
    newDevice->setIsOn(false);  // 新设备默认关闭
    
    // 根据设备类型设置特定属性
    switch (deviceType) {
    case DeviceType::TEMP_HUMIDITY:
        newDevice->setTemperature(22.5);  // 默认室温
        newDevice->setHumidity(45.0);     // 默认湿度
        break;
    case DeviceType::FAN:
        newDevice->setFanSpeed(0);        // 风扇默认停止
        break;
    default:
        break;
    }
    
    // 添加到数据结构
    if (!m_roomDevices.contains(roomName)) {
        m_roomDevices[roomName] = QList<Device*>();
    }
    m_roomDevices[roomName].append(newDevice);
    
    // 重新加载当前房间（会自动显示新设备）
    if (roomName == m_currentRoom) {
        loadRoomDevices(roomName);
    }
    
    qDebug() << "设备添加成功！";
}

/*===用户点击退出请求===*/
void MainWidget::onUserLogoutClicked()
{
    qDebug() << "用户点击退出";

    // 弹出确认对话框
    QMessageBox::StandardButton reply = QMessageBox::question
    (
        this,
        "退出登录",
        "确定要退出当前账号吗？",
        QMessageBox::Yes | QMessageBox::No
    );

    if (reply == QMessageBox::Yes) 
    {
        qDebug() << "=== 用户确认退出，开始网络请求 ===";

        //  设置当前请求类型
        m_currentRequest = REQUEST_LOGOUT;

        //  直接发送请求（长连接已建立）
        m_networkManager->requestLogout(m_currentUsername, m_currentUserKey);
    }
}


/*====网络响应处理槽函数===      `   */
// 网络连接成功
void MainWidget::onNetworkConnected()
{
    qDebug() << "=== MainWidget: 网络连接成功 ===";

    // 根据当前请求类型发送对应的请求
    switch (m_currentRequest) {
    case REQUEST_LOGOUT:
        qDebug() << "发送退出登录请求";
        m_networkManager->requestLogout(m_currentUsername, m_currentUserKey);
        break;

    case REQUEST_CANCEL_ACCOUNT:
        qDebug() << "发送注销账号请求（使用用户输入的密码）";
        // 使用用户输入的密码，由服务端验证
        m_networkManager->requestCancelAccount(m_currentUsername, m_currentUserKey, m_tempInputPassword);
        break;

    case REQUEST_ADD_ROOM:
        qDebug() << "发送添加房间请求";
        m_networkManager->requestAddRoom(m_currentUserKey, m_tempRoomName, m_tempRoomType);
        break;
        
    case REQUEST_DELETE_ROOM:
        qDebug() << "发送删除房间请求";
        m_networkManager->requestDeleteRoom(m_currentUserKey, m_tempRoomName);
        break;
        
    case REQUEST_ADD_DEVICE:
        qDebug() << "发送添加设备请求";
        m_networkManager->requestAddDevice(m_currentUserKey, m_tempDeviceRoom, 
                                          m_tempDeviceId, m_tempDeviceName, m_tempDeviceType);
        break;
        
    case REQUEST_DELETE_DEVICE:
        qDebug() << "发送删除设备请求";
        m_networkManager->requestDeleteDevice(m_currentUserKey, m_tempDeviceId);
        break;
        
    case REQUEST_DEVICE_SCAN:
        qDebug() << "发送扫描设备请求";
        qDebug() << "使用的 Token：" << m_currentUserKey;
        qDebug() << "Token 长度：" << m_currentUserKey.length();
        m_networkManager->requestDeviceScan(m_currentUserKey);
        break;
        
    case REQUEST_BIND_DEVICE:
        qDebug() << "发送绑定设备请求";
        // 绑定设备使用和添加设备相同的请求格式
        m_networkManager->requestAddDevice(m_currentUserKey, m_tempDeviceRoom, 
                                          m_tempDeviceId, m_tempDeviceName, m_tempDeviceType);
        break;

    default:
        qDebug() << "无待处理的请求";
        break;
    }
}

//处理退出登录响应
void MainWidget::onLogoutResponse(bool success, const QString& message)
{
    qDebug() << "=== 收到退出登录响应 ===";
    qDebug() << "成功：" << success << " 消息：" << message;

    m_currentRequest = REQUEST_NONE;

    if (success) {
        // 先断开网络信号连接（避免后续信号触发已销毁的对象）
        if (m_networkManager) {
            disconnect(m_networkManager, nullptr, this, nullptr);
            m_networkManager->disconnectFromServer();
        }
        
        QMessageBox::information(this, "提示", "退出登录成功");

        // 发送退出登录信号，返回登录界面
        emit logoutRequested();

        // 关闭当前窗口（注意：由于 WA_DeleteOnClose，对象会被销毁）
        this->close();
    }
    else {
        QMessageBox::warning(this, "错误", QString("退出登录失败：%1").arg(message));
    }
}

void MainWidget::onCancelAccountResponse(bool success, const QString& message)
{
    qDebug() << "=== 收到注销账号响应 ===";
    qDebug() << "成功：" << success << " 消息：" << message;

    m_currentRequest = REQUEST_NONE;

    if (success) {
        // 清除当前用户的所有设备绑定状态
        clearAllBindStatus();
        
        // 先断开网络信号连接（避免后续信号触发已销毁的对象）
        if (m_networkManager)
         {
            disconnect(m_networkManager, nullptr, this, nullptr);
            m_networkManager->disconnectFromServer();
        }
        
        QMessageBox::information(this, "提示", "账号注销成功");
        
        // 发送退出信号，返回登录界面
        emit logoutRequested();
        
        // 关闭当前窗口
        this->close();
    }
    else {
        QMessageBox::warning(this, "错误", QString("账号注销失败：%1").arg(message));
    }
}

//网络错误处理
void MainWidget::onNetworkError(const QString& error)
{
    qDebug() << "=== MainWidget: 网络错误 ===";
    qDebug() << "错误信息：" << error;

    QMessageBox::warning(this, "网络错误",
        QString("网络连接失败：%1\n请检查网络连接！").arg(error));

    // 清理临时变量和重置状态
    m_currentRequest = REQUEST_NONE;
}

//网络断开
void MainWidget::onNetworkDisconnected()
{
    qDebug() << "=== MainWidget: 网络连接断开 ===";
    
    // 如果有未完成的请求，提示用户
    if (m_currentRequest != REQUEST_NONE) {
        qDebug() << "警告：连接断开时还有未完成的请求";
    }
}

// 账号下线处理
void MainWidget::onAccountKickedOut(const QString& reason)
{
    qDebug() << "=== 账号被踢下线 ===";
    qDebug() << "原因：" << reason;

    // 先断开网络信号连接（避免后续信号触发已销毁的对象）
    if (m_networkManager) {
        disconnect(m_networkManager, nullptr, this, nullptr);
        m_networkManager->disconnectFromServer();
    }

    // 清理临时变量和重置状态
    m_currentRequest = REQUEST_NONE;

    // 显示提示信息
    QMessageBox::warning(this, "账号已在其他地方登录", 
        QString("%1\n\n您将被强制退出登录，请重新登录。").arg(reason));

    // 发送退出登录信号，返回登录界面
    emit logoutRequested();

    // 关闭当前窗口
    this->close();
}

//接收通用数据
void MainWidget::onNetworkDataReceived(const QJsonObject& data)
{
    qDebug() << "=== MainWidget 收到数据 ===";
    qDebug() << data;

    // 解析响应
    int code = data.value("code").toInt();
    QString message = data.value("message").toString();
    bool success = (code == 200);

    // 根据请求类型分发处理
    switch (m_currentRequest) {
    case REQUEST_LOGOUT:
        onLogoutResponse(success, message);
        break;

        // 其他请求类型的处理...

    default:
        break;
    }
}

// ==================== 温湿度模拟数据更新（测试用） ====================

void MainWidget::updateMockTemperatureHumidity()
{
    // 如果使用服务器数据模式，则不更新模拟数据
    if (!m_useMockData) {
        return;
    }
    
    // 遍历所有房间的所有设备
    for (auto it = m_roomDevices.begin(); it != m_roomDevices.end(); ++it) {
        QList<Device*>& devices = it.value();
        
        for (Device* device : devices) {
            // 只更新温湿度传感器
            if (device && device->getType() == DeviceType::TEMP_HUMIDITY) {
                // 生成随机温湿度数据（模拟真实环境的小幅波动）
                double currentTemp = device->getTemperature();
                double currentHumi = device->getHumidity();
                
                // 温度范围：20-30度，每次变化 ±0.5度
                int tempChange = QRandomGenerator::global()->bounded(10) - 5;  // -5 到 +4
                double newTemp = currentTemp + (tempChange / 10.0);
                if (newTemp < 18.0) newTemp = 18.0;
                if (newTemp > 32.0) newTemp = 32.0;
                
                // 湿度范围：40-70%，每次变化 ±2%
                int humiChange = QRandomGenerator::global()->bounded(40) - 20;  // -20 到 +19
                double newHumi = currentHumi + (humiChange / 10.0);
                if (newHumi < 30.0) newHumi = 30.0;
                if (newHumi > 80.0) newHumi = 80.0;
                
                // 更新设备数据
                device->setTemperature(newTemp);
                device->setHumidity(newHumi);
                
                // ⭐ 将数据添加到历史记录
                QString deviceId = device->getId();
                TempHumidityDataPoint dataPoint(newTemp, newHumi);
                m_tempHumidityHistory[deviceId].append(dataPoint);
                
                // 限制历史数据点数量，避免内存占用过多
                if (m_tempHumidityHistory[deviceId].size() > m_maxHistoryPoints) {
                    m_tempHumidityHistory[deviceId].removeFirst();  // 移除最早的数据点
                }
                
                qDebug() << QString("  [%1] 温湿度更新 - 温度: %2°C, 湿度: %3% (历史数据点: %4)")
                    .arg(device->getName())
                    .arg(newTemp, 0, 'f', 1)
                    .arg(newHumi, 0, 'f', 1)
                    .arg(m_tempHumidityHistory[deviceId].size());
            }
        }
    }
    
    // 刷新当前房间的设备卡片显示
    for (DeviceCard* card : m_deviceCards) {
        if (card && card->getDevice() && 
            card->getDevice()->getType() == DeviceType::TEMP_HUMIDITY) {
            card->updateUI();  // 更新UI显示
        }
    }
}

// ==================== 设备双击事件处理 ====================

void MainWidget::onDeviceDoubleClicked(const QString& deviceId)
{
    qDebug() << "设备被双击，ID:" << deviceId;
    
    // 查找设备
    Device* device = nullptr;
    for (auto it = m_roomDevices.begin(); it != m_roomDevices.end(); ++it) {
        for (Device* dev : it.value()) {
            if (dev && dev->getId() == deviceId) {
                device = dev;
                break;
            }
        }
        if (device) break;
    }
    
    if (!device) {
        qDebug() << "未找到设备：" << deviceId;
        return;
    }
    
    // 温湿度传感器：打开图表对话框
    if (device->getType() == DeviceType::TEMP_HUMIDITY) {
        // 检查是否有历史数据
        if (!m_tempHumidityHistory.contains(deviceId) || 
            m_tempHumidityHistory[deviceId].isEmpty()) {
            QMessageBox::information(this, "提示", 
                "暂无历史数据！\n\n温湿度数据每3秒更新一次，请稍等片刻后再试。");
            return;
        }
        
        // 打开图表对话框
        TempHumidityChartDialog* dialog = new TempHumidityChartDialog(
            device->getName(),
            m_tempHumidityHistory[deviceId],
            this
        );
        
        dialog->setAttribute(Qt::WA_DeleteOnClose);  // 关闭时自动删除
        dialog->exec();  // 模态对话框
    }
    
    // 摄像头：打开摄像头监控对话框
    else if (device->getType() == DeviceType::CAMERA) {
        qDebug() << "打开摄像头监控：" << device->getName();
        
        // 创建摄像头对话框
        CameraDialog* cameraDialog = new CameraDialog(this);
        cameraDialog->setWindowTitle(QString("摄像头监控 - %1").arg(device->getName()));
        cameraDialog->setAttribute(Qt::WA_DeleteOnClose);  // 关闭时自动删除
        
        // 显示对话框
        cameraDialog->exec();  // 模态对话框
    }
}

// ==================== U盘检测和数据导出功能 ====================

// 重写nativeEvent监听Windows消息
// Windows系统在设备插入/拔出时会发送WM_DEVICECHANGE消息
// 重写nativeEvent函数来捕获这个消息
bool MainWidget::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
{
#ifdef Q_OS_WIN
    // 只处理Windows平台的消息
    if (eventType == "windows_generic_MSG") {
        MSG* msg = static_cast<MSG*>(message);
        
        // 检查是否是设备变更消息
        if (msg->message == WM_DEVICECHANGE) {
            // wParam包含了具体的设备变更类型
            if (msg->wParam == DBT_DEVICEARRIVAL) {  // 设备插入
                qDebug() << "检测到设备插入事件";
                
                // lParam指向设备广播头结构
                DEV_BROADCAST_HDR* pHdr = (DEV_BROADCAST_HDR*)msg->lParam;
                
                // 检查是否是卷设备（磁盘）
                if (pHdr && pHdr->dbch_devicetype == DBT_DEVTYP_VOLUME) {
                    // 等待系统识别设备
                    QTimer::singleShot(1000, this, [this]() {
                        // 获取当前所有可移动磁盘
                        QStringList currentDrives = getRemovableDrives();
                        
                        // 对比之前的磁盘列表，找出新插入的U盘
                        for (const QString& drive : currentDrives) {
                            if (!m_previousDrives.contains(drive)) {
                                qDebug() << "检测到新U盘插入：" << drive;
                                onUsbDeviceInserted(drive);  // 触发U盘插入处理
                            }
                        }
                        
                        // 更新磁盘列表
                        m_previousDrives = currentDrives;
                    });
                }
            }
            else if (msg->wParam == DBT_DEVICEREMOVECOMPLETE) {  // 设备拔出
                qDebug() << "检测到设备拔出事件";
                // 更新磁盘列表

                QTimer::singleShot(500, this, [this]() {
                    m_previousDrives = getRemovableDrives();
                });
            }
        }
    }
#endif
    
    // 调用基类的处理函数（重要！保证其他消息正常处理）
    return QWidget::nativeEvent(eventType, message, result);
}

//  知识点3：使用QStorageInfo获取存储设备信息
// QStorageInfo可以获取系统中所有挂载的存储设备
QStringList MainWidget::getRemovableDrives()
{
    QStringList drives;
    
    // 获取所有挂载的卷（包括硬盘、U盘、光驱等）
    QList<QStorageInfo> volumes = QStorageInfo::mountedVolumes();
    
    for (const QStorageInfo& volume : volumes) {
        // 过滤条件：
        // 1. 卷有效且准备就绪
        // 2. 不是只读设备
        // 3. 根路径不为空
        if (volume.isValid() && 
            volume.isReady() && 
            !volume.isReadOnly() && 
            !volume.rootPath().isEmpty()) {
            
            QString rootPath = volume.rootPath();
            
            // Windows下，U盘通常是单个字母盘符（如D:\, E:\）
            // 排除系统盘C:\（通常是硬盘）
            if (rootPath.length() >= 2 && 
                rootPath.at(1) == ':' && 
                rootPath.at(0).toUpper() != 'C') {  // 排除C盘
                
                qDebug() << QString("  发现可移动磁盘: %1 [%2, 可用空间: %3 MB]")
                    .arg(rootPath)
                    .arg(volume.displayName())
                    .arg(volume.bytesAvailable() / 1024 / 1024);
                    
                drives.append(rootPath);
            }
        }
    }
    
    return drives;
}

// 知识点4：用户交互 - U盘插入时的处理
void MainWidget::onUsbDeviceInserted(const QString& drivePath)
{
    // 检查是否启用自动导出
    if (!m_autoExportEnabled) {
        qDebug() << "自动导出功能已禁用";
        return;
    }
    
    // 检查是否有温湿度数据
    if (m_tempHumidityHistory.isEmpty()) {
        qDebug() << "没有温湿度数据，无需导出";
        return;
    }
    
    // 询问用户是否导出数据
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("检测到U盘");
    msgBox.setIcon(QMessageBox::Question);
    msgBox.setText(QString("检测到U盘插入：%1").arg(drivePath));
    msgBox.setInformativeText("是否将温湿度历史数据导出到U盘？");
    msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    msgBox.setDefaultButton(QMessageBox::Yes);
    
    // 添加"不再提示"选项
    QCheckBox* dontAskAgain = new QCheckBox("不再自动提示");
    msgBox.setCheckBox(dontAskAgain);
    
    int ret = msgBox.exec();
    
    // 处理"不再提示"选项
    if (dontAskAgain->isChecked()) {
        m_autoExportEnabled = false;
        qDebug() << "用户禁用了自动导出功能";
    }
    
    if (ret == QMessageBox::Yes) {
        // 用户选择导出，构建文件路径
        QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
        QString fileName = QString("温湿度数据_%1.csv").arg(timestamp);
        QString filePath = drivePath + "/" + fileName;
        
        // 执行导出
        if (exportTempHumidityDataToCSV(filePath)) {
            QMessageBox::information(this, "导出成功", 
                QString("数据已成功导出到：\n%1\n\n"
                        "共导出 %2 条数据记录。")
                    .arg(filePath)
                    .arg(getTotalDataPointsCount()));
        } else {
            QMessageBox::warning(this, "导出失败", 
                "数据导出失败，请检查U盘是否有足够空间和写入权限。");
        }
    }
}

// 辅助函数：获取总数据点数量
int MainWidget::getTotalDataPointsCount() const
{
    int total = 0;
    for (auto it = m_tempHumidityHistory.begin(); it != m_tempHumidityHistory.end(); ++it) {
        total += it.value().size();
    }
    return total;
}

// ==================== 设备绑定状态持久化 ====================

// 保存设备绑定状态到本地
void MainWidget::saveDeviceBindStatus(const QString& deviceId, bool isBound)
{
    if (deviceId.isEmpty()) {
        qWarning() << "设备ID为空，无法保存绑定状态";
        return;
    }
    
    // 使用 QSettings 保存绑定状态
    // 组织名：SmartHome，应用名：DeviceBindStatus
    // 密钥格式：用户名/设备ID
    QSettings settings("SmartHome", "DeviceBindStatus");
    QString key = QString("%1/%2").arg(m_currentUsername).arg(deviceId);
    settings.setValue(key, isBound);
    settings.sync();  // 立即写入磁盘
    
    qDebug() << "已保存设备绑定状态：" << deviceId << " -> " << (isBound ? "已绑定" : "未绑定");
}

// 从本地加载设备绑定状态
bool MainWidget::loadDeviceBindStatus(const QString& deviceId)
{
    if (deviceId.isEmpty()) {
        return false;  // 默认未绑定
    }
    
    QSettings settings("SmartHome", "DeviceBindStatus");
    QString key = QString("%1/%2").arg(m_currentUsername).arg(deviceId);
    bool isBound = settings.value(key, false).toBool();  // 默认未绑定
    
    qDebug() << "加载设备绑定状态：" << deviceId << " -> " << (isBound ? "已绑定" : "未绑定");
    return isBound;
}

// 清除所有绑定状态（用于退出登录或注销账号）
void MainWidget::clearAllBindStatus()
{
    QSettings settings("SmartHome", "DeviceBindStatus");
    
    // 只清除当前用户的绑定状态
    settings.beginGroup(m_currentUsername);
    settings.remove("");  // 删除该组下的所有键值
    settings.endGroup();
    settings.sync();
    
    qDebug() << "已清除用户" << m_currentUsername << "的所有设备绑定状态";
}

// 知识点5：CSV文件格式与数据导出
// CSV（Comma-Separated Values）是一种通用的数据交换格式
// 可以被Excel、Python pandas等工具直接读取
bool MainWidget::exportTempHumidityDataToCSV(const QString& filePath)
{
    QFile file(filePath);
    
    // 以只写+文本模式打开文件
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qDebug() << "无法创建文件：" << filePath;
        return false;
    }
    
    QTextStream out(&file);
    
    // 设置UTF-8编码（支持中文）
    out.setEncoding(QStringConverter::Utf8);
    
    // 写入BOM头（让Excel正确识别UTF-8编码）
    out << "\xEF\xBB\xBF";
    
    // 写入CSV表头
    out << "设备名称,房间,时间戳,温度(°C),湿度(%)\n";
    
    // 遍历所有设备的历史数据
    for (auto it = m_tempHumidityHistory.begin(); it != m_tempHumidityHistory.end(); ++it) {
        QString deviceId = it.key();
        const QVector<TempHumidityDataPoint>& dataPoints = it.value();
        
        // 查找设备对象，获取设备名称和所在房间
        Device* device = nullptr;
        QString roomName = "";
        
        for (auto roomIt = m_roomDevices.begin(); roomIt != m_roomDevices.end(); ++roomIt) {
            for (Device* dev : roomIt.value()) {
                if (dev && dev->getId() == deviceId) {
                    device = dev;
                    roomName = roomIt.key();
                    break;
                }
            }
            if (device) break;
        }
        
        QString deviceName = device ? device->getName() : deviceId;
        
        // 写入该设备的所有数据点
        for (const TempHumidityDataPoint& dataPoint : dataPoints) {
            out << deviceName << ","
                << roomName << ","
                << dataPoint.timestamp.toString("yyyy-MM-dd hh:mm:ss") << ","
                << QString::number(dataPoint.temperature, 'f', 1) << ","
                << QString::number(dataPoint.humidity, 'f', 1) << "\n";
        }
    }
    
    file.close();
    qDebug() << "数据已成功导出到：" << filePath;
    return true;
}

// 手动导出数据（可以绑定到UI按钮）
void MainWidget::onExportDataToUsb()
{
    // 检查是否有数据
    if (m_tempHumidityHistory.isEmpty()) {
        QMessageBox::information(this, "提示", "暂无温湿度数据可导出。");
        return;
    }
    
    // 获取可用的U盘
    QStringList drives = getRemovableDrives();
    
    if (drives.isEmpty()) {
        QMessageBox::information(this, "提示", 
            "未检测到U盘，请插入U盘后重试。");
        return;
    }
    
    // 如果有多个U盘，让用户选择
    QString selectedDrive;
    if (drives.size() == 1) {
        selectedDrive = drives.first();
    } else {
        bool ok;
        selectedDrive = QInputDialog::getItem(this, "选择U盘", 
            "检测到多个可移动磁盘，请选择导出位置：",
            drives, 0, false, &ok);
        
        if (!ok || selectedDrive.isEmpty()) {
            return;  // 用户取消
        }
    }
    
    // 构建文件路径
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
    QString fileName = QString("温湿度数据_%1.csv").arg(timestamp);
    QString filePath = selectedDrive + "/" + fileName;
    
    // 执行导出
    if (exportTempHumidityDataToCSV(filePath)) {
        QMessageBox::information(this, "导出成功", 
            QString("数据已成功导出到：\n%1\n\n"
                    "共导出 %2 条数据记录。\n"
                    "可用Excel或其他工具打开查看。")
                .arg(filePath)
                .arg(getTotalDataPointsCount()));
    } else {
        QMessageBox::warning(this, "导出失败", 
            "数据导出失败，请检查U盘是否有足够空间和写入权限。");
    }
}

// ==================== 房间管理响应处理 ====================

// 处理添加房间响应
void MainWidget::onAddRoomResponse(bool success, const QString& message)
{
    qDebug() << "=== 收到添加房间响应 ===";
    qDebug() << "成功：" << success << " 消息：" << message;
    
    m_currentRequest = REQUEST_NONE;
    
    if (success)
    {
        // 创建新房间按钮
        QPushButton* newRoomBtn = new QPushButton(this);
        newRoomBtn->setCheckable(true);     // 可选中
        newRoomBtn->setAutoExclusive(true); // 自动互斥
        newRoomBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        newRoomBtn->setObjectName("btnBedroom");
        newRoomBtn->setText(m_tempRoomName);
        
        // 连接信号
        connect(newRoomBtn, &QPushButton::clicked, this, &MainWidget::onRoomButtonClicked);
        
        // 添加到布局
        QHBoxLayout* layout = qobject_cast<QHBoxLayout*>(ui->tabBarWidget->layout());
        if (layout)
        {
            int addBtnIndex = layout->indexOf(ui->btnAddRoom);
            layout->insertWidget(addBtnIndex, newRoomBtn);
        }
        
        // 添加到列表和数据结构
        m_roomButtons.append(newRoomBtn);
        m_roomDevices[m_tempRoomName] = QList<Device*>(); // 初始化空设备列表
        
        ui->tabBarWidget->adjustSize();
        
        qDebug() << "新房间已添加到UI：" << m_tempRoomName;
        
        QMessageBox::information(this, "成功", 
            QString("房间 \"%1\" 添加成功！").arg(m_tempRoomName));
        
        // 清空临时数据
        m_tempRoomName.clear();
        m_tempRoomType.clear();
    }
    else
    {
        QMessageBox::warning(this, "失败", 
            QString("添加房间失败：%1").arg(message));
    }
}

// 处理删除房间响应
void MainWidget::onDeleteRoomResponse(bool success, const QString& message)
{
    qDebug() << "=== 收到删除房间响应 ===";
    qDebug() << "成功：" << success << " 消息：" << message;
    
    m_currentRequest = REQUEST_NONE;
    
    if (success)
    {
        // 从数据结构中移除房间及其所有设备
        if (m_roomDevices.contains(m_tempRoomName))
        {
            // 删除所有设备对象
            QList<Device*> devices = m_roomDevices[m_tempRoomName];
            for (Device* device : devices)
            {
                delete device;
            }
            
            // 从房间设备映射中移除
            m_roomDevices.remove(m_tempRoomName);
        }
        
        // 从UI中移除房间按钮
        QPushButton* buttonToRemove = nullptr;
        for (QPushButton* btn : m_roomButtons)
        {
            if (btn->text() == m_tempRoomName)
            {
                buttonToRemove = btn;
                break;
            }
        }
        
        if (buttonToRemove)
        {
            m_roomButtons.removeOne(buttonToRemove);
            buttonToRemove->deleteLater();
        }
        
        // 如果删除的是当前房间，切换到默认房间
        if (m_currentRoom == m_tempRoomName)
        {
            // 切换到第一个可用房间
            if (!m_roomDevices.isEmpty())
            {
                m_currentRoom = m_roomDevices.firstKey();
                loadRoomDevices(m_currentRoom);
                
                // 更新房间按钮选中状态
                for (QPushButton* btn : m_roomButtons)
                {
                    if (btn->text() == m_currentRoom)
                    {
                        btn->setChecked(true);
                        break;
                    }
                }
            }
        }
        
        qDebug() << "房间已从UI中移除：" << m_tempRoomName;
        
        QMessageBox::information(this, "成功", 
            QString("房间 \"%1\" 删除成功！").arg(m_tempRoomName));
        
        // 清空临时数据
        m_tempRoomName.clear();
    }
    else
    {
        QMessageBox::warning(this, "失败", 
            QString("删除房间失败：%1").arg(message));
    }
}

// ==================== 设备管理响应处理 ====================

// 处理添加设备响应
void MainWidget::onAddDeviceResponse(bool success, const QString& message)
{
    qDebug() << "=== 收到添加设备响应 ===";
    qDebug() << "成功：" << success << " 消息：" << message;
    
    // 检查是否是绑定设备请求（绑定设备使用同样的请求格式）
    if (m_currentRequest == REQUEST_BIND_DEVICE) {
        onBindDeviceResponse(success, message);
        return;
    }
    
    m_currentRequest = REQUEST_NONE;
    
    if (success)
    {
        // 将设备类型字符串转换为 DeviceType 枚举
        DeviceType deviceType = DeviceType::UNKNOWN;
        if (m_tempDeviceType == "LIGHT") deviceType = DeviceType::LIGHT;
        else if (m_tempDeviceType == "FAN") deviceType = DeviceType::FAN;
        else if (m_tempDeviceType == "CAMERA") deviceType = DeviceType::CAMERA;
        else if (m_tempDeviceType == "AIR_CONDITIONER") deviceType = DeviceType::AIR_CONDITIONER;
        else if (m_tempDeviceType == "TEMP_HUMIDITY") deviceType = DeviceType::TEMP_HUMIDITY;
        
        // 创建新设备
        Device* newDevice = new Device();
        newDevice->setId(m_tempDeviceId);
        newDevice->setName(m_tempDeviceName);
        newDevice->setType(deviceType);
        newDevice->setRoomId(m_tempDeviceRoom);
        newDevice->setStatus(DeviceStatus::ONLINE);
        newDevice->setIsOn(false);
        newDevice->setIsBound(true); 
        
        // 保存绑定状态到本地
        saveDeviceBindStatus(m_tempDeviceId, true);
        
        qDebug() << "设备已标记为已绑定，ID：" << m_tempDeviceId;
        
        // 根据设备类型设置特定属性
        switch (deviceType) {
        case DeviceType::TEMP_HUMIDITY:
            newDevice->setTemperature(22.5);
            newDevice->setHumidity(45.0);
            break;
        case DeviceType::FAN:
            newDevice->setFanSpeed(0);
            break;
        default:
            break;
        }
        
        // 添加到数据结构
        if (!m_roomDevices.contains(m_tempDeviceRoom)) {
            m_roomDevices[m_tempDeviceRoom] = QList<Device*>();
        }
        m_roomDevices[m_tempDeviceRoom].append(newDevice);
        
        // 如果是当前房间，重新加载显示
        if (m_tempDeviceRoom == m_currentRoom) {
            loadRoomDevices(m_currentRoom);
        }
        
        qDebug() << "设备已添加到UI：" << m_tempDeviceName;
        
        QMessageBox::information(this, "成功", 
            QString("设备 \"%1\" 添加成功！").arg(m_tempDeviceName));
        
        // 清空临时数据
        m_tempDeviceId.clear();
        m_tempDeviceName.clear();
        m_tempDeviceType.clear();
        m_tempDeviceRoom.clear();
    }
    else
    {
        QMessageBox::warning(this, "失败", 
            QString("添加设备失败：%1").arg(message));
    }
}

// 处理删除设备响应
void MainWidget::onDeleteDeviceResponse(bool success, const QString& message)
{
    qDebug() << "=== 收到删除设备响应 ===";
    qDebug() << "成功：" << success << " 消息：" << message;
    
    m_currentRequest = REQUEST_NONE;
    
    if (success)
    {
        // 从数据中移除设备
        Device* deviceToDelete = nullptr;
        for (auto it = m_roomDevices.begin(); it != m_roomDevices.end(); ++it) 
        {
            QList<Device*>& devices = it.value();
            for (int i = 0; i < devices.size(); ++i) {
                if (devices[i]->getId() == m_tempDeviceId)
                 {
                    deviceToDelete = devices[i];
                    devices.removeAt(i);
                    break;
                }
            }
            if (deviceToDelete) break;
        }
        
        if (deviceToDelete) 
        {
            // 保存要删除的设备信息
            QString deletedDeviceRoom = m_currentRoom;
            QString deletedDeviceId = m_tempDeviceId;
            
            // 清除设备的绑定状态（从本地存储中删除）
            saveDeviceBindStatus(deletedDeviceId, false);
            
            // 先清空临时数据
            m_tempDeviceId.clear();
            
            // 重新加载房间设备
            // 这会调用 clearDeviceCards()，其中会先断开卡片与设备的连接
            loadRoomDevices(deletedDeviceRoom);
            
            // 现在才删除设备数据（在卡片断开连接之后）
            delete deviceToDelete;
            
            qDebug() << "设备已从数据中删除：" << deletedDeviceId;
            qDebug() << "已重新排列房间设备卡片";
            
            
            QTimer::singleShot(100, this, [this]() {
                QMessageBox::information(this, "成功", "设备删除成功！");
            });
        } else 
        {
            qWarning() << "未找到要删除的设备：" << m_tempDeviceId;
            // 清空临时数据
            m_tempDeviceId.clear();
        }
    }
    else
    {
        QMessageBox::warning(this, "失败", 
            QString("删除设备失败：%1").arg(message));
    }
}

// 处理设备扫描响应（弹出对话框显示未绑定设备）
void MainWidget::onDeviceScanResponse(bool success, const QString& message, const QJsonArray& devices)
{
    qDebug() << "=== 收到设备扫描响应 ===";
    qDebug() << "成功：" << success << " 消息：" << message;
    qDebug() << "扫描到设备数量：" << devices.size();
    
    m_currentRequest = REQUEST_NONE;
    
    if (!success)
    {
        QMessageBox::warning(this, "扫描失败", 
            QString("设备扫描失败：%1").arg(message));
        return;
    }
    
    // 检查是否扫描到设备
    if (devices.isEmpty()) 
    {
        QMessageBox::information(this, "扫描完成", "没有扫描到未绑定的设备");
        return;
    }
    
    // 弹出设备扫描对话框
    DeviceScanDialog* scanDialog = new DeviceScanDialog(devices, this);
    
    // 连接对话框的绑定信号
    connect(scanDialog, &DeviceScanDialog::deviceBindRequested,
            this, &MainWidget::onBindDeviceFromDialog);
    
    // 显示对话框
    scanDialog->exec();
    
    // 对话框关闭后删除
    scanDialog->deleteLater();
    
    qDebug() << "=== 设备扫描对话框已关闭 ===";
}

// 处理设备控制响应
void MainWidget::onDeviceControlResponse(bool success, const QString& deviceid, const QString& message)
{
    qDebug() << "=== 收到设备控制响应 ===";
    qDebug() << "成功：" << success;
    qDebug() << "设备ID：" << deviceid;
    qDebug() << "消息：" << message;
    
    // 1. 查找设备对象
    Device* device = findDeviceById(deviceid);
    DeviceCard* card = findDeviceCardById(deviceid);
    
    if (!device) 
    {
        qWarning() << "未找到设备对象:" << deviceid;
        return;
    }
    
    if (success) 
    {
        // 成功：从待处理列表中移除
        m_pendingOperations.remove(deviceid);
        qDebug() << "设备控制成功，状态已确认";
        
        QMessageBox::information(this, "成功", "设备控制成功！");
    }
    else {
        qWarning() << "设备控制失败，恢复原状态";
        
        if (m_pendingOperations.contains(deviceid)) 
        {
            PendingDeviceOperation& operation = m_pendingOperations[deviceid];
            
            // 恢复 Device 对象状态
            device->setIsOn(operation.oldState);
            qDebug() << "已恢复设备开关状态：" << operation.oldState;
            
            // 恢复 UI 显示
            if (card)
            {
                card->updateUI();
                qDebug() << "已恢复设备卡片UI";
            }
            
            // 从待处理列表中移除
            m_pendingOperations.remove(deviceid);
        }
        
        // 显示错误提示
        QMessageBox::warning(this, "操作失败", 
            QString("设备控制失败：%1").arg(message));
    }
}

// 处理风扇速度控制响应
void MainWidget::onFanSpeedControlResponse(bool success, const QString& deviceid, int speed, const QString& message)
{
    qDebug() << "=== 收到风扇速度控制响应 ===";
    qDebug() << "成功：" << success;
    qDebug() << "设备ID：" << deviceid;
    qDebug() << "速度：" << speed;
    qDebug() << "消息：" << message;
    
    // 1. 查找设备对象
    Device* device = findDeviceById(deviceid);
    DeviceCard* card = findDeviceCardById(deviceid);
    
    if (!device) 
    {
        qWarning() << "未找到设备对象:" << deviceid;
        return;
    }
    
    if (success) 
    {
        // 成功：从待处理列表中移除
        m_pendingOperations.remove(deviceid);
        qDebug() << "风扇速度控制成功，状态已确认";
        
        QMessageBox::information(this, "成功", "风扇速度控制成功！");
    }
    else {
        // 失败：恢复原状态
        qWarning() << "风扇速度控制失败，恢复原状态";
        
        if (m_pendingOperations.contains(deviceid)) 
        {
            PendingDeviceOperation& operation = m_pendingOperations[deviceid];
            
            // 恢复 Device 对象状态
            device->setFanSpeed(operation.oldSpeed);
            device->setIsOn(operation.oldSpeed > 0);
            qDebug() << "已恢复风扇速度：" << operation.oldSpeed;
            
            // 恢复 UI 显示
            if (card)
            {
                card->updateUI();
                qDebug() << "已恢复设备卡片UI";
            }
            
            // 从待处理列表中移除
            m_pendingOperations.remove(deviceid);
        }
        
        // 显示错误提示
        QMessageBox::warning(this, "操作失败", 
            QString("风扇速度控制失败：%1").arg(message));
    }
}

// 处理设备绑定响应
void MainWidget::onBindDeviceResponse(bool success, const QString& message)
{
    qDebug() << "=== 收到设备绑定响应 ===";
    qDebug() << "成功：" << success << " 消息：" << message;
    
    m_currentRequest = REQUEST_NONE;
    
    if (success)
    {
        // 转换设备类型
        DeviceType deviceType = DeviceType::UNKNOWN;
        QString typeUpper = m_tempDeviceType.toUpper();
        if (typeUpper == "LIGHT") deviceType = DeviceType::LIGHT;
        else if (typeUpper == "FAN") deviceType = DeviceType::FAN;
        else if (typeUpper == "CAMERA") deviceType = DeviceType::CAMERA;
        else if (typeUpper == "AIR_CONDITIONER" || typeUpper == "AIRCONDITIONER") deviceType = DeviceType::AIR_CONDITIONER;
        else if (typeUpper == "TEMP_HUMIDITY" || typeUpper == "TEMPERATURE") deviceType = DeviceType::TEMP_HUMIDITY;
        
        // 创建新设备对象
        Device* device = new Device();
        device->setId(m_tempBindDeviceId);
        device->setName(m_tempDeviceName);
        device->setType(deviceType);
        device->setRoomId(m_tempDeviceRoom);
        device->setStatus(DeviceStatus::ONLINE);  // 默认在线
        device->setIsOn(false);  // 默认关闭
        device->setIsBound(true);  // 已绑定
        
        // 根据设备类型设置默认属性
        switch (deviceType) {
        case DeviceType::TEMP_HUMIDITY:
            device->setTemperature(22.5);
            device->setHumidity(45.0);
            break;
        case DeviceType::FAN:
            device->setFanSpeed(0);
            break;
        default:
            break;
        }
        
        // 添加到设备列表
        m_roomDevices[m_tempDeviceRoom].append(device);
        
        // 保存绑定状态到本地（持久化）
        saveDeviceBindStatus(m_tempBindDeviceId, true);
        
        qDebug() << "设备绑定成功：" << m_tempDeviceName << " ID：" << m_tempBindDeviceId;
        qDebug() << "设备已添加到房间：" << m_tempDeviceRoom;
        
        // 如果绑定的设备所在房间是当前房间，则刷新UI
        if (m_tempDeviceRoom == m_currentRoom) {
            qDebug() << "刷新当前房间UI以显示新绑定的设备";
            loadRoomDevices(m_currentRoom);
        }
        
        QMessageBox::information(this, "绑定成功", 
            QString("设备 \"%1\" 绑定成功！\n已添加到房间 \"%2\"").arg(m_tempDeviceName).arg(m_tempDeviceRoom));
        
        // 清空临时数据
        m_tempBindDeviceId.clear();
    }
    else
    {
        QMessageBox::warning(this, "绑定失败", 
            QString("设备绑定失败：%1").arg(message));
    }
}

// 从扫描对话框绑定设备
void MainWidget::onBindDeviceFromDialog(const QString& deviceId, const QString& deviceName, const QString& deviceType)
{
    qDebug() << "=== 从扫描对话框绑定设备 ===";
    qDebug() << "设备ID：" << deviceId;
    qDebug() << "设备名：" << deviceName;
    qDebug() << "设备类型：" << deviceType;
    
    // 弹出对话框让用户输入设备名称（可以使用扫描到的名称作为默认值）
    bool ok;
    QString finalDeviceName = QInputDialog::getText(
        this,
        "绑定设备",
        QString("请为设备设置名称：\n\n设备ID: %1\n设备类型: %2\n当前房间: %3")
            .arg(deviceId)
            .arg(deviceType)
            .arg(m_currentRoom),
        QLineEdit::Normal,
        deviceName.isEmpty() ? QString("%1_%2").arg(deviceType).arg(QTime::currentTime().toString("HHmmss")) : deviceName,
        &ok
    );
    
    if (!ok || finalDeviceName.trimmed().isEmpty()) {
        qDebug() << "用户取消绑定设备";
        return;
    }
    
    // 保存临时数据
    m_tempBindDeviceId = deviceId;
    m_tempDeviceId = deviceId;
    m_tempDeviceName = finalDeviceName.trimmed();
    m_tempDeviceRoom = m_currentRoom;
    m_tempDeviceType = deviceType;
    
    // 设置请求类型为绑定设备
    m_currentRequest = REQUEST_BIND_DEVICE;
    
    qDebug() << "开始绑定设备...";
    qDebug() << "最终设备名：" << m_tempDeviceName;
    qDebug() << "房间：" << m_tempDeviceRoom;
    qDebug() << "Token：" << m_currentUserKey;
    
    //  直接发送请求（长连接已建立）
    m_networkManager->requestAddDevice(m_currentUserKey, m_tempDeviceRoom, 
                                      m_tempDeviceId, m_tempDeviceName, m_tempDeviceType);
}

// ==================== 设备状态实时更新处理 ====================

void MainWidget::onDeviceStatusUpdate(const QJsonObject& statusData)
{
    qDebug() << "=== MainWidget 收到设备状态更新 ===";
    qDebug() << "完整数据：" << statusData;
    
    // 提取设备ID
    QString deviceId = statusData["deviceid"].toString();
    if (deviceId.isEmpty()) {
        qWarning() << " 设备状态更新：设备ID为空";
        return;
    }
    
    qDebug() << "正在查找设备：" << deviceId;
    
    // 查找设备对象
    Device* device = findDeviceById(deviceId);
    if (!device) {
        qWarning() << "设备状态更新：未找到设备" << deviceId;
        qDebug() << "当前房间设备数量：" << m_roomDevices.size();
        return;
    }
    
    qDebug() << " 找到设备：" << device->getName();
    
    // 更新设备数据
    bool updated = device->updateFromServerData(statusData);
    if (updated) {
        qDebug() << "设备数据已更新：" << deviceId;
        
        // 如果是温湿度传感器，保存到历史记录并输出数据
        if (device->getType() == DeviceType::TEMP_HUMIDITY) {
            double temp = device->getTemperature();
            double humi = device->getHumidity();
            
            qDebug() << "  温度：" << temp << "°C";
            qDebug() << "  湿度：" << humi << "%";
            
            // 保存到历史记录（用于图表显示和数据导出）
            TempHumidityDataPoint dataPoint(temp, humi);
            m_tempHumidityHistory[deviceId].append(dataPoint);
            
            // 限制历史数据点数量，避免内存占用过多
            if (m_tempHumidityHistory[deviceId].size() > m_maxHistoryPoints) {
                m_tempHumidityHistory[deviceId].removeFirst();  // 移除最早的数据点
            }
            
            qDebug() << "  已保存到历史记录，当前数据点数：" << m_tempHumidityHistory[deviceId].size();
        }
        
        // 查找对应的设备卡片并更新UI
        DeviceCard* card = findDeviceCardById(deviceId);
        if (card) {
            card->updateUI();  // 刷新卡片显示
            qDebug() << "   设备卡片UI已更新";
        }
    }
}

// ==================== 设备查找辅助方法 ====================

Device* MainWidget::findDeviceById(const QString& deviceId)
{
    // 遍历所有房间的所有设备
    for (auto it = m_roomDevices.begin(); it != m_roomDevices.end(); ++it) {
        const QList<Device*>& devices = it.value();
        for (Device* device : devices) {
            if (device && device->getId() == deviceId) {
                return device;
            }
        }
    }
    return nullptr;
}

DeviceCard* MainWidget::findDeviceCardById(const QString& deviceId)
{
    // 遍历当前显示的所有设备卡片
    for (DeviceCard* card : m_deviceCards) {
        if (card && card->getDevice() && card->getDevice()->getId() == deviceId) {
            return card;
        }
    }
    return nullptr;
}

// ==================== 从服务器数据加载房间和设备 ====================

void MainWidget::loadRoomsFromServer(const QJsonArray& roomsData)
{
    qDebug() << "开始从服务器数据加载房间和设备...";
    qDebug() << "房间数量：" << roomsData.size();
    
    // 清空现有房间按钮（保留添加房间按钮）
    for (QPushButton* btn : m_roomButtons) {
        btn->deleteLater();
    }
    m_roomButtons.clear();
    
    // 清空房间设备数据
    for (auto it = m_roomDevices.begin(); it != m_roomDevices.end(); ++it) {
        qDeleteAll(it.value());
    }
    m_roomDevices.clear();
    
    // 遍历房间数据
    for (int i = 0; i < roomsData.size(); ++i) {
        QJsonObject roomObj = roomsData[i].toObject();
        
        QString roomName = roomObj.value("roomname").toString();
        QString roomType = roomObj.value("type").toString();
        QJsonArray devicesArray = roomObj.value("devices").toArray();
        
        qDebug() << "处理房间：" << roomName << "类型：" << roomType << "设备数：" << devicesArray.size();
        
        // 创建房间按钮
        QPushButton* newRoomBtn = new QPushButton(this);
        newRoomBtn->setCheckable(true);
        newRoomBtn->setAutoExclusive(true);
        newRoomBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        newRoomBtn->setObjectName("btnBedroom");
        newRoomBtn->setText(roomName);
        
        // 连接信号
        connect(newRoomBtn, &QPushButton::clicked, this, &MainWidget::onRoomButtonClicked);
        
        // 添加到布局（在 btnAddRoom 之前）
        QHBoxLayout* layout = qobject_cast<QHBoxLayout*>(ui->tabBarWidget->layout());
        if (layout) {
            int addBtnIndex = layout->indexOf(ui->btnAddRoom);
            layout->insertWidget(addBtnIndex, newRoomBtn);
        }
        
        // 添加到房间按钮列表
        m_roomButtons.append(newRoomBtn);
        
        // 创建设备列表
        QList<Device*> devices;
        
        // 遍历设备数据
        for (int j = 0; j < devicesArray.size(); ++j) {
            QJsonObject deviceObj = devicesArray[j].toObject();
            
            QString deviceId = deviceObj.value("deviceid").toString();
            
            // 多种设备名字段名
            QString deviceName = deviceObj.value("devicename").toString();
            if (deviceName.isEmpty()) {
                deviceName = deviceObj.value("device_name").toString();  
            }
            
            QString typeStr = deviceObj.value("type").toString();
            int online = deviceObj.value("online").toInt();
            int status = deviceObj.value("status").toInt();
            
            qDebug() << "  设备：" << deviceName << "ID：" << deviceId << "类型：" << typeStr;
            
            // 如果设备名为空，使用设备ID作为默认名称
            if (deviceName.isEmpty()) {
                deviceName = QString("设备_%1").arg(deviceId);
                qDebug() << "    警告：设备名为空，使用默认名称：" << deviceName;
            }
            
            // 转换设备类型（兼容大小写）
            QString typeUpper = typeStr.toUpper();
            DeviceType deviceType = DeviceType::UNKNOWN;
            if (typeUpper == "LIGHT") deviceType = DeviceType::LIGHT;
            else if (typeUpper == "FAN") deviceType = DeviceType::FAN;
            else if (typeUpper == "CAMERA") deviceType = DeviceType::CAMERA;
            else if (typeUpper == "AIR_CONDITIONER" || typeUpper == "AIRCONDITIONER") deviceType = DeviceType::AIR_CONDITIONER;
            else if (typeUpper == "TEMP_HUMIDITY" || typeUpper == "TEMPERATURE") deviceType = DeviceType::TEMP_HUMIDITY;
            
            // 从服务器加载的设备都是已绑定的设备
            // 因为服务器只返回用户已经绑定的设备列表
            bool isBound = true;  // 登录时从服务器加载的设备自动标记为已绑定
            
            // 创建设备对象
            Device* device = new Device();
            device->setId(deviceId);
            device->setName(deviceName);
            device->setType(deviceType);
            device->setRoomId(roomName);
            device->setStatus(online ? DeviceStatus::ONLINE : DeviceStatus::OFFLINE);
            device->setIsOn(status == 1);
            device->setIsBound(isBound);  // 设置为已绑定
            
            // 同时保存到本地，以便下次扫描时识别
            saveDeviceBindStatus(deviceId, true);
            
            // 根据设备类型设置默认属性
            switch (deviceType) {
            case DeviceType::TEMP_HUMIDITY:
                // 从服务器数据中读取温湿度（value1=温度，value2=湿度）
                device->setTemperature(deviceObj.value("value1").toDouble(22.5));
                device->setHumidity(deviceObj.value("value2").toDouble(45.0));
                qDebug() << "    温度：" << device->getTemperature() << "°C, 湿度：" << device->getHumidity() << "%";
                break;
            case DeviceType::FAN:
                device->setFanSpeed(0);
                break;
            default:
                break;
            }
            
            devices.append(device);
        }
        
        // 添加到房间设备映射
        m_roomDevices[roomName] = devices;
    }
    
    // 调整布局
    ui->tabBarWidget->adjustSize();
    
    qDebug() << "房间和设备加载完成，共" << m_roomDevices.size() << "个房间";
}

