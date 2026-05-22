#include "FingerprintDialog.h"
#include <QInputDialog>
#include <QDebug>
#include <QFile>

//指纹管理界面类
FingerprintDialog::FingerprintDialog(QWidget* parent)
    : QDialog(parent)
    , m_device(nullptr)
{
    // 设置对话框标题和大小
    setWindowTitle("指纹识别与门锁控制系统");
    setMinimumSize(800, 600);

    // 创建设备对象
    m_device = new FingerprintDevice(this);

    // 加载样式表
    loadStyleSheet();

    // 创建UI
    setupUI();

    // 连接信号槽
    setupConnections();

    // 刷新串口列表
    refreshSerialPorts();

    qDebug() << "FingerprintDialog 已创建";
}

FingerprintDialog::~FingerprintDialog() 
{
    if (m_device && m_device->isConnected()) 
    {
        m_device->disconnectPort();
    }
    qDebug() << "FingerprintDialog 已销毁";
}

void FingerprintDialog::loadStyleSheet()
{
    QFile file(":/FingerprintDialog/resources/styles/fingerprint_style.qss");
    
    if (file.open(QFile::ReadOnly))
    {
        QString styleSheet = QLatin1String(file.readAll());
        this->setStyleSheet(styleSheet);
        file.close();
        qDebug() << "指纹识别样式加载成功";
    }
    else
    {
        qDebug() << "指纹识别样式加载失败：" << file.errorString();
    }
}
void FingerprintDialog::setupUI() 
{
    // 创建主布局
    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // ========================================
    // 1. 串口连接区域
    // ========================================
    QGroupBox* serialGroup = new QGroupBox("串口连接", this);
    QHBoxLayout* serialLayout = new QHBoxLayout(serialGroup);

    // 串口选择下拉框
    QLabel* portLabel = new QLabel("串口:", this);
    m_portComboBox = new QComboBox(this);
    m_portComboBox->setMinimumWidth(120);

    // 刷新端口按钮
    QPushButton* refreshPortsButton = new QPushButton("刷新", this);
    refreshPortsButton->setMinimumWidth(70);
    refreshPortsButton->setMaximumWidth(90);
    connect(refreshPortsButton, &QPushButton::clicked, this, &FingerprintDialog::onRefreshPortsButtonClicked);

    // 连接/断开按钮
    m_connectButton = new QPushButton("连接", this);
    m_connectButton->setObjectName("btnConnect");
    m_connectButton->setMaximumWidth(80);

    m_disconnectButton = new QPushButton("断开", this);
    m_disconnectButton->setObjectName("btnDisconnect");
    m_disconnectButton->setMaximumWidth(80);
    m_disconnectButton->setEnabled(false);

    // 状态显示
    m_statusLabel = new QLabel(" 未连接", this);
    m_statusLabel->setObjectName("statusLabel");

    // 添加到布局
    serialLayout->addWidget(portLabel);
    serialLayout->addWidget(m_portComboBox);
    serialLayout->addWidget(refreshPortsButton);
    serialLayout->addWidget(m_connectButton);
    serialLayout->addWidget(m_disconnectButton);
    serialLayout->addWidget(m_statusLabel);
    serialLayout->addStretch();

    mainLayout->addWidget(serialGroup);

    // ========================================
    // 2. 指纹列表区域
    // ========================================
    QGroupBox* fingerprintGroup = new QGroupBox("已录入指纹列表", this);
    QVBoxLayout* fingerprintLayout = new QVBoxLayout(fingerprintGroup);
    fingerprintLayout->setSpacing(10);  // 设置子控件之间的间距
    fingerprintLayout->setContentsMargins(15, 20, 15, 15);  // 设置GroupBox内边距

    // 指纹列表表格
    m_fingerprintTable = new QTableWidget(this);
    m_fingerprintTable->setColumnCount(4);
    m_fingerprintTable->setHorizontalHeaderLabels({ "用户ID", "用户名", "指纹ID", "录入时间" });
    m_fingerprintTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_fingerprintTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_fingerprintTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_fingerprintTable->horizontalHeader()->setStretchLastSection(true);
    m_fingerprintTable->setMinimumHeight(250);
    m_fingerprintTable->setMaximumHeight(300);  // 设置最大高度，确保能滚动
    

    m_fingerprintTable->verticalHeader()->setVisible(false);
    
    // 启用垂直滚动条，并设置自动显示
    m_fingerprintTable->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_fingerprintTable->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    

    m_fingerprintTable->setFocusPolicy(Qt::StrongFocus);
    m_fingerprintTable->setShowGrid(true);  // 显示网格线
    
    // 设置交替行颜色
    m_fingerprintTable->setAlternatingRowColors(false);  // 使用QSS控制

    fingerprintLayout->addWidget(m_fingerprintTable);
    
    // 添加间距，避免按钮和表格重叠
    fingerprintLayout->addSpacing(15);

    // 操作按钮
    QHBoxLayout* fingerprintButtonLayout = new QHBoxLayout();

    m_enrollButton = new QPushButton("录入指纹", this);
    m_enrollButton->setObjectName("btnEnroll");
    m_enrollButton->setEnabled(false);
    m_enrollButton->setMaximumWidth(120); 

    m_deleteButton = new QPushButton("删除指纹", this);
    m_deleteButton->setObjectName("btnDelete");
    m_deleteButton->setEnabled(false);
    m_deleteButton->setMaximumWidth(120); 

    m_refreshListButton = new QPushButton("刷新列表", this);
    m_refreshListButton->setObjectName("btnRefresh");
    m_refreshListButton->setEnabled(false);
    m_refreshListButton->setMaximumWidth(120);  

    fingerprintButtonLayout->addWidget(m_enrollButton);
    fingerprintButtonLayout->addWidget(m_deleteButton);
    fingerprintButtonLayout->addWidget(m_refreshListButton);
    fingerprintButtonLayout->addStretch();

    fingerprintLayout->addLayout(fingerprintButtonLayout);

    mainLayout->addWidget(fingerprintGroup);

    // ========================================
    // 3. 门锁控制区域
    // ========================================
    QGroupBox* doorGroup = new QGroupBox("门锁控制", this);
    QHBoxLayout* doorLayout = new QHBoxLayout(doorGroup);

    m_unlockButton = new QPushButton(" 开门", this);
    m_unlockButton->setObjectName("btnUnlock");
    m_unlockButton->setMinimumHeight(50);
    m_unlockButton->setEnabled(false);

    m_lockButton = new QPushButton(" 关门", this);
    m_lockButton->setObjectName("btnLock");
    m_lockButton->setMinimumHeight(50);
    m_lockButton->setEnabled(false);

    m_doorStatusLabel = new QLabel("门锁状态: 未知", this);
    m_doorStatusLabel->setObjectName("doorStatusLabel");

    doorLayout->addWidget(m_unlockButton);
    doorLayout->addWidget(m_lockButton);
    doorLayout->addWidget(m_doorStatusLabel);
    doorLayout->addStretch();

    mainLayout->addWidget(doorGroup);

    // ========================================
    // 4. 底部关闭按钮
    // ========================================
    QHBoxLayout* bottomLayout = new QHBoxLayout();
    bottomLayout->addStretch();

    QPushButton* closeButton = new QPushButton("关闭", this);
    closeButton->setMinimumWidth(100);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::close);

    bottomLayout->addWidget(closeButton);

    mainLayout->addLayout(bottomLayout);

    setLayout(mainLayout);
}

void FingerprintDialog::setupConnections()
{
  // ========================================
  // 按钮点击信号
  // ========================================

  // 串口连接按钮
    connect(m_connectButton, &QPushButton::clicked,
        this, &FingerprintDialog::onConnectButtonClicked);

    connect(m_disconnectButton, &QPushButton::clicked,
        this, &FingerprintDialog::onDisconnectButtonClicked);

   // 指纹操作按钮
    connect(m_enrollButton, &QPushButton::clicked,
        this, &FingerprintDialog::onEnrollButtonClicked);

    connect(m_deleteButton, &QPushButton::clicked,
        this, &FingerprintDialog::onDeleteButtonClicked);

    connect(m_refreshListButton, &QPushButton::clicked,
        this, &FingerprintDialog::onRefreshListButtonClicked);

    // 门锁控制按钮
    connect(m_unlockButton, &QPushButton::clicked,
        this, &FingerprintDialog::onUnlockButtonClicked);

    connect(m_lockButton, &QPushButton::clicked,
        this, &FingerprintDialog::onLockButtonClicked);

    // ========================================
   // 设备状态信号
   // ========================================

    // 串口连接状态
    connect(m_device, &FingerprintDevice::connected,
        this, &FingerprintDialog::onDeviceConnected);

    connect(m_device, &FingerprintDevice::disconnected,
        this, &FingerprintDialog::onDeviceDisconnected);

    connect(m_device, &FingerprintDevice::errorOccurred,
        this, &FingerprintDialog::onDeviceError);

    // 指纹操作结果
    connect(m_device, &FingerprintDevice::enrollStarted,
        this, &FingerprintDialog::onEnrollStarted);

    connect(m_device, &FingerprintDevice::enrollFinished,
        this, &FingerprintDialog::onEnrollFinished);

    connect(m_device, &FingerprintDevice::deleteFinished,
        this, &FingerprintDialog::onDeleteFinished);

    // 门锁操作结果
    connect(m_device, &FingerprintDevice::doorUnlocked,
        this, &FingerprintDialog::onDoorUnlocked);

    connect(m_device, &FingerprintDevice::doorLocked,
        this, &FingerprintDialog::onDoorLocked);
}



//清空下拉框
//获取系统中所有可用的串口（COM1, COM2, COM3）
//把串口名称添加到下拉框中
void FingerprintDialog::refreshSerialPorts() 
{
    m_portComboBox->clear();

    // 获取所有可用串口
    QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();

    // 添加到下拉框
    for (const QSerialPortInfo& port : ports) {
        m_portComboBox->addItem(port.portName());
    }

    qDebug() << "刷新串口列表，找到" << ports.size() << "个端口";
}

//获取下拉框中选中的串口名称
//调用 m_device->connectPort() 连接串口
//如果失败，弹出错误提示
void FingerprintDialog::onConnectButtonClicked()
{
    // 1. 获取用户选择的串口
    QString portName = m_portComboBox->currentText();

    if (portName.isEmpty())
    {
        QMessageBox::warning(this, "警告", "请选择串口");
    }

    //2.连接串口
    qDebug() << "尝试连接串口:" << portName;
    bool success = m_device->connectPort(portName, 115200);

    if (!success)
    {
        QMessageBox::critical(this, "错误", "串口连接失败");
    }
}

void  FingerprintDialog::onDisconnectButtonClicked()
{
    m_device->disconnectPort();
    qDebug() << "断开串口";
}

//刷新串口列表
void FingerprintDialog::onRefreshPortsButtonClicked()
{
    refreshSerialPorts();
}

//录入指纹
void FingerprintDialog::onEnrollButtonClicked()
{
    bool ok;
    int userid = QInputDialog::getInt(this, "录入指纹", "请输入用户ID：", 1, 1, 999, 1, &ok);
    if (!ok) return;

    QString userName = QInputDialog::getText(this, "录入指纹", "请输入用户名:", QLineEdit::Normal, "", &ok);
    if (!ok || userName.isEmpty()) return;
    
    // 调用设备的录入方法（重要！）
    m_device->enrollFingerprint(userid, userName);
    
    // 提示用户
    //QMessageBox::information(this, "提示", "请按压指纹（通常需要3次）");
    
    qDebug() << "发送录入指纹命令 - 用户ID:" << userid << "用户名:" << userName;
}

//删除指纹
void FingerprintDialog::onDeleteButtonClicked()
{
    //获取表格中当前选中的行
    int row = m_fingerprintTable->currentRow();
    if (row < 0)
    {
        QMessageBox::warning(this, "警告", "请选择要删除的指纹");
        return;
    }


    int fingerprintId = m_fingerprintTable->item(row, 2)->text().toInt();
    
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, 
        "确认删除", "是否确定删除?",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (reply == QMessageBox::Yes)
    {
        if (m_device)
        {
            m_device->deleteFingerprint(fingerprintId);
        }
        else 
        {
            QMessageBox::warning(this, "错误", "设备未连接，无法执行删除操作");
        }
    }
}

//刷新指纹列表
void FingerprintDialog::onRefreshListButtonClicked()
{
    updateFingerprintTable();
}

//开门
void FingerprintDialog::onUnlockButtonClicked()
{
    m_device->unlockDoor();
    qDebug() << "发送开门命令";
}

//关门
void FingerprintDialog::onLockButtonClicked()
{
    m_device->lockDoor();
    qDebug() << "发送关门命令";
}





//处理设备连接成功信号
void FingerprintDialog::onDeviceConnected() {
    qDebug() << "设备已连接";

    // 更新界面状态
    updateConnectionStatus(true);
}

//处理设备断开信号
void FingerprintDialog::onDeviceDisconnected()
{
    qDebug() << "设备未连接";

    // 更新界面状态
    updateConnectionStatus(false);
}

//处理设备错误
void FingerprintDialog::onDeviceError(const QString& error)
{
    qDebug() << "设备发生错误 + " << error;
    QMessageBox::critical(this, "设备错误", error);
}

//指纹录入开始
void FingerprintDialog::onEnrollStarted()
{
    qDebug() << "开始录入指纹，请按压指纹...";
}

//指纹录入完成
void FingerprintDialog::onEnrollFinished(int fingerprintId, bool success, const QString& message)
{
    if (success)
    {
        QMessageBox::information(this, "提示", "指纹录入完成");
        qDebug() << "指纹ID: " << fingerprintId << "消息：" << message;
        
        updateFingerprintTable();
    }

    else
    {
        QMessageBox::warning(this, "警告", "指纹录入失败");
        qDebug() << "错误信息：" << message;
    }
}


//指纹删除完成
void FingerprintDialog::onDeleteFinished(int fingerprintId, bool success, const QString& userName)
{
    if (success)
    {
        QString msg = QString("删除成功\n用户: %1\n指纹ID: %2").arg(userName).arg(fingerprintId);
        QMessageBox::information(this, "提示", msg);
        updateFingerprintTable();
    }
    else
    {
        QMessageBox::warning(this, "警告", "删除失败");
    }
}

//处理开门结果
void FingerprintDialog::onDoorUnlocked(bool success)
{
    if (success)
    {
        m_doorStatusLabel->setText("门锁状态:  已开启");
        // 设置绿色样式（示例：文字绿色，背景浅灰）
        m_doorStatusLabel->setStyleSheet("color: green; background-color: #f0f0f0; padding: 5px;");
        QMessageBox::information(this, "提示", "开门成功");
    }
    else
    {
        QMessageBox::warning(this, "警告", "开门失败");
    }
}

//处理关门结果
void FingerprintDialog::onDoorLocked(bool success)
{
    if (success)
    {
        m_doorStatusLabel->setText("门锁状态:  已锁定");
        // 设置红色样式（
        m_doorStatusLabel->setStyleSheet("color: red; padding: 5px;");
        QMessageBox::information(this, "提示", "关门成功");
    }
    else
    {
        QMessageBox::warning(this, "警告", "关门失败");
    }
}


void FingerprintDialog::updateConnectionStatus(bool connected)
{
    if (connected)
    {
        m_statusLabel->setText("已连接");
        m_statusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; }");
        
        // 启用功能按钮
         // 启用功能按钮
        m_connectButton->setEnabled(false);
        m_disconnectButton->setEnabled(true);
        m_enrollButton->setEnabled(true);
        m_deleteButton->setEnabled(true);
        m_refreshListButton->setEnabled(true);
        m_unlockButton->setEnabled(true);
        m_lockButton->setEnabled(true);
    }
    else
    {
        // 未连接
        m_statusLabel->setText("● 未连接");
        m_statusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; }");

        // 禁用功能按钮
        m_connectButton->setEnabled(true);
        m_disconnectButton->setEnabled(false);
        m_enrollButton->setEnabled(false);
        m_deleteButton->setEnabled(false);
        m_refreshListButton->setEnabled(false);
        m_unlockButton->setEnabled(false);
        m_lockButton->setEnabled(false);
    }
}

//更新指纹列表显示
void FingerprintDialog::updateFingerprintTable()
{
    //清空表格
    m_fingerprintTable->setRowCount(0);

    //从设备获取指纹列表
    QList<FingerprintInfo> list = m_device->getFingerprintList();

    //遍历列表，逐行添加到表格 第0列：用户ID  第1列：用户名  第2列：指纹ID 第3列：录入时间
    for (int i = 0; i < list.size(); i++) 
    {
        const FingerprintInfo& info = list[i];

        m_fingerprintTable->insertRow(i);
        m_fingerprintTable->setItem(i, 0, new QTableWidgetItem(QString::number(info.userId)));
        m_fingerprintTable->setItem(i, 1, new QTableWidgetItem(info.userName));
        m_fingerprintTable->setItem(i, 2, new QTableWidgetItem(QString::number(info.fingerprintId)));
        m_fingerprintTable->setItem(i, 3, new QTableWidgetItem(info.enrollTime.toString("yyyy-MM-dd HH:mm:ss")));
    }
}


