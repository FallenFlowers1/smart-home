#pragma execution_character_set("utf-8")
#include "LoginWidget.h"
#include <QMessageBox>

#include <QDebug>
#include <ui_LoginWidget.h>
#include "RegisterWidget.h"
#include "ForgotPasswordWidget.h"
#include <QFile>
#include <QSettings>  // 用于保存和读取token


LoginWidget::LoginWidget(QWidget *parent)
    : QWidget(parent)
    ,ui(new Ui::LoginWidgetClass)
    , currentRequest(REQUEST_NONE)
{
    ui->setupUi(this);

   
    networkManager =  new NetworkManager(this);

    setFixedSize(400, 700);
    setWindowTitle("智能家居登录");

    loadStyleSheet();  // 加载样式

    setupConnections();

    // 尝试使用保存的token自动登录
    tryAutoLogin();
}

LoginWidget::~LoginWidget()
{

    qDebug() << "~LoginWidget";
    delete ui;

    // 断开所有网络信号连接
    if (networkManager) {
        networkManager->disconnectFromServer();
        networkManager->disconnect(); // 断开所有信号槽连接
    }
}

void LoginWidget::loadStyleSheet()
{
    QFile file(":/LoginWidget/style.qss"); 
    if (file.open(QFile::ReadOnly)) {
        QString styleSheet = QLatin1String(file.readAll());//字节数组转换为 QString
        setStyleSheet(styleSheet); //转换后的字符串作为样式表
        file.close();
        qDebug() << "Style loaded successfully!";
    }
    else {
        qDebug() << "Failed to load style.qss!";
    }
}

bool LoginWidget::userNameIsNumber(const QString& str)
{
	bool ok = false;
    str.toLongLong(&ok);
    return ok;
}

bool LoginWidget::isEmail(const QString& str)
{
    if (str.isEmpty()) return false;
    if (!str.contains("@")) return false;
    int atPos = str.indexOf("@");
    if (str.indexOf(".", atPos) == -1) return false;

    if (atPos == 0 || atPos == str.size() - 1) return false;

    return true;
}

void LoginWidget::handleLoginResponse(bool isSuccess, const QString& error)
{
    // 恢复按钮状态
    ui->btn_login->setEnabled(true);
    ui->btn_login->setText("登录");

    if (isSuccess) {
        qDebug() << "=== 登录成功！准备切换到主界面 ===";
        qDebug() << "用户名：" << m_loginUsername;
        qDebug() << "密钥：" << m_loginUserKey;

        // 检查用户信息是否完整
        if (m_loginUsername.isEmpty()) {
            qDebug() << "错误：用户名为空！";
        }
        if (m_loginUserKey.isEmpty()) {
            qDebug() << "警告：密钥为空！";
        }

        // 保存token到本地，下次可以自动登录
        saveToken(m_loginUsername, m_loginUserKey);
        
        //  保存Token到NetworkManager，启用长连接和自动重连
        networkManager->setUserToken(m_loginUserKey);
        qDebug() << " 已将Token设置到NetworkManager，启用长连接";
        
        qDebug() << " 发送 loginSuccess 信号...";
        // 发送登录成功信号，携带用户信息（包括密码和房间数据）
        emit loginSuccess(m_loginUsername, m_loginUserKey, m_loginPassword, m_loginRooms);
        qDebug() << "loginSuccess 信号已发送，房间数量：" << m_loginRooms.size();
    }
    else 
    {
        qDebug() << "登录失败：" << error;
        QMessageBox::warning(this, "失败", error);
    }
}

void LoginWidget::resetButtonStates()
{
    ui->btn_login->setEnabled(true);
    ui->btn_login->setText("登录");

    pendingLoginRequest = QJsonObject();
    currentRequest = REQUEST_NONE;
}
void LoginWidget::setupConnections()
{
    connect(ui->btn_login, &QPushButton::clicked,this, &LoginWidget::onLoginClicked);
    connect(ui->toolBtn_register, &QToolButton::clicked,this, &LoginWidget::onRegisterClicked);
    connect(ui->toolBtn_forget, &QToolButton::clicked,this, &LoginWidget::onForgotClicked);


    if (networkManager)
    {
        connect(networkManager, &NetworkManager::connected, this, &LoginWidget::onNetworkConnected);
        connect(networkManager, &NetworkManager::dataReceived, this, &LoginWidget::onNetworkDataReceived);
        connect(networkManager, &NetworkManager::disconnected, this, &LoginWidget::onNetworkDisconnected);
        connect(networkManager, &NetworkManager::errorOccurred, this, &LoginWidget::onNetworkError);
    }

}

void LoginWidget::onLoginClicked()
{
    QString account = ui->lineEdit_account->text().trimmed();
    QString password = ui->lineEdit_password->text();

    // 验证输入
    if (account.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入账号！");
        return;
    }

    if (!isEmail(account))
    {
        QMessageBox::warning(this, "提示", "账号格式错误，请输入正确的邮箱账号！");
		return;
    }
    if (password.isEmpty()) {
        QMessageBox::warning(this, "提示", "请输入密码！");
        return;
    }

    QByteArray byteArray = password.toUtf8();
	QString pwdBase64 = byteArray.toBase64();

    // 保存用户名和密码（用于登录成功后传递给主界面）
    m_loginUsername = account;
    m_loginPassword = password;  // 保存密码

    // 保存登录信息
    pendingLoginRequest["type"] = "0xAA";
    pendingLoginRequest["user"] = "logging";  
    pendingLoginRequest["username"] = account;
    pendingLoginRequest["password"] = pwdBase64;

    //当前请求为登录请求
    currentRequest = REQUEST_LOGIN;

    qDebug() << "准备发送登录请求：" << pendingLoginRequest;

    // 使用配置文件中的IP和端口连接（只在未连接时才连接）
    if (!networkManager->isConnected()) {
        networkManager->connectToServer();
        // connected信号会触发onNetworkConnected()发送请求
    } else {
        // 已连接，直接发送
        qDebug() << "网络已连接，直接发送登录请求";
        networkManager->sendMessage(pendingLoginRequest);
    }

}


void LoginWidget::onRegisterClicked()
{
    RegisterWidget* registerWidget = new RegisterWidget(nullptr);  
    
    // 设置窗口关闭时自动删除（解决内存泄漏）
    registerWidget->setAttribute(Qt::WA_DeleteOnClose);
    
    // 连接返回登录信号
    connect(registerWidget, &RegisterWidget::returnToLogin, this, [this, registerWidget]() {
        qDebug() << "从注册界面返回登录界面";
        this->show();  // 显示登录窗口
        registerWidget->close();  // 关闭窗口（会自动调用deleteLater）
    });
    
    // 连接窗口关闭信号（用户点击X按钮或调用close()）
    connect(registerWidget, &QWidget::destroyed, this, [this]() {
        qDebug() << "注册窗口已销毁";
        this->show();  // 注册窗口关闭时，显示登录窗口
    });
    
    registerWidget->show();
    this->hide();  // 隐藏而不是关闭
}

void LoginWidget::onForgotClicked()
{
	// 使用忘记密码模式，不指定邮箱（用户手动输入）
	ForgotPasswordWidget* forgotWidget = new ForgotPasswordWidget(
		ForgotPasswordWidget::MODE_FORGOT_PASSWORD,  // 忘记密码模式
		"",  // 邮箱为空，用户手动输入
		nullptr  
	);
    
    // 设置窗口关闭时自动删除（解决内存泄漏）
    forgotWidget->setAttribute(Qt::WA_DeleteOnClose);
    
    // 连接返回登录信号
    connect(forgotWidget, &ForgotPasswordWidget::returnToLogin, this, [this, forgotWidget]() {
        qDebug() << "从忘记密码界面返回登录界面";
        this->show();  // 显示登录窗口
        forgotWidget->close();  // 关闭窗口（会自动调用deleteLater）
    });
    
    // 连接窗口关闭信号
    connect(forgotWidget, &QWidget::destroyed, this, [this]() {
        qDebug() << "忘记密码窗口已销毁";
        this->show();  // 忘记密码窗口关闭时，显示登录窗口
    });
    
    forgotWidget->show();
    this->hide();  // 隐藏而不是关闭
}

void LoginWidget::onNetworkConnected()
{
    qDebug() << "网络连接成功！";

    // 如果有待发送的登录请求，现在发送
    if (!pendingLoginRequest.isEmpty())
    {
        networkManager->sendMessage(pendingLoginRequest);
        qDebug() << "发送登录请求：" << pendingLoginRequest;
        pendingLoginRequest = QJsonObject();  // 清空
    }
}

void LoginWidget::onNetworkError(const QString& error)
{
        qDebug() << "网络错误：" << error;

        QMessageBox::warning(this, "网络错误",
            QString("连接失败：%1\n\n请检查网络连接！").arg(error));
       
        resetButtonStates();
}

void LoginWidget::onNetworkDataReceived(const QJsonObject& data)
{
    qDebug() << "==== LoginWidget收到服务器数据 ====";
    qDebug() << "完整JSON数据：" << data;

    //1. 过滤忽略设备状态推送等非登录相关的消息
    if (!data.contains("code"))
    {
        // 这可能是设备状态推送(msg_type: device_status)或其他非登录响应
        // LoginWidget 只处理登录相关的响应（包含 code 字段）
        qDebug() << "LoginWidget: 忽略非登录响应（无code字段）";
        return;  // 静默忽略，不报错
    }

    int code = data.value("code").toInt();
    QString message = data.value("message").toString();

    qDebug() << "响应码：" << code;
    qDebug() << "响应消息：" << message;

    //判断成功还是失败
    bool isSuccess;
    if (code == 200)
    {
        isSuccess = true;

        // 解析服务器返回的 token（字符串类型）
        if (data.contains("token")) {
            m_loginUserKey = data.value("token").toString();
            qDebug() << "获取到 token：" << m_loginUserKey;
            qDebug() << "token 长度：" << m_loginUserKey.length();
            qDebug() << "token 类型：" << data.value("token").type();
            
            // 验证 token 是否为空
            if (m_loginUserKey.isEmpty()) {
                qDebug() << "【警告】服务器返回的 token 是空字符串！";
                qDebug() << "token 原始值：" << data.value("token");
            }
        } else {
            qDebug() << "警告：服务器响应中没有 token 字段！";
            qDebug() << "完整响应内容：" << data;
        }

        // 解析服务器返回的房间和设备数据
        if (data.contains("rooms")) {
            m_loginRooms = data.value("rooms").toArray();
            qDebug() << "获取到房间数据，房间数量：" << m_loginRooms.size();
            
            // 打印房间信息
            for (int i = 0; i < m_loginRooms.size(); ++i) {
                QJsonObject room = m_loginRooms[i].toObject();
                QString roomName = room.value("roomname").toString();
                QJsonArray devices = room.value("devices").toArray();
                qDebug() << "  房间" << i+1 << "：" << roomName << "，设备数量：" << devices.size();
            }
        } else {
            qDebug() << "警告：服务器响应中没有 rooms 字段，将使用默认房间";
            m_loginRooms = QJsonArray();  // 空数组
        }

        qDebug() << "正在登录中";
    }
    else
    {
        isSuccess = false;
    }

    switch (currentRequest)
    {
        //处理获取登录请求的响应
    case REQUEST_LOGIN:
        handleLoginResponse(isSuccess, message);
        break;
    
    //处理 token 自动登录的响应
    case REQUEST_TOKEN_LOGIN:
        if (isSuccess) {
            qDebug() << "=== Token验证成功，自动登录 ===";
            qDebug() << "当前 m_loginUserKey：" << m_loginUserKey;
            qDebug() << "m_loginUserKey 长度：" << m_loginUserKey.length();
            
            // 如果服务器没有返回新 token，使用之前保存的 token
            if (!data.contains("token") || data.value("token").toString().isEmpty()) {
                qDebug() << "【注意】服务器未返回新 token，继续使用已保存的 token：" << m_loginUserKey;
            }
            
            handleLoginResponse(isSuccess, message);
        } else {
            qDebug() << "Token验证失败：" << message;
            // Token 失效，清除本地保存的 token
            clearToken();
            // 不显示错误，让用户正常登录
        }
        break;
    
    case REQUEST_NONE:
        qDebug() << "警告：收到响应但没有无待处理请求";
		break;
    default:
        break;
    }
    currentRequest = REQUEST_NONE;
}

void LoginWidget::onNetworkDisconnected()
{
    qDebug() << "网络连接断开！";
}

// ==================== Token 管理功能实现 ====================

// 保存 token 到本地
void LoginWidget::saveToken(const QString& username, const QString& token)
{
    if (username.isEmpty() || token.isEmpty()) {
        qDebug() << "Token 或用户名为空，不保存";
        return;
    }
    QSettings settings("SmartHome", "LoginInfo");  // 组织名、应用名
    settings.setValue("username", username);
    settings.setValue("token", token);
    settings.sync();  // 强制立即写入

    qDebug() << " Token 已保存到本地";
    qDebug() << "  用户名：" << username;
    qDebug() << "  Token长度：" << token.length();
}

// 从本地读取 token
QString LoginWidget::loadToken(QString& outUsername)
{
    QSettings settings("SmartHome", "LoginInfo");
    
    QString username = settings.value("username", "").toString();
    QString token = settings.value("token", "").toString();

    outUsername = username;  // 通过引用参数返回用户名

    if (!username.isEmpty() && !token.isEmpty()) {
        qDebug() << "从本地读取到 Token";
        qDebug() << "  用户名：" << username;
        qDebug() << "  Token长度：" << token.length();
        return token;
    }

    qDebug() << "本地没有保存的 Token";
    return QString();  // 返回空字符串
}

// 清除本地保存的 token
void LoginWidget::clearToken()
{
    QSettings settings("SmartHome", "LoginInfo");
    settings.remove("username");
    settings.remove("token");
    settings.sync();

    qDebug() << " 已清除本地保存的 Token";
}

// 尝试使用保存的 token 自动登录
void LoginWidget::tryAutoLogin()
{
    QString username;
    QString token = loadToken(username);  // 读取保存的 token

    if (token.isEmpty()) {
        qDebug() << "没有保存的 Token，需要手动登录";
        return;
    }

    qDebug() << "=== 尝试使用 Token 自动登录 ===";
    qDebug() << "用户名：" << username;

    // 保存用户名和 token（登录成功后需要用）
    m_loginUsername = username;
    m_loginUserKey = token;  // 
    // 构造 token 登录请求
    pendingLoginRequest["user"] = "tokenlogin";
    pendingLoginRequest["token"] = token;
    
    qDebug() << "自动登录 - 使用保存的 token：" << token;
    qDebug() << "自动登录 - token 长度：" << token.length();

    // 设置当前请求类型为 token 登录
    currentRequest = REQUEST_TOKEN_LOGIN;

    qDebug() << "准备发送 Token 登录请求";

    //  使用配置文件中的IP和端口连接
    if (!networkManager->isConnected()) {
        networkManager->connectToServer();
        // connected信号会触发onNetworkConnected()发送请求
    } else {
        //  已连接，直接发送
        qDebug() << "网络已连接，直接发送Token登录请求";
        networkManager->sendMessage(pendingLoginRequest);
    }
}