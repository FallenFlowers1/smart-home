#include "LoginWidget.h"
#include "RegisterWidget.h"
#include "MainWidget.h"
#include "ModbusProtocol.h"  // 添加Modbus协议头文件
#include "FingerprintDevice.h"
#include "FingerprintDialog.h"
#include "TempHumidityGauge.h"  // 温湿度仪表盘控件
#include <QtWidgets/QApplication>
#include <QIcon>
#include <QTcpSocket>
#include <QDebug>
#include <QVBoxLayout>
#include <QPushButton>
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                


int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    
    // 设置应用程序图标
    app.setWindowIcon(QIcon(":/images/Images/house2.png"));
   
    bool TEST_MODE = false;  // 切换模式
    // ========================================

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
        
        // 测试模式下创建NetworkManager
        NetworkManager* networkManager = new NetworkManager();
        
        // 不传递房间数据（使用默认模拟设备）
        MainWidget* mainWidget = new MainWidget(testUsername, testUserKey, testPassword, QJsonArray(), networkManager);
        mainWidget->show();
        
        qDebug() << "测试模式主窗口已显示（使用默认设备数据）";
    }
    else {
        // ========== 正常模式：登录流程 ==========
        qDebug() << "=== 正常模式：显示登录窗口 ===";
        
        // 创建登录窗口
        LoginWidget* loginWidget = new LoginWidget();
        MainWidget* mainWidget = nullptr;  

        // 显示登录窗口
        loginWidget->show();

        qDebug() << "=== 应用程序启动，连接登录信号 ===";
        QObject::connect(loginWidget, &LoginWidget::loginSuccess, 
            [&](const QString& username, const QString& userKey, const QString& password, const QJsonArray& rooms) {
            qDebug() << "";
            qDebug() << " main.cpp 接收到 loginSuccess 信号！";
            qDebug() << "=== 登录成功，切换到主界面 ===";
            qDebug() << "接收到用户信息 - 用户名：" << username << ", 密钥：" << userKey;
            qDebug() << "用户名长度：" << username.length() << ", 密钥长度：" << userKey.length();
            qDebug() << "房间数量：" << rooms.size();

            // 隐藏登录窗口
            loginWidget->hide();

            // 如果主窗口不存在，创建它
            if (!mainWidget) {
                qDebug() << "创建主窗口，传递用户信息和房间数据";
                mainWidget = new MainWidget(username, userKey, password, rooms, loginWidget->networkManager);  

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
                    });
            }

            
            mainWidget->show();
            qDebug() << "主窗口已显示";
            });
    }

    return app.exec();
}