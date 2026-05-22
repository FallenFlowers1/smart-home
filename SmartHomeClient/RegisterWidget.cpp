#include "RegisterWidget.h"
#pragma execution_character_set("utf-8")
#include <QMessageBox>
#include <QFile>
#include <QDebug>
#include <QJsonObject>
#include <QJsonDocument>
#include <QCryptographicHash>
#include "LoginWidget.h"

RegisterWidget::RegisterWidget(QWidget* parent)
	: QWidget(parent)
	,ui(new Ui::RegisterWidgetClass)
	, currentRequest(REQUEST_NONE)
{
	ui->setupUi(this);

	// 设置窗口关闭时自动删除
	setAttribute(Qt::WA_DeleteOnClose);

	networkManager = new NetworkManager(this);

	setFixedSize(400, 700);
	setWindowTitle("智能家居注册");

	countdownTimer = new QTimer(this);
	countdown = 10; //初始倒计时60秒

	loadStyleSheet(); //加载样式表

	setupConnections(); //建立信号槽连接

}

RegisterWidget::~RegisterWidget()
{
	if (countdownTimer)
	{
		countdownTimer->stop();
	}

	//释放UI资源
	delete ui;

	//断开所有网络信号连接
	if (networkManager)
	{
		networkManager->disconnectFromServer();
		networkManager->disconnect(); // 断开所有信号槽连接
	}
}

void RegisterWidget::loadStyleSheet()
{
	QFile file(":/RegisterWidget/register_style.qss");
	if (file.open(QFile::ReadOnly))
	{
		QString styleSheet = QLatin1String(file.readAll()); //字节数组转换为 QString
		setStyleSheet(styleSheet); //转换后的字符串作为样式表
		file.close();
		qDebug() << "register_style.qss loaded successfully!";
	}
	else
	{
		qDebug() << "Failed to load register_style.qss!";
	}
}



void RegisterWidget::setupConnections()
{
	connect(ui->btn_getCode, &QPushButton::clicked, this, &RegisterWidget::onGetCodeClicked); //获取验证码按钮点击
	connect(ui->toolBtn_register, &QToolButton::clicked, this, &RegisterWidget::onRegisterClicked); //注册按钮点击
	connect(ui->toolBtn_returnLogin, &QToolButton::clicked, this, &RegisterWidget::onReturnLoginClicked);//返回登录按钮点击
	
	connect(countdownTimer, &QTimer::timeout, this, &RegisterWidget::onCountdownTimeout); //倒计时更新


	if (networkManager)
	{
		connect(networkManager, &NetworkManager::connected, this, &RegisterWidget::onNetworkConnected);
		connect(networkManager, &NetworkManager::dataReceived, this, &RegisterWidget::onNetworkDataReceived);
		connect(networkManager, &NetworkManager::disconnected, this, &RegisterWidget::onNetworkDisconnected);
		connect(networkManager, &NetworkManager::errorOccurred, this, &RegisterWidget::onNetworkError);
	}

}
bool RegisterWidget::isEmail(const QString& str)
{
	if (str.isEmpty()) return false;
	if (!str.contains("@")) return false;
	int atIndex = str.indexOf("@");
	if (str.indexOf(".", atIndex) == -1) return false;

	if (atIndex == 0 || atIndex == str.size() - 1) return false;

	return true;
}



bool RegisterWidget::validateInput()
{
	const QString Email = ui->lineEdit_email->text().trimmed();
	//const QString account = ui->lineEdit_account->text().trimmed();
	const QString password = ui->lineEdit_password->text();
	const QString confirmPassword = ui->lineEdit_confirmPassword->text();
	const QString verificationCode = ui->lineEdit_verificationCode->text().trimmed();

	if (!isEmail(Email))
	{
		QMessageBox::warning(this, "提示", "请输入正确的邮箱！");
		return false;
	}


	if (password.isEmpty())
	{
		QMessageBox::warning(this, "提示", "请输入密码！");
		return false;
	}

	if (password.size() < 6)
	{
		QMessageBox::warning(this, "提示", "密码长度不能少于6位！");
		return false;
	}


	if (password != confirmPassword)
	{
		QMessageBox::warning(this, "提示", "两次输入的密码不一致！");
		return false;
	}

	if (verificationCode.isEmpty())
	{
		QMessageBox::warning(this, "提示", "请输入验证码！");
		return false;
	}
	return true;
}

void RegisterWidget::handleGetCodeResponse(bool isSuccess, const QString& error)
{
	if (isSuccess)
	{
		qDebug() << "验证码发送成功";
		QMessageBox::information(this, "提示", "验证码已发送至您的邮箱！");
	}
	else
	{
		qDebug() << "验证码发送失败，错误信息：" << error;
		QMessageBox::warning(this, "错误", "验证码发送失败：" + error);

		//如果失败不需要倒计时
		if (countdownTimer->isActive())
		{
			countdownTimer->stop();
		}

		// 恢复按钮
		ui->btn_getCode->setEnabled(true);
		ui->btn_getCode->setText("获取验证码");
	}
}

void RegisterWidget::handleRegisterResponse(bool isSuccess, const QString& error)
{
	// 恢复按钮状态
	ui->toolBtn_register->setEnabled(true);

	if (isSuccess)
	{
		qDebug() << "注册成功";
		QMessageBox::information(this, "提示", "密码注册成功，请登录！");

		// 清空所有输入框
		ui->lineEdit_email->clear();
		ui->lineEdit_verificationCode->clear();
		ui->lineEdit_password->clear();
		ui->lineEdit_confirmPassword->clear();

		// 返回登录界面
		qDebug() << "注册成功，发出 returnToLogin 信号";
		emit returnToLogin();  // 发出信号，让 LoginWidget 处理
		this->close();  // 关闭注册窗口
	}
	else
	{
		qDebug() << "账户失败，错误信息：" << error;
		QMessageBox::warning(this, "错误", "账户注册失败：" + error);
	}
}

void RegisterWidget::resetButtonStates()
{
	// 停止倒计时
	if (countdownTimer->isActive())
	{
		countdownTimer->stop();
	}

	// 恢复"获取验证码"按钮
	ui->btn_getCode->setEnabled(true);
	ui->btn_getCode->setText("获取验证码");

	// 恢复"注册"按钮
	ui->toolBtn_register->setEnabled(true);

	// 清空请求
	pendingRegisterRequest = QJsonObject();
	currentRequest = REQUEST_NONE;
}
//点击获取验证码按钮
void RegisterWidget::onGetCodeClicked()
{
	const QString Email = ui->lineEdit_email->text().trimmed();
	const QString password = ui->lineEdit_password->text();
	if (!isEmail(Email))
	{
		QMessageBox::warning(this, "提示", "请输入正确的邮箱！");
		return;
	}

	ui->btn_getCode->setEnabled(false); //禁用按钮
	countdown = 5; //重置倒计时
	ui->btn_getCode->setText(QString("重新获取(%1s)").arg(countdown));
	countdownTimer->start(1000); //启动定时器，1秒间隔

	pendingRegisterRequest = QJsonObject{ {"user","register"},{"username", Email},{"password", password}};
	
	currentRequest = REQUEST_GET_CODE;

	qDebug() << "准备发送验证码请求：" << pendingRegisterRequest;

	//  使用配置文件中的IP和端口连接
	if (!networkManager->isConnected()) {
		networkManager->connectToServer();
		// connected信号会触发onNetworkConnected()发送请求
	} else {
		//  已连接，直接发送
		qDebug() << "网络已连接，直接发送验证码请求";
		networkManager->sendMessage(pendingRegisterRequest);
	}
}

//注册按钮槽函数
void RegisterWidget::onRegisterClicked()
{
	if (!validateInput())
	{
		return;
	}

	const QString Email = ui->lineEdit_email->text().trimmed();
	//const QString account = ui->lineEdit_account->text().trimmed();
	const QString password = ui->lineEdit_password->text();
	const QString verificationCode = ui->lineEdit_verificationCode->text().trimmed();

	//密码Base64编码
	const QString pwdBase64 = password.toUtf8().toBase64();

	ui->toolBtn_register->setEnabled(false);
	//构造注册请求
	pendingRegisterRequest = QJsonObject{ {"user","identify"},{"username",Email},{"password",pwdBase64},{"identify",verificationCode} };

	//标记当前请求类型为注册
	currentRequest = REQUEST_REGISTER;

	qDebug() << "准备发送注册请求：" << pendingRegisterRequest;

	//  使用配置文件中的IP和端口连接
	if (!networkManager->isConnected()) {
		networkManager->connectToServer();
		// connected信号会触发onNetworkConnected()发送请求
	} else {
		// 已连接，直接发送
		qDebug() << "网络已连接，直接发送注册请求";
		networkManager->sendMessage(pendingRegisterRequest);
	}
}

void RegisterWidget::onReturnLoginClicked()
{
	qDebug() << "点击返回登录按钮，发出 returnToLogin 信号";
	emit returnToLogin();  // 发出信号，让 LoginWidget 处理
	this->close();  // 关闭注册窗口
}


//网络相关槽函数
void RegisterWidget::onNetworkConnected()
{
	qDebug() << "网络连接成功！";

	 /*如果有待发送的注册请求*/
	if (!pendingRegisterRequest.isEmpty())
	{
		networkManager->sendMessage(pendingRegisterRequest);
		qDebug() << "发送请求：" << pendingRegisterRequest;
		pendingRegisterRequest = QJsonObject(); 
	}
}


void RegisterWidget::onNetworkDisconnected()
{
	qDebug() << "连接断开，尝试重连...";

	if (countdownTimer->isActive())
	{
		countdownTimer->stop();
		ui->btn_getCode->setEnabled(true);
		ui->btn_getCode->setText("获取验证码");
	}
}


void RegisterWidget::onNetworkDataReceived(const QJsonObject& data)
{
	
	qDebug() << "==== RegisterWidget收到服务器回复 ====";
	qDebug() << "完整JSON数据：" << data;
	
	//【过滤】忽略设备状态推送等非注册相关的消息
	if (!data.contains("code"))
	{
		// 这可能是设备状态推送(msg_type: device_status)或其他非注册响应
		// RegisterWidget 只处理注册相关的响应（包含 code 字段）
		qDebug() << "RegisterWidget: 忽略非注册响应（无code字段）";
		return;  // 静默忽略，不报错
	}

	int code = data.value("code").toInt();
	QString message = data.value("message").toString();

	bool isSuccess;
	if (code == 200)
	{
		isSuccess = true;
	}
	else
	{
		isSuccess = false;
	}

	qDebug() << "响应码：" << code;

	switch (currentRequest)
	{
	case REQUEST_GET_CODE:
		handleGetCodeResponse(isSuccess, message);
		break;
	case REQUEST_REGISTER:
		handleRegisterResponse(isSuccess, message);
		break;
	default:
		qDebug() << "警告：收到响应但没有无待处理请求";
		break;
	}

	// 重置当前请求类型
	currentRequest = REQUEST_NONE;
}

void RegisterWidget::onNetworkError(const QString& error)
{
	qDebug() << "网络错误：" << error;

	QMessageBox::warning(this, "网络错误", QString("连接失败：%1").arg(error));
	
	resetButtonStates();
}
//验证码倒计时槽函数
void RegisterWidget::onCountdownTimeout()
{
	countdown--;
	if (countdown > 0)
	{
		ui->btn_getCode->setText(QString("重新获取(%1s)").arg(countdown));
	}
	else
	{
		countdownTimer->stop();
		ui->btn_getCode->setEnabled(true);
		ui->btn_getCode->setText("获取验证码");
	}

}
