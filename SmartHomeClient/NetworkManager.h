#pragma once
#include <QTcpSocket>
#include <QObject>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSettings>
#include <QTimer>

class NetworkManager : public QObject
{
	Q_OBJECT
public:
	NetworkManager(QObject* parent = nullptr);
	~NetworkManager();
	
	// 基础网络功能
	void connectToServer(const QString& ip, quint16 port); // 连接到服务器（指定IP和端口）
	void connectToServer(); // 连接到服务器（使用配置文件中的IP和端口）
	void disconnectFromServer(); // 断开连接
	void sendMessage(const QJsonObject& message); // 发送JSON消息
	bool isConnected() const; // 检查连接状态
	QByteArray addHeaderAndLength(const QByteArray& jsonData); // 添加包头标识和数据长度
	
	// 长连接管理
	void setUserToken(const QString& token); // 设置用户Token（登录成功后调用）

	// 用户相关请求（登录、注册、获取验证码已在各自Widget中处理）
	void requestLogout(const QString& username, const QString& userKey); // 退出登录
	void requestCancelAccount(const QString& username, const QString& userKey, const QString& userpassword); // 注销账号
	void requestResetPassword(const QString& email, const QString& newPassword, const QString& verifyCode); // 重置密码
	
	// 修改密码
	void requestChangePasswordCode(const QString& email); // 请求修改密码验证码
	void requestChangePassword(const QString& email, const QString& newPassword, const QString& verifyCode); // 修改密码
	
	// 房间管理
	void requestAddRoom(const QString& token, const QString& roomname, const QString& type); // 添加房间
	void requestDeleteRoom(const QString& token, const QString& roomname); // 删除房间
	
	// 设备管理
	void requestAddDevice(const QString& token, const QString& roomname, const QString& deviceid, 
	                      const QString& devicename, const QString& type); // 添加设备
	void requestDeleteDevice(const QString& token, const QString& deviceid); // 删除设备
	void requestDeviceScan(const QString& token); // 扫描设备
	
	// 设备控制
	void requestDeviceControl(const QString& token, const QString& deviceid, bool isOn); // 设备开关控制
	void requestFanSpeedControl(const QString& token, const QString& deviceid, int speed); // 风扇速度控制

signals:
	// 基础网络信号
	void connected(); // 连接成功信号
	void disconnected(); // 断开连接信号
	void dataReceived(const QJsonObject& message); // 接收到数据的通用信号
	void errorOccurred(const QString& error); // 错误发生
	
	// 特定响应信号（主界面需要的）
	void logoutResponse(bool success, const QString& message); // 退出登录响应
	void cancelAccountResponse(bool success, const QString& message); // 注销账号响应
	void resetPasswordResponse(bool success, const QString& message); // 重置密码响应
	void changePasswordCodeResponse(bool success, const QString& message); // 修改密码验证码响应
	void changePasswordResponse(bool success, const QString& message); // 修改密码响应
	void userListReceived(const QJsonArray& userList); // 用户列表接收
	
	// 房间管理响应信号
	void addRoomResponse(bool success, const QString& message); // 添加房间响应
	void deleteRoomResponse(bool success, const QString& message); // 删除房间响应
	
	// 设备管理响应信号
	void addDeviceResponse(bool success, const QString& message); // 添加设备响应
	void deleteDeviceResponse(bool success, const QString& message); // 删除设备响应
	void deviceScanResponse(bool success, const QString& message, const QJsonArray& devices); // 设备扫描响应
	
	// 设备控制响应信号
	void deviceControlResponse(bool success, const QString& deviceid, const QString& message); // 设备开关控制响应
	void fanSpeedControlResponse(bool success, const QString& deviceid, int speed, const QString& message); // 风扇速度控制响应
	
	// 设备状态实时更新信号（温湿度等）
	void deviceStatusUpdate(const QJsonObject& statusData); // 设备状态更新（服务器主动推送）
	
	// 账号被踢下线信号
	void accountKickedOut(const QString& reason); // 账号在其他地方登录

private slots:
	void onConnected();
	void onDisConnected();
	void onReadyRead();
	void onErrorOccurred(QAbstractSocket::SocketError error);
	void attemptReconnect(); // 尝试重连

private:
	// 加密相关方法
	QByteArray encryptData(const QByteArray& plaintext); // AES-256-GCM加密
	QByteArray decryptData(const QByteArray& encryptedData); // AES-256-GCM解密
	void hexStringToBytes(const QString& hexStr, unsigned char* bytes, int length); // 十六进制字符串转字节数组
	
	QTcpSocket* socket; // TCP套接字指针
	QString serverIP; // 服务器IP
	quint16 serverPort; // 端口号
	QString m_encryptionKey; // AES加密密钥（十六进制字符串）
	bool m_encryptionEnabled; // 是否启用加密
	
	// 长连接管理
	QString m_userToken; // 用户Token（登录后保存）
	QTimer* m_reconnectTimer; // 重连定时器
	bool m_isManualDisconnect; // 是否手动断开连接
	int m_reconnectAttempts; // 重连尝试次数
	
	// 私有方法
	void sendTokenLogin(); // 发送tokenlogin包
};

