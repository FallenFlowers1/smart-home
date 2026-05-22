#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDateTime>
#include <QMessageBox>
#include <QScrollBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , client_(new TCPClient(this))
{
    ui->setupUi(this);
    
    setWindowTitle("智能家居测试客户端");
    
    // 连接信号和槽
    connect(ui->btnConnect, &QPushButton::clicked, this, &MainWindow::onConnectButtonClicked);
    connect(ui->btnLogin, &QPushButton::clicked, this, &MainWindow::onLoginButtonClicked);
    connect(ui->btnTokenLogin, &QPushButton::clicked, this, &MainWindow::onTokenLoginButtonClicked);
    connect(ui->btnLogout, &QPushButton::clicked, this, &MainWindow::onLogoutButtonClicked);
    connect(ui->btnRegister, &QPushButton::clicked, this, &MainWindow::onRegisterButtonClicked);
    connect(ui->btnRegisterSubmit, &QPushButton::clicked, this, &MainWindow::onRegisterSubmitButtonClicked);
    connect(ui->btnForgetGetCode, &QPushButton::clicked, this, &MainWindow::onForgetGetCodeButtonClicked);
    connect(ui->btnForgetReset, &QPushButton::clicked, this, &MainWindow::onForgetResetButtonClicked);
    connect(ui->btnChangeGetCode, &QPushButton::clicked, this, &MainWindow::onChangeGetCodeButtonClicked);
    connect(ui->btnChangeSubmit, &QPushButton::clicked, this, &MainWindow::onChangeSubmitButtonClicked);
    connect(ui->btnDeleteAccount, &QPushButton::clicked, this, &MainWindow::onDeleteAccountButtonClicked);
    connect(ui->btnAddRoom, &QPushButton::clicked, this, &MainWindow::onAddRoomButtonClicked);
    connect(ui->btnDeleteRoom, &QPushButton::clicked, this, &MainWindow::onDeleteRoomButtonClicked);
    connect(ui->btnAddDevice, &QPushButton::clicked, this, &MainWindow::onAddDeviceButtonClicked);
    connect(ui->btnDeleteDevice, &QPushButton::clicked, this, &MainWindow::onDeleteDeviceButtonClicked);
    connect(ui->btnScanDevice, &QPushButton::clicked, this, &MainWindow::onScanDeviceButtonClicked);
    connect(ui->btnDeviceControl, &QPushButton::clicked, this, &MainWindow::onDeviceControlButtonClicked);
    connect(ui->btnClearLog, &QPushButton::clicked, this, &MainWindow::onClearLogButtonClicked);
    
    // 连接客户端信号
    connect(client_, &TCPClient::connected, this, &MainWindow::onConnected);
    connect(client_, &TCPClient::disconnected, this, &MainWindow::onDisconnected);
    connect(client_, &TCPClient::messageReceived, this, &MainWindow::onMessageReceived);
    connect(client_, &TCPClient::errorOccurred, this, &MainWindow::onErrorOccurred);
    
    // 设置默认值
    ui->editHost->setText("192.168.5.28");
    ui->editPort->setText("8888");
    ui->editUsername->setText("test@163.com");
    ui->editPassword->setText("123456");
    
    // 设置设备类型下拉框
    ui->comboDeviceType->addItem("LIGHT");
    ui->comboDeviceType->addItem("FAN");
    ui->comboDeviceType->addItem("CAMERA");
    ui->comboDeviceType->addItem("AIR_CONDITIONER");
    ui->comboDeviceType->addItem("TEMP_HUMIDITY");
    
    // 设置设备命令下拉框
    ui->comboDeviceCommand->addItem("turn_on");
    ui->comboDeviceCommand->addItem("turn_off");
    ui->comboDeviceCommand->addItem("setvalue");
    
    updateConnectionStatus(false);
    addLog("欢迎使用智能家居测试客户端");
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::addLog(const QString &message)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    ui->textLog->append(QString("[%1] %2").arg(timestamp).arg(message));
    // 自动滚动到底部
    ui->textLog->verticalScrollBar()->setValue(ui->textLog->verticalScrollBar()->maximum());
}

void MainWindow::updateConnectionStatus(bool connected)
{
    if (connected) {
        ui->lblStatus->setText("状态: 已连接");
        ui->lblStatus->setStyleSheet("color: green;");
        ui->btnConnect->setText("断开连接");
    } else {
        ui->lblStatus->setText("状态: 未连接");
        ui->lblStatus->setStyleSheet("color: red;");
        ui->btnConnect->setText("连接服务器");
    }
}

void MainWindow::onConnectButtonClicked()
{
    if (client_->isConnected()) {
        client_->disconnectFromServer();
    } else {
        QString host = ui->editHost->text();
        quint16 port = ui->editPort->text().toUShort();
        client_->connectToServer(host, port);
        addLog(QString("正在连接到 %1:%2...").arg(host).arg(port));
    }
}

void MainWindow::onConnected()
{
    updateConnectionStatus(true);
    addLog("成功连接到服务器");
}

void MainWindow::onDisconnected()
{
    updateConnectionStatus(false);
    addLog("已断开连接");
}

void MainWindow::onMessageReceived(const QJsonObject &json)
{
    // 格式化JSON显示
    QJsonDocument doc(json);
    QString jsonStr = doc.toJson(QJsonDocument::Indented);
    
    // 添加分隔线和标题
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(0, 128, 255)); // 蓝色
    ui->textLog->append("📥 收到服务器响应:");
    ui->textLog->setTextColor(QColor(0, 0, 0)); // 恢复黑色
    
    // 显示格式化的JSON
    ui->textLog->setTextColor(QColor(64, 64, 64)); // 深灰色
    ui->textLog->append(jsonStr);
    ui->textLog->setTextColor(QColor(0, 0, 0)); // 恢复黑色
    
    // 处理Token
    if (json.contains("token")) {
        currentToken_ = json["token"].toString();
        ui->textLog->setTextColor(QColor(0, 150, 0)); // 绿色
        ui->textLog->append("🔑 Token已保存: " + currentToken_.left(30) + "...");
        ui->textLog->setTextColor(QColor(0, 0, 0));
    }
    
    // 处理登录响应
    if (json.contains("rooms")) {
        QJsonArray rooms = json["rooms"].toArray();
        ui->textLog->setTextColor(QColor(0, 150, 0));
        ui->textLog->append(QString("🏠 收到 %1 个房间信息").arg(rooms.size()));
        
        // 显示每个房间的详细信息
        for (int i = 0; i < rooms.size(); ++i) {
            QJsonObject room = rooms[i].toObject();
            QString roomname = room["roomname"].toString();
            QString roomtype = room["type"].toString();
            QJsonArray devices = room["devices"].toArray();
            ui->textLog->append(QString("  ├─ 房间 %1: %2 (%3), 设备数: %4")
                .arg(i+1).arg(roomname).arg(roomtype).arg(devices.size()));
        }
        ui->textLog->setTextColor(QColor(0, 0, 0));
    }
    
    // 处理设备扫描响应
    if (json.contains("data") && json["data"].isArray()) {
        QJsonArray devices = json["data"].toArray();
        if (devices.size() > 0) {
            ui->textLog->setTextColor(QColor(0, 150, 0));
            ui->textLog->append(QString("📱 扫描到 %1 个设备:").arg(devices.size()));
            for (int i = 0; i < devices.size(); ++i) {
                QJsonObject device = devices[i].toObject();
                QString deviceid = device["deviceid"].toString();
                QString devicename = device["devicename"].toString();
                QString type = device["type"].toString();
                int online = device["online"].toInt();
                ui->textLog->append(QString("  ├─ [%1] %2 (%3) - %4")
                    .arg(deviceid).arg(devicename).arg(type)
                    .arg(online ? "在线" : "离线"));
            }
            ui->textLog->setTextColor(QColor(0, 0, 0));
        }
    }
    
    // 显示响应状态
    if (json.contains("code")) {
        int code = json.value("code").toInt();
        QString msg = json.value("message").toString();
        
        if (code == 200) {
            ui->textLog->setTextColor(QColor(0, 150, 0)); // 绿色
            ui->textLog->append("✅ 成功: " + msg);
        } else {
            ui->textLog->setTextColor(QColor(200, 0, 0)); // 红色
            ui->textLog->append("❌ 错误 [" + QString::number(code) + "]: " + msg);
        }
        ui->textLog->setTextColor(QColor(0, 0, 0));
    }
    
    ui->textLog->append(""); // 空行
    ui->textLog->verticalScrollBar()->setValue(ui->textLog->verticalScrollBar()->maximum());
}

void MainWindow::onErrorOccurred(const QString &error)
{
    addLog("错误: " + error);
}

void MainWindow::onLoginButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    QString username = ui->editUsername->text();
    QString password = ui->editPassword->text();
    
    if (username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "警告", "用户名和密码不能为空");
        return;
    }
    
    // Base64编码密码
    QString base64Password = password.toUtf8().toBase64();
    
    QJsonObject json;
    json["type"] = "0xAA";
    json["user"] = "logging";
    json["username"] = username;
    json["password"] = base64Password;
    
    // 显示发送的数据
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0)); // 橙色
    ui->textLog->append("📤 发送登录请求:");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onRegisterButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    QString username = ui->editUsername->text();
    QString password = ui->editPassword->text();
    
    if (username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "警告", "用户名和密码不能为空");
        return;
    }
    
    QJsonObject json;
    json["user"] = "register";
    json["username"] = username;
    json["password"] = password; // 注册第一步用明文
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 发送注册请求（获取验证码）:");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onRegisterSubmitButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    QString username = ui->editUsername->text();
    QString password = ui->editPassword->text();
    QString verifyCode = ui->editVerifyCode->text();
    
    if (username.isEmpty() || password.isEmpty() || verifyCode.isEmpty()) {
        QMessageBox::warning(this, "警告", "用户名、密码和验证码不能为空");
        return;
    }
    
    // Base64编码密码
    QString base64Password = password.toUtf8().toBase64();
    
    QJsonObject json;
    json["user"] = "identify";
    json["username"] = username;
    json["password"] = base64Password;
    json["identify"] = verifyCode;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 提交注册（验证码）:");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onAddRoomButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    if (currentToken_.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先登录");
        return;
    }
    
    QString roomname = ui->editRoomName->text();
    QString roomtype = ui->editRoomType->text();
    
    if (roomname.isEmpty() || roomtype.isEmpty()) {
        QMessageBox::warning(this, "警告", "房间名称和类型不能为空");
        return;
    }
    
    QJsonObject json;
    json["room"] = "roomadd";
    json["token"] = currentToken_;
    json["roomname"] = roomname;
    json["type"] = roomtype;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 添加房间: " + roomname + " (" + roomtype + ")");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onDeleteRoomButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    if (currentToken_.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先登录");
        return;
    }
    
    QString roomname = ui->editRoomName->text();
    
    if (roomname.isEmpty()) {
        QMessageBox::warning(this, "警告", "房间名称不能为空");
        return;
    }
    
    QJsonObject json;
    json["room"] = "roomdelete";
    json["token"] = currentToken_;
    json["roomname"] = roomname;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 删除房间: " + roomname);
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onAddDeviceButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    if (currentToken_.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先登录");
        return;
    }
    
    QString roomname = ui->editDeviceRoom->text();
    QString deviceid = ui->editDeviceId->text();
    QString devicename = ui->editDeviceName->text();
    QString devicetype = ui->comboDeviceType->currentText();
    
    if (roomname.isEmpty() || deviceid.isEmpty() || devicename.isEmpty()) {
        QMessageBox::warning(this, "警告", "房间名、设备ID和设备名称不能为空");
        return;
    }
    
    QJsonObject json;
    json["device"] = "deviceadd";
    json["token"] = currentToken_;
    json["roomname"] = roomname;
    json["deviceid"] = deviceid;
    json["devicename"] = devicename;
    json["type"] = devicetype;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 添加设备: " + devicename);
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onDeleteDeviceButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    if (currentToken_.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先登录");
        return;
    }
    
    QString deviceid = ui->editDeviceId->text();
    
    if (deviceid.isEmpty()) {
        QMessageBox::warning(this, "警告", "设备ID不能为空");
        return;
    }
    
    QJsonObject json;
    json["device"] = "devicedelete";
    json["token"] = currentToken_;
    json["deviceid"] = deviceid;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 删除设备: " + deviceid);
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onScanDeviceButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    if (currentToken_.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先登录");
        return;
    }
    
    QJsonObject json;
    json["device"] = "devicescan";
    json["token"] = currentToken_;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 扫描设备...");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onDeviceControlButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    if (currentToken_.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先登录");
        return;
    }
    
    QString deviceid = ui->editControlDeviceId->text();
    QString command = ui->comboDeviceCommand->currentText();
    QString value1 = ui->editControlValue1->text();
    QString value2 = ui->editControlValue2->text();
    
    if (deviceid.isEmpty()) {
        QMessageBox::warning(this, "警告", "设备ID不能为空");
        return;
    }
    
    QJsonObject json;
    json["device"] = "devicecontrol";
    json["token"] = currentToken_;
    json["deviceid"] = deviceid;
    json["command"] = command;
    json["value1"] = value1.isEmpty() ? "0" : value1;
    json["value2"] = value2.isEmpty() ? "0" : value2;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append(QString("📤 控制设备 %1: %2").arg(deviceid).arg(command));
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onClearLogButtonClicked()
{
    ui->textLog->clear();
    addLog("日志已清空");
}

void MainWindow::onTokenLoginButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    if (currentToken_.isEmpty()) {
        QMessageBox::warning(this, "警告", "没有可用的Token，请先使用账号密码登录");
        return;
    }
    
    QJsonObject json;
    json["user"] = "tokenlogin";
    json["token"] = currentToken_;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 Token自动登录:");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onLogoutButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    if (currentToken_.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先登录");
        return;
    }
    
    QJsonObject json;
    json["user"] = "logout";
    json["token"] = currentToken_;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 退出登录:");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onForgetGetCodeButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    QString email = ui->editForgetEmail->text();
    
    if (email.isEmpty()) {
        QMessageBox::warning(this, "警告", "邮箱不能为空");
        return;
    }
    
    QJsonObject json;
    json["user"] = "forget";
    json["username"] = email;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 忘记密码 - 获取验证码:");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onForgetResetButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    QString email = ui->editForgetEmail->text();
    QString password = ui->editForgetPassword->text();
    QString code = ui->editForgetCode->text();
    
    if (email.isEmpty() || password.isEmpty() || code.isEmpty()) {
        QMessageBox::warning(this, "警告", "邮箱、新密码和验证码不能为空");
        return;
    }
    
    // Base64编码密码
    QString base64Password = password.toUtf8().toBase64();
    
    QJsonObject json;
    json["user"] = "forgetchange";
    json["username"] = email;
    json["newpassword"] = base64Password;  // 注意：服务器期望的字段名是 newpassword，不是 password
    json["identify"] = code;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 忘记密码 - 重置密码:");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onChangeGetCodeButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    QString email = ui->editChangeEmail->text();
    
    if (email.isEmpty()) {
        QMessageBox::warning(this, "警告", "邮箱不能为空");
        return;
    }
    
    QJsonObject json;
    json["user"] = "change";
    json["username"] = email;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 修改密码 - 获取验证码:");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onChangeSubmitButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    QString email = ui->editChangeEmail->text();
    QString password = ui->editChangePassword->text();
    QString code = ui->editChangeCode->text();
    
    if (email.isEmpty() || password.isEmpty() || code.isEmpty()) {
        QMessageBox::warning(this, "警告", "邮箱、新密码和验证码不能为空");
        return;
    }
    
    // Base64编码密码
    QString base64Password = password.toUtf8().toBase64();
    
    QJsonObject json;
    json["user"] = "changeidentify";
    json["username"] = email;
    json["newpassword"] = base64Password;  // 注意：服务器期望的字段名是 newpassword，不是 password
    json["identify"] = code;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 修改密码 - 提交修改:");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}

void MainWindow::onDeleteAccountButtonClicked()
{
    if (!client_->isConnected()) {
        QMessageBox::warning(this, "警告", "请先连接服务器");
        return;
    }
    
    if (currentToken_.isEmpty()) {
        QMessageBox::warning(this, "警告", "请先登录");
        return;
    }
    
    QString email = ui->editDeleteEmail->text();
    QString password = ui->editDeletePassword->text();
    
    if (email.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "警告", "邮箱和密码不能为空");
        return;
    }
    
    // 二次确认
    QMessageBox::StandardButton reply;
    reply = QMessageBox::warning(this, "警告", 
                                  "注销账号将删除所有数据且不可恢复！\n确定要继续吗？",
                                  QMessageBox::Yes | QMessageBox::No);
    
    if (reply != QMessageBox::Yes) {
        return;
    }
    
    // Base64编码密码
    QString base64Password = password.toUtf8().toBase64();
    
    QJsonObject json;
    json["user"] = "writeoff";
    json["username"] = email;
    json["token"] = currentToken_;
    json["password"] = base64Password;
    
    ui->textLog->append("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━");
    ui->textLog->setTextColor(QColor(255, 140, 0));
    ui->textLog->append("📤 注销账号:");
    ui->textLog->setTextColor(QColor(64, 64, 64));
    ui->textLog->append(QString(QJsonDocument(json).toJson(QJsonDocument::Indented)));
    ui->textLog->setTextColor(QColor(0, 0, 0));
    ui->textLog->append("");
    
    client_->sendJsonData(json);
}
