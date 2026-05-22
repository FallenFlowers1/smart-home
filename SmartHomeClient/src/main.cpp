#include "UI/Auth/LoginWidget.h"
#include "UI/Auth/RegisterWidget.h"
#include "UI/Main/MainWidget.h"
#include "Devices/Fingerprint/ModbusProtocol.h"  // Modbus协议（指纹模块）
#include "Devices/Fingerprint/FingerprintDevice.h"
#include "Devices/Fingerprint/FingerprintDialog.h"
#include "Widgets/TempHumidityGauge.h"  // 温湿度仪表盘控件
#include <QtWidgets/QApplication>
#include <QTcpSocket>
#include <QDebug>
#include <QVBoxLayout>
#include <QPushButton>
#include <QMetaObject>

// ========================================
// Modbus协议测试函数
// ========================================
void testModbus() {
    qDebug() << "";
    qDebug() << "========================================";
    qDebug() << "===   开始测试Modbus协议类          ===";
    qDebug() << "========================================";
    
    ModbusProtocol modbus;
    
    // 测试1：构建"开门"命令（写单个线圈）
    qDebug() << "\n【测试1】构建开门命令";
    QByteArray openDoorCmd = modbus.buildWriteSingleCoil(0x01, 0x0001, true);
    qDebug() << "  开门命令:" << ModbusProtocol::toHexString(openDoorCmd);
    qDebug() << "  解释: 01=设备地址, 05=功能码(写线圈), 0001=线圈地址, FF00=开门, 最后2字节=CRC";
    
    // 测试2：构建"关门"命令
    qDebug() << "\n【测试2】构建关门命令";
    QByteArray closeDoorCmd = modbus.buildWriteSingleCoil(0x01, 0x0001, false);
    qDebug() << "  关门命令:" << ModbusProtocol::toHexString(closeDoorCmd);
    
    // 测试3：构建"录入指纹"命令（写单个寄存器）
    qDebug() << "\n【测试3】构建录入指纹命令（用户ID=123）";
    QByteArray enrollCmd = modbus.buildWriteSingleRegister(0x01, 0x0010, 123);
    qDebug() << "  录入指纹命令:" << ModbusProtocol::toHexString(enrollCmd);
    qDebug() << "  解释: 01=设备地址, 06=功能码(写寄存器), 0010=寄存器地址, 007B=用户ID(123), 最后2字节=CRC";
    
    // 测试4：构建"查询指纹列表"命令（读保持寄存器）
    qDebug() << "\n【测试4】构建查询指纹列表命令（读取10个寄存器）";
    QByteArray queryCmd = modbus.buildReadHoldingRegisters(0x01, 0x0014, 10);
    qDebug() << "  查询命令:" << ModbusProtocol::toHexString(queryCmd);
    
    // 测试5：验证CRC计算
    qDebug() << "\n【测试5】CRC计算验证";
    QByteArray testData;
    testData.append(static_cast<char>(0x01));
    testData.append(static_cast<char>(0x06));
    uint16_t crc = ModbusProtocol::calculateCRC(testData);
    qDebug() << "  测试数据: 01 06";
    qDebug() << "  计算的CRC:" << QString::number(crc, 16).toUpper();
    
    // 测试6：解析模拟响应
    qDebug() << "\n【测试6】解析模拟响应帧";
    // 模拟一个成功响应：01 05 00 01 FF 00 DD FC（开门成功）
    QByteArray mockResponse;
    mockResponse.append(static_cast<char>(0x01));
    mockResponse.append(static_cast<char>(0x05));
    mockResponse.append(static_cast<char>(0x00));
    mockResponse.append(static_cast<char>(0x01));
    mockResponse.append(static_cast<char>(0xFF));
    mockResponse.append(static_cast<char>(0x00));
    mockResponse.append(static_cast<char>(0xDD));
    mockResponse.append(static_cast<char>(0xFC));
    
    QByteArray outData;
    bool parseOk = modbus.parseResponse(mockResponse, 0x01, 0x05, outData);
    if (parseOk) {
        qDebug() << "   响应解析成功！";
        qDebug() << "  数据部分:" << ModbusProtocol::toHexString(outData);
    } else {
        qDebug() << "   响应解析失败！";
    }
    
    qDebug() << "\n========================================";
    qDebug() << "===   Modbus协议测试完成            ===";
    qDebug() << "========================================";
    qDebug() << "";
}

// ========================================
// FingerprintDevice 测试函数
// ========================================
void testFingerprintDevice()
{
    qDebug() << "";
    qDebug() << "========================================";
    qDebug() << "===   测试 FingerprintDevice 类     ===";
    qDebug() << "========================================";

    // 创建指纹设备对象
    FingerprintDevice* device = new FingerprintDevice();

    //连接信号，监听设备状态
    QObject::connect(device, &FingerprintDevice::connected, []()
        {
            qDebug() << "信号：串口已连接";
        });
    
    QObject::connect(device, &FingerprintDevice::enrollStarted, []()
        {
            qDebug() << "信号：开始录入指纹";
        });

    QObject::connect(device, &FingerprintDevice::enrollFinished, []
        (int fingerprintId, bool success, const QString& message)
        {
            if (success) { qDebug() << " 信号：指纹录入成功! ID:" << fingerprintId << "消息:" << message; }
            else { qDebug() << " 信号：指纹录入失败! 消息:" << message; }
        });

    QObject::connect(device, &FingerprintDevice::doorUnlocked, []
    (bool success)
        {
            if (success) { qDebug() << "信号：门锁已打开"; }
            else { qDebug() << " 信号：开门失败"; }
        });

    QObject::connect(device, &FingerprintDevice::errorOccurred, []
    (const QString& error)
        {
        qDebug() << " 错误:" << error;
        });

    // 测试1：连接串口COM3
    qDebug() << "\n【测试1】连接串口 COM3";
    bool connected = device->connectPort("COM3", 115200);
    if (connected) 
    {
        qDebug() << "  串口连接成功";
    }
    else
    {
        qDebug() << "  串口连接失败（确保Virtual Serial Port已创建COM3）";
        delete device;
        return;
    }

    // 测试2：录入指纹
    qDebug() << "\n【测试2】录入指纹（用户ID=101，用户名=张三）";
    device->enrollFingerprint(101, "张三");
    qDebug() << "  已发送录入指纹命令，等待响应...";

    // 测试3：开门（延迟2秒执行，避免与上一个命令冲突）
    QTimer::singleShot(2000, [device]() {
        qDebug() << "\n【测试3】开门命令";
        device->unlockDoor();
        qDebug() << "  已发送开门命令，等待响应...";
        });

    // 测试4：关门（延迟4秒执行）
    QTimer::singleShot(4000, [device]() {
        qDebug() << "\n【测试4】关门命令";
        device->lockDoor();
        qDebug() << "  已发送关门命令，等待响应...";
        });

    // 清理（延迟6秒删除对象）
    QTimer::singleShot(6000, [device]() {
        qDebug() << "\n========================================";
        qDebug() << "===   FingerprintDevice 测试完成    ===";
        qDebug() << "========================================\n";
        device->deleteLater();
        });
}

// ========================================
// FingerprintDialog 界面测试
// ========================================
void testFingerprintDialog() {
    qDebug() << "";
    qDebug() << "========================================";
    qDebug() << "===   测试 FingerprintDialog 界面   ===";
    qDebug() << "========================================";

    // 创建并显示对话框
    FingerprintDialog* dialog = new FingerprintDialog();
    dialog->exec();  // 模态对话框（阻塞式显示）

    // 对话框关闭后会自动删除
    delete dialog;

    qDebug() << "FingerprintDialog 测试完成";
}



int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
   
    // ========== 测试控件（取消注释来测试） ==========
    // testFingerprintDialog();
    // testFingerprintDevice();
    // return app.exec();  // 测试时取消这行注释，并注释掉下面的代码
    // ============================================
    
    // ========================================
    // 测试模式开关：true = 跳过登录直接进入主界面（使用默认设备）
    //              false = 正常登录流程（使用服务器数据）
    // ========================================
    bool TEST_MODE = true;  // 修改这里来切换模式
    // ========================================

    // 在 main 函数中创建网络线程和管理器（不设置父对象，便于跨对象共享）
    QThread* networkThread = new QThread();
    NetworkManager* networkManager = new NetworkManager();
    
    // 打印主线程 ID
    qDebug() << "=== 主线程 ID ===" << QThread::currentThreadId();
    
    // 将网络管理器移动到子线程
    networkManager->moveToThread(networkThread);
    
    // 启动网络线程
    networkThread->start();
    qDebug() << "=== 网络线程已创建并启动 ===";
    qDebug() << "网络线程 ID:" << networkThread->currentThreadId();
    qDebug() << "NetworkManager 所在线程 ID:" << networkManager->thread()->currentThreadId();
    
    // 在网络线程中初始化 NetworkManager（使用 BlockingQueuedConnection 确保初始化完成）
    QMetaObject::invokeMethod(networkManager, "initialize", Qt::BlockingQueuedConnection);
    qDebug() << "=== NetworkManager 初始化完成 ===";

    if (TEST_MODE) {
        // ========== 测试模式：直接进入主界面 ==========
        qDebug() << "=== 测试模式：跳过登录，直接进入主界面 ===";
        
        // 使用测试用户信息
        QString testUsername = "测试用户";
        QString testUserKey = "test_token_12345";
        QString testPassword = "test123";
        
        qDebug() << "测试模式 - 用户名：" << testUsername;
        qDebug() << "测试模式 - 密钥：" << testUserKey;
        qDebug() << "测试模式 - 密钥长度：" << testUserKey.length();
        
        // 不传递房间数据（使用默认模拟设备）
        MainWidget* mainWidget = new MainWidget(testUsername, testUserKey, testPassword, 
                                                QJsonArray(), networkManager, networkThread);
        mainWidget->show();
        
        qDebug() << "测试模式主窗口已显示（使用默认设备数据）";
    }
    else {
        // ========== 正常模式：登录流程 ==========
        qDebug() << "=== 正常模式：显示登录窗口 ===";
        
        // 创建登录窗口，传入网络管理器和线程
        LoginWidget* loginWidget = new LoginWidget(networkManager, networkThread);
        MainWidget* mainWidget = nullptr;  

        // 显示登录窗口
        loginWidget->show();

        qDebug() << "=== 应用程序启动，连接登录信号 ===";
        QObject::connect(loginWidget, &LoginWidget::loginSuccess, 
            [&](const QString& username, const QString& userKey, const QString& password, const QJsonArray& rooms) {
            qDebug() << "";
            qDebug() << "main.cpp 接收到 loginSuccess 信号！";
            qDebug() << "=== 登录成功，切换到主界面 ===";
            qDebug() << "接收到用户信息 - 用户名：" << username << ", 密钥：" << userKey;
            qDebug() << "用户名长度：" << username.length() << ", 密钥长度：" << userKey.length();
            qDebug() << "房间数量：" << rooms.size();

            // 隐藏登录窗口
            loginWidget->hide();

            // 如果主窗口不存在，创建它
            if (!mainWidget) {
                qDebug() << "创建主窗口，传递用户信息、网络管理器和线程";
                mainWidget = new MainWidget(username, userKey, password, rooms, 
                                           networkManager, networkThread);  

                //监听退出登录信号
                QObject::connect(mainWidget, &MainWidget::logoutRequested, [&, loginWidget]() {
                    qDebug() << "=== 收到退出登录信号，返回登录界面 ===";

                    // 隐藏主窗口
                    mainWidget->hide();

                    // 删除主窗口
                    mainWidget->deleteLater();
                    mainWidget = nullptr;

                    // 显示登录窗口
                    loginWidget->show();
                    qDebug() << "已返回登录界面，网络资源保持连接";
                    });
            }

            mainWidget->show();
            qDebug() << "主窗口已显示";
            });
    }

    int result = app.exec();
    
    // 应用程序退出时清理网络资源
    qDebug() << "=== 应用程序退出，开始清理网络资源 ===";
    if (networkManager) 
    {
        networkManager->disconnectFromServer();
        networkManager->deleteLater();
        qDebug() << "NetworkManager 已清理";
    }
    if (networkThread) 
    {
        networkThread->quit();
        if (!networkThread->wait(3000)) 
        {
            qDebug() << "警告：网络线程未能在3秒内退出，强制终止";
            networkThread->terminate();
            networkThread->wait();
        }
        delete networkThread;
        qDebug() << "网络线程已清理";
    }
    qDebug() << "=== 应用程序正常退出 ===";
    
    return result;
}
