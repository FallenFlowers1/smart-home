#pragma once

#include <QtWidgets/QWidget>
#include "Core/Network/NetworkManager.h"
#include <QJsonArray>
#include <QThread>

namespace Ui {
    class LoginWidgetClass;
}

class LoginWidget : public QWidget
{
    Q_OBJECT

public:
    LoginWidget(NetworkManager* networkManager, QThread* networkThread, QWidget *parent = nullptr);
    ~LoginWidget();
    
    // 公共成员变量（用于与 main.cpp 共享）
    NetworkManager* networkManager; 
    QThread* networkThread;
    
    // 公共辅助函数
    void setupConnections(); // 建立信号槽连接（public，以便退出登录后重新连接）
    bool userNameIsNumber(const QString &str);
    bool isEmail(const QString& str);
    
    // 公共成员变量（用于请求管理）
    QJsonObject pendingLoginRequest;
    
    // 存储登录成功后的用户信息
    QString m_loginUsername;
    QString m_loginUserKey;
    QString m_loginPassword;
    QJsonArray m_loginRooms;
    
    // Token 管理相关函数
    void saveToken(const QString& username, const QString& token);
    QString loadToken(QString& outUsername);
    void clearToken();
    void tryAutoLogin();

signals:
    void loginSuccess(const QString& username, const QString& userKey, const QString& password, const QJsonArray& rooms);

private slots:
	void onLoginClicked(); // 登录按钮点击槽函数
	void onRegisterClicked(); //注册按钮点击槽函数
	void onForgotClicked(); // 忘记密码点击槽函数

	void onNetworkConnected(); //网络连接槽函数
	void onNetworkDisconnected(); //断开网络连接槽函数
	void onNetworkDataReceived(const QJsonObject& data); //接收网络数据槽函数
	void onNetworkError(const QString& error); //网络错误槽函数
	

private:
    Ui::LoginWidgetClass *ui;
    
    enum RequestType
    {
        REQUEST_NONE,
        REQUEST_LOGIN,
        REQUEST_TOKEN_LOGIN
    };
    
    RequestType currentRequest;
    
    void handleLoginResponse(bool isSuccess, const QString& error);
    void resetButtonStates();
    void loadStyleSheet();
};

