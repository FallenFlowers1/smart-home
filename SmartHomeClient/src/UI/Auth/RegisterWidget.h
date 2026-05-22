#pragma once
#include <QtWidgets/QWidget>
#include "Core/Network/NetworkManager.h"
#include "ui_RegisterWidget.h"
#include <QTimer>

class RegisterWidget :
    public QWidget
{
    Q_OBJECT

public:
	RegisterWidget(QWidget* parent = nullptr);
	~RegisterWidget();

signals:
	void returnToLogin();  // 返回登录界面信号

private slots:
	void onGetCodeClicked(); //获取验证码槽函数
	void onRegisterClicked(); //ע注册按钮槽函数
	void onReturnLoginClicked(); //返回界面槽函数

	//网络槽函数
	void onNetworkConnected(); //连接槽函数
	void onNetworkDisconnected(); //断开连接槽函数
	void onNetworkDataReceived(const QJsonObject& data); //接收数据槽函数
	void onNetworkError(const QString& error); //网络错误槽函数

	//时间到触发槽函数
	void onCountdownTimeout(); 

private:
	void setupConnections(); //建立连接
	void loadStyleSheet(); //样式表
	bool validateInput(); //所有值的输入
	bool isEmail(const QString& str); //判断是否是邮箱

	void handleGetCodeResponse(bool isSuccess, const QString& error);//获取验证码响应处理
	void handleRegisterResponse(bool isSuccess, const QString& error);//注册响应处理
	void resetButtonStates();  // 重置所有按钮状态

	Ui::RegisterWidgetClass* ui;
	NetworkManager* networkManager;
	QTimer* countdownTimer; //定时器
	int countdown;//计时
	QJsonObject pendingRegisterRequest;//待发送请求

	enum RequestType {
		REQUEST_NONE,           // 无请求
		REQUEST_GET_CODE,       // 获取验证码
		REQUEST_REGISTER        // 注册账号
	};

	RequestType currentRequest; // 当前正在处理的请求类型
};





