#pragma execution_character_set("utf-8")
#include "ForgotPasswordWidget.h"
#include "ui_ForgotPasswordWidget.h"
#include "LoginWidget.h"
#include <QMessageBox>
#include <QFile>
#include <QDebug>
#include <QJsonObject>
#include <QJsonDocument>

ForgotPasswordWidget::ForgotPasswordWidget(Mode mode, const QString& email, QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::ForgotPasswordWidgetClass)
    , currentRequest(REQUEST_NONE)
    , m_mode(mode)
    , m_email(email)
{
    ui->setupUi(this);

    // 窗口关闭时自动删除，避免内存泄漏
    setAttribute(Qt::WA_DeleteOnClose);

    // 初始化网络管理器
    networkManager = new NetworkManager(this);

    // 初始化倒计时定时器
    countdownTimer = new QTimer(this);
    countdown = 5; // 5秒倒计时

    // 设置窗口属性
    setFixedSize(400, 700);
    
    // 根据模式设置窗口标题和UI
    if (m_mode == MODE_CHANGE_PASSWORD) {
        setWindowTitle("修改密码");
        ui->label_title->setText("修改密码");  // 如果UI中有标题label
        
        // 自动填入邮箱并禁用
        if (!m_email.isEmpty()) {
            ui->lineEdit_email->setText(m_email);
            ui->lineEdit_email->setEnabled(false);  // 禁用邮箱输入框
            ui->lineEdit_email->setStyleSheet("QLineEdit { background-color: #f0f0f0; }");  // 灰色背景
        }
        
        // 修改返回按钮文本
        ui->btn_returnLogin->setText("返回");
        
        qDebug() << "修改密码模式，邮箱：" << m_email;
    } else {
        setWindowTitle("找回密码");
        qDebug() << "忘记密码模式";
    }

    // 加载样式表
    loadStyleSheet();

    // 建立信号槽连接
    setupConnections();
}

ForgotPasswordWidget::~ForgotPasswordWidget()
{
    // 停止定时器
    if (countdownTimer && countdownTimer->isActive()) {
        countdownTimer->stop();
    }

    // 释放UI资源
    delete ui;

    // 断开网络连接
    if (networkManager) {
        networkManager->disconnectFromServer();
        networkManager->disconnect();
    }
}

void ForgotPasswordWidget::loadStyleSheet()
{
    // 复用注册页面的样式表
    QFile file(":/ForgotPasswordWidget/ForgotPassword_style.qss");
    if (file.open(QFile::ReadOnly)) {
        QString styleSheet = QLatin1String(file.readAll());
        setStyleSheet(styleSheet);
        file.close();
        qDebug() << "样式表加载成功！";
    }
    else {
        qDebug() << "样式表加载失败！";
    }
}

void ForgotPasswordWidget::setupConnections()
{
    // 按钮信号槽连接
    connect(ui->btn_getCode, &QPushButton::clicked, this, &ForgotPasswordWidget::onGetCodeClicked);
    connect(ui->btn_resetPassword, &QPushButton::clicked, this, &ForgotPasswordWidget::onResetPasswordClicked);
    connect(ui->btn_returnLogin, &QPushButton::clicked, this, &ForgotPasswordWidget::onReturnLoginClicked);
    
    // 倒计时定时器
    connect(countdownTimer, &QTimer::timeout, this, &ForgotPasswordWidget::onCountdownTimeout);
    
    // 网络管理器信号槽
    if (networkManager) {
        connect(networkManager, &NetworkManager::connected, this, &ForgotPasswordWidget::onNetworkConnected);
        connect(networkManager, &NetworkManager::dataReceived, this, &ForgotPasswordWidget::onNetworkDataReceived);
        connect(networkManager, &NetworkManager::disconnected, this, &ForgotPasswordWidget::onNetworkDisconnected);
        connect(networkManager, &NetworkManager::errorOccurred, this, &ForgotPasswordWidget::onNetworkError);
    }
}
//点击获取验证码按钮
void ForgotPasswordWidget::onGetCodeClicked()
{
    const QString Email = ui->lineEdit_email->text().trimmed();
    //输入格式验证
    if (!isEmail(Email))
    {
        QMessageBox::warning(this, "提示", "请输入正确的邮箱！");
        return;
    }

    ui->btn_getCode->setEnabled(false); //禁用按钮
    countdown = 5; //重置倒计时
    ui->btn_getCode->setText(QString("重新获取(%1s)").arg(countdown));
    countdownTimer->start(1000); //启动定时器，1秒间隔

	//标记当前请求类型为获取验证码
	currentRequest = REQUEST_GET_CODE;

    // 根据模式发送不同的请求
    if (m_mode == MODE_CHANGE_PASSWORD) {
        // 修改密码模式：使用 "change"
        pendingForgotRequest = QJsonObject{ {"user","change"},{"username", Email}};
        qDebug() << "【修改密码】准备发送验证码请求：" << pendingForgotRequest;
    } else {
        // 忘记密码模式：使用 "forget"
        pendingForgotRequest = QJsonObject{ {"user","forget"},{"username", Email}};
        qDebug() << "【忘记密码】准备发送验证码请求：" << pendingForgotRequest;
    }

    //  使用配置文件中的IP和端口连接
    if (!networkManager->isConnected()) {
        networkManager->connectToServer();
        // connected信号会触发onNetworkConnected()发送请求
    } else {
        //  已连接，直接发送
        qDebug() << "网络已连接，直接发送验证码请求";
        networkManager->sendMessage(pendingForgotRequest);
    }
}

//点击重置密码按钮
void ForgotPasswordWidget::onResetPasswordClicked()
{
    // 输入验证
    if (!validateInput())
    {
        return; // 输入验证失败，直接返回
    }

	const QString identify = ui->lineEdit_verificationCode->text().trimmed();
    const QString newpassword = ui->lineEdit_newPassword->text();
    const QString Email = ui->lineEdit_email->text().trimmed();

    //密码Base64编码
    const QString pwdBase64 = newpassword.toUtf8().toBase64();

	ui->btn_resetPassword->setEnabled(false);
    
    // 根据模式设置按钮文本
    if (m_mode == MODE_CHANGE_PASSWORD) {
        ui->btn_resetPassword->setText("修改中...");
    } else {
        ui->btn_resetPassword->setText("重置中...");
    }

	//标记当前请求类型为重置密码
    currentRequest = REQUEST_RESET_PASSWORD;

    // 根据模式发送不同的请求
    if (m_mode == MODE_CHANGE_PASSWORD) {
        // 修改密码模式：使用 "changeidentify"
        pendingForgotRequest = QJsonObject{ {"user","changeidentify"},{ "username",Email },{"password", pwdBase64},{"identify", identify}};
        qDebug() << "【修改密码】准备发送修改密码请求";
    } else {
        // 忘记密码模式：使用 "forgetchange"
        pendingForgotRequest = QJsonObject{ {"user","forgetchange"},{ "username",Email },{"password", pwdBase64},{"identify", identify}};
        qDebug() << "【忘记密码】准备发送重置密码请求";
    }

    qDebug() << "邮箱：" << Email;
    qDebug() << "验证码：" << identify;
    
    //  使用配置文件中的IP和端口连接
    if (!networkManager->isConnected()) {
        networkManager->connectToServer();
        // connected信号会触发onNetworkConnected()发送请求
    } else {
        //  已连接，直接发送
        qDebug() << "网络已连接，直接发送重置密码请求";
        networkManager->sendMessage(pendingForgotRequest);
    }
	qDebug() << "新密码：" << newpassword;
    qDebug() << "请求内容：" << pendingForgotRequest;

}

void ForgotPasswordWidget::onReturnLoginClicked()
{
	qDebug() << "点击返回登录按钮，发出 returnToLogin 信号";
	emit returnToLogin();  // 发出信号，让 LoginWidget 处理
    this->close();  // 关闭忘记密码窗口
}

void ForgotPasswordWidget::onNetworkConnected()
{
	//网络连接成功的逻辑
    qDebug() << "网络连接成功！";

    /*如果有待发送的注册请求*/
    if (!pendingForgotRequest.isEmpty())
    {
        networkManager->sendMessage(pendingForgotRequest);
        qDebug() << "发送请求：" << pendingForgotRequest;
        pendingForgotRequest = QJsonObject();
    }
}

void ForgotPasswordWidget::onNetworkDisconnected()
{
    //网络断开的逻辑
    qDebug() << "连接断开，尝试重连...";

    if (countdownTimer->isActive())
    {
        countdownTimer->stop();
        ui->btn_getCode->setEnabled(true);
        ui->btn_getCode->setText("获取验证码");
    }

}

void ForgotPasswordWidget::onNetworkDataReceived(const QJsonObject& data)
{
    qDebug() << "===== 收到服务器响应 =====";
    qDebug() << "完整JSON数据：" << data;

    //1. 解析响应数据
    if (!data.contains("code")) 
    {
        qDebug() << "错误：响应中缺少 code 字段";
        QMessageBox::warning(this, "错误", "服务器响应格式错误！");
        resetButtonStates(); // 恢复所有按钮状态
        return;
    }
    
	int code = data.value("code").toInt();
    QString message = data.value("message").toString();

    qDebug() << code;
    qDebug() << message;

    //判断成功还是失败
    bool isSuccess;
    if (code == 200)
    {
        isSuccess = true;
    }
    else
    {
        isSuccess = false;
    }

	//根据当前请求类型处理响应
    switch (currentRequest)
    {
        // 处理"获取验证码"的响应
    case REQUEST_GET_CODE:
        handleGetCodeResponse(isSuccess, message);
        break;

        // 处理"重置密码"的响应
    case REQUEST_RESET_PASSWORD:
        handleResetPasswordResponse(isSuccess, message);
        break;

        // 未知请求
    default:
        qDebug() << "警告：收到响应但没有无待处理请求";
        break;
    }
	// 重置当前请求类型
	currentRequest = REQUEST_NONE;
}

void ForgotPasswordWidget::onNetworkError(const QString& error)
{
    qDebug() << "===== 网络错误 =====";
    qDebug() << "错误信息：" << error;

	QMessageBox::warning(this, "错误", "网络错误：" + error);
	resetButtonStates(); // 恢复所有按钮状态
}

void ForgotPasswordWidget::onCountdownTimeout()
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

bool ForgotPasswordWidget::validateInput()
{
    // 获取所有输入框的内容
    QString email = ui->lineEdit_email->text().trimmed();
    QString verificationCode = ui->lineEdit_verificationCode->text().trimmed();
    QString newPassword = ui->lineEdit_newPassword->text();
    QString confirmPassword = ui->lineEdit_confirmPassword->text();

    // 1. 验证邮箱
    if (!isEmail(email)) {
        QMessageBox::warning(this, "提示", "请输入正确的邮箱地址！");
        return false;
    }

    // 2. 验证验证码
    if (verificationCode.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入验证码！");
        return false;
    }

    // 3. 验证新密码
    if (newPassword.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入新密码！");
        return false;
    }

    if (newPassword.length() < 6) {
        QMessageBox::warning(this, "提示", "密码长度不能少于6位！");
        return false;
    }

    // 4. 验证两次密码是否一致
    if (newPassword != confirmPassword) {
        QMessageBox::warning(this, "提示", "两次输入的密码不一致！");
        return false;
    }

    return true; // 所有验证通过
}

bool ForgotPasswordWidget::isEmail(const QString& str)
{
    if (str.isEmpty()) return false;
    if (!str.contains("@")) return false;
    int atIndex = str.indexOf("@");
    if (str.indexOf(".", atIndex) == -1) return false;

    if (atIndex == 0 || atIndex == str.size() - 1) return false;

    return true;
}

void ForgotPasswordWidget::handleGetCodeResponse(bool isSuccess, const QString& error)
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

void ForgotPasswordWidget::handleResetPasswordResponse(bool isSuccess, const QString& error)
{
    // 恢复按钮状态
    ui->btn_resetPassword->setEnabled(true);
    
    // 根据模式设置按钮文本
    if (m_mode == MODE_CHANGE_PASSWORD) {
        ui->btn_resetPassword->setText("修改密码");
    } else {
        ui->btn_resetPassword->setText("重置密码");
    }

    if (isSuccess)
    {
        // 根据模式显示不同的成功提示
        if (m_mode == MODE_CHANGE_PASSWORD) {
            qDebug() << "密码修改成功";
            QMessageBox::information(this, "提示", "密码修改成功！");
        } else {
            qDebug() << "密码重置成功";
            QMessageBox::information(this, "提示", "密码重置成功，请使用新密码登录！");
        }

        // 清空所有输入框
        ui->lineEdit_email->clear();
        ui->lineEdit_verificationCode->clear();
        ui->lineEdit_newPassword->clear();
        ui->lineEdit_confirmPassword->clear();

		// 返回上一个界面
		qDebug() << "操作成功，发出 returnToLogin 信号";
		emit returnToLogin();  // 发出信号
        this->close();  // 关闭窗口
    }
    else
    {
        // 根据模式显示不同的失败提示
        if (m_mode == MODE_CHANGE_PASSWORD) {
            qDebug() << "密码修改失败，错误信息：" << error;
            QMessageBox::warning(this, "错误", "密码修改失败：" + error);
        } else {
            qDebug() << "密码重置失败，错误信息：" << error;
            QMessageBox::warning(this, "错误", "密码重置失败：" + error);
        }
    }
}

void ForgotPasswordWidget::resetButtonStates()
{
    // 停止倒计时
    if (countdownTimer->isActive()) 
    {
        countdownTimer->stop();
    }

	// 恢复"获取验证码"按钮
    ui->btn_getCode->setEnabled(true);
    ui->btn_getCode->setText("获取验证码");

    // 恢复"重置密码"按钮
    ui->btn_resetPassword->setEnabled(true);
    ui->btn_resetPassword->setText("重置密码");

    // 清空请求
    pendingForgotRequest = QJsonObject();
    currentRequest = REQUEST_NONE;
}
