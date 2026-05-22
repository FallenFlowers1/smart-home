#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include "tcpclient.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 网络连接相关
    void onConnectButtonClicked();
    void onConnected();
    void onDisconnected();
    void onMessageReceived(const QJsonObject &json);
    void onErrorOccurred(const QString &error);
    
    // 用户认证
    void onLoginButtonClicked();
    void onTokenLoginButtonClicked();
    void onLogoutButtonClicked();
    void onRegisterButtonClicked();
    void onRegisterSubmitButtonClicked();
    void onForgetGetCodeButtonClicked();
    void onForgetResetButtonClicked();
    void onChangeGetCodeButtonClicked();
    void onChangeSubmitButtonClicked();
    void onDeleteAccountButtonClicked();
    
    // 房间管理
    void onAddRoomButtonClicked();
    void onDeleteRoomButtonClicked();
    
    // 设备管理
    void onAddDeviceButtonClicked();
    void onDeleteDeviceButtonClicked();
    void onScanDeviceButtonClicked();
    void onDeviceControlButtonClicked();
    
    // 清空日志
    void onClearLogButtonClicked();

private:
    Ui::MainWindow *ui;
    TCPClient *client_;
    QString currentToken_;
    
    void addLog(const QString &message);
    void updateConnectionStatus(bool connected);
};

#endif // MAINWINDOW_H
