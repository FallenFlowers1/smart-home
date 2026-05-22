#pragma once
#include <QtWidgets/QWidget>
#include "Core/Network/NetworkManager.h"
#include <QTimer>

namespace Ui {
    class ForgotPasswordWidgetClass;
}

class ForgotPasswordWidget : public QWidget
{
    Q_OBJECT

public:
    // 模式枚举
    enum Mode {
        MODE_FORGOT_PASSWORD,  // 忘记密码模式
        MODE_CHANGE_PASSWORD   // 修改密码模式
    };

    // 构造函数：mode=模式，email=邮箱（修改密码时使用）
    ForgotPasswordWidget(Mode mode = MODE_FORGOT_PASSWORD, const QString& email = "", QWidget* parent = nullptr);
    ~ForgotPasswordWidget();

signals:
    void returnToLogin();  // 返回登录界面信号

private slots:
    void onGetCodeClicked();
    void onResetPasswordClicked();
    void onReturnLoginClicked();

    void onNetworkConnected();
    void onNetworkDisconnected();
    void onNetworkDataReceived(const QJsonObject& data);
    void onNetworkError(const QString& error);

    void onCountdownTimeout();

private:
    void setupConnections();
    void loadStyleSheet();
    bool validateInput();
    bool isEmail(const QString& str);

	void handleGetCodeResponse(bool isSuccess, const QString& error);
	void handleResetPasswordResponse(bool isSuccess, const QString& error);
    void resetButtonStates();

    Ui::ForgotPasswordWidgetClass* ui;
    NetworkManager* networkManager;
    QTimer* countdownTimer;
    int countdown;
    QJsonObject pendingForgotRequest;

    enum RequestType {
        REQUEST_NONE,
        REQUEST_GET_CODE,
        REQUEST_RESET_PASSWORD
    };
    RequestType currentRequest;
    
    Mode m_mode;  // 当前模式
    QString m_email;  // 邮箱（修改密码模式使用）
};