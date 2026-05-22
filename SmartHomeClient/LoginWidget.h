#pragma once

#include <QtWidgets/QWidget>
#include "NetworkManager.h"
#include <QJsonArray>
namespace Ui {
    class LoginWidgetClass;
}

class LoginWidget : public QWidget
{
    Q_OBJECT

public:
    LoginWidget(QWidget *parent = nullptr);
    ~LoginWidget();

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
		REQUEST_TOKEN_LOGIN  // Token自动登录
	};

	RequestType currentRequest; 

	void handleLoginResponse(bool isSuccess, const QString& error);//获取登录响应处理
	void resetButtonStates(); // 重置所有按钮状态

	void setupConnections(); // 建立信号槽连接
	void loadStyleSheet();   // 样式表加载

public:  
	NetworkManager* networkManager; 
	bool userNameIsNumber(const QString &str);
	bool isEmail(const QString& str); //验证邮箱格式
	QJsonObject pendingLoginRequest; //  保存待发送的登录请求
	
	// 存储登录成功后的用户信息
	QString m_loginUsername;  // 登录的用户名
	QString m_loginUserKey;   // 服务器返回的用户密钥
	QString m_loginPassword;  // 登录的密码（用于注销验证）
	QJsonArray m_loginRooms;  // 服务器返回的房间和设备数据

	// Token 管理相关函数
	void saveToken(const QString& username, const QString& token);  // 保存token到本地
	QString loadToken(QString& outUsername);  // 从本地读取token
	void clearToken();  // 清除本地保存的token
	void tryAutoLogin();  // 尝试使用保存的token自动登录
};

