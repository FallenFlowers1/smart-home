#include "NetworkManager.h"
#include <QNetworkProxy>
#include "FingerprintDevice.h"
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/err.h>

NetworkManager::NetworkManager(QObject* parent)
	:QObject(parent), 
	m_encryptionEnabled(true),
	m_isManualDisconnect(false),
	m_reconnectAttempts(0)
{
	socket = new QTcpSocket(this);
	socket->setProxy(QNetworkProxy::NoProxy);

	connect(socket, &QTcpSocket::connected, this, &NetworkManager::onConnected);
	connect(socket, &QTcpSocket::disconnected, this, &NetworkManager::onDisConnected);
	connect(socket, &QTcpSocket::readyRead, this, &NetworkManager::onReadyRead);
	connect(socket, &QTcpSocket::errorOccurred, this, &NetworkManager::onErrorOccurred);
	
	// 初始化重连定时器（3秒后尝试重连）
	m_reconnectTimer = new QTimer(this);
	m_reconnectTimer->setSingleShot(true);
	connect(m_reconnectTimer, &QTimer::timeout, this, &NetworkManager::attemptReconnect);
	
	// 从配置文件读取加密密钥
	QSettings settings("config.ini", QSettings::IniFormat);
	m_encryptionKey = settings.value("Security/EncryptionKey", "").toString();
	m_encryptionEnabled = settings.value("Security/EnableEncryption", true).toBool();
	
	if (m_encryptionEnabled && m_encryptionKey.isEmpty()) {
		qWarning() << "警告：加密已启用但未配置密钥！将禁用加密。";
		m_encryptionEnabled = false;
	}
	
	if (m_encryptionEnabled && m_encryptionKey.length() != 64) {
		qWarning() << "警告：加密密钥长度不正确（应为64个十六进制字符）！将禁用加密。";
		m_encryptionEnabled = false;
	}
	
	qDebug() << " NetworkManager初始化完成";
	qDebug() << "  - 加密功能：" << (m_encryptionEnabled ? "已启用" : "已禁用");
	qDebug() << "  - 心跳间隔：30秒";
	qDebug() << "  - 重连间隔：3秒";
}

NetworkManager::~NetworkManager()
{
	m_isManualDisconnect = true; // 标记为手动断开
	if (socket->state() == QAbstractSocket::ConnectedState)
	{
		socket->disconnectFromHost(); 
	}
}

/*连接到服务器（使用配置文件中的IP和端口）*/
void NetworkManager::connectToServer()
{
	// 从配置文件读取IP和端口
	QSettings settings("config.ini", QSettings::IniFormat);
	QString ip = settings.value("Network/ServerIP", "127.0.0.1").toString();
	quint16 port = settings.value("Network/ServerPort", 8888).toUInt();
	
	qDebug() << " 从配置文件读取：ServerIP=" << ip << ", ServerPort=" << port;
	
	// 调用原有的连接方法
	connectToServer(ip, port);
}

/*连接到服务器（指定IP和端口）*/
void NetworkManager::connectToServer(const QString& ip, quint16 port)
{
	// 如果已经连接到同一服务器，不需要重连
	if (socket->state() == QAbstractSocket::ConnectedState && 
	    serverIP == ip && serverPort == port)
	{
		qDebug() << "已经连接到" << ip << ":" << port << "，保持连接";
		return;
	}
	
	// 如果正在连接其他服务器，先断开
	if (socket->state() == QAbstractSocket::ConnectedState ||
		socket->state() == QAbstractSocket::ConnectingState)
	{
		qDebug() << " 检测到已有连接，先断开...";
		m_isManualDisconnect = true; // 标记为手动断开
		socket->abort();
	}

	serverIP = ip;
	serverPort = port;
	m_isManualDisconnect = false; // 标记为非手动断开
	m_reconnectAttempts = 0;
	
	qDebug() << " 正在连接服务器：" << serverIP << ":" << serverPort;
	socket->connectToHost(serverIP, serverPort);
}

void NetworkManager::disconnectFromServer()
{
	m_isManualDisconnect = true; // 标记为手动断开

	socket->disconnectFromHost(); // 断开连接
	qDebug() << " 手动断开连接";
}


bool NetworkManager::isConnected() const
{
	return socket->state() == QAbstractSocket::ConnectedState;
}

QByteArray NetworkManager::addHeaderAndLength(const QByteArray& jsonData)
{
	QByteArray result;

	// 添加包头 (0xAA)
	result.append((char)0xAA);

	// 计算JSON数据长度并添加4字节长度信息（大端模式）
	quint32 length = jsonData.length();
	result.append((char)((length >> 24) & 0xFF));
	result.append((char)((length >> 16) & 0xFF));
	result.append((char)((length >> 8) & 0xFF));
	result.append((char)(length & 0xFF));

	// 添加原始JSON数据
	result.append(jsonData);

	return result;
}

void NetworkManager::sendMessage(const QJsonObject& message)
{
	QJsonDocument doc(message);  // 1. JSON对象转为QJsonDocument
	QByteArray jsonData = doc.toJson(QJsonDocument::Compact); // 2. QJsonDocument转为JSON字符串
	
	// 打印发送的数据包信息
	qDebug() << "==== 发送数据到服务器 ====";
	qDebug() << "JSON对象：" << message;
	qDebug() << "JSON字符串：" << jsonData;
	qDebug() << "明文长度：" << jsonData.size() << "字节";
	
	QByteArray dataToSend;
	
	if (m_encryptionEnabled) {
		// 加密JSON数据
		QByteArray encrypted = encryptData(jsonData);
		if (encrypted.isEmpty()) {
			qCritical() << "加密失败，取消发送";
			return;
		}
		dataToSend = encrypted;
		qDebug() << "加密后数据长度：" << dataToSend.size() << "字节（+28字节开销）";
	} else {
		dataToSend = jsonData;
	}
	
	// 添加包头和长度
	QByteArray sendData = addHeaderAndLength(dataToSend);
	
	qDebug() << "完整数据包长度：" << sendData.size() << "字节";
	qDebug() << "数据包（十六进制）：" << sendData.left(50).toHex() << "...";
	qDebug() << "===========================";

	socket->write(sendData); // 3. 发送数据
}

void NetworkManager::onConnected()
{
	qDebug() << " 已连接到服务器：" << serverIP << ":" << serverPort;
	m_reconnectAttempts = 0; // 重置重连计数
	
	// 如果有Token，自动发送tokenlogin包
	if (!m_userToken.isEmpty()) {
		qDebug() << " 自动发送tokenlogin包";
		sendTokenLogin();	
	} else {
		qDebug() << " 未登录状态";
	}
	
	emit connected(); // 通知外部
}

void NetworkManager::onDisConnected()
{
	qDebug() << " 与服务器断开连接";
	
	// 如果不是手动断开，尝试自动重连
	if (!m_isManualDisconnect && !m_userToken.isEmpty()) {
		qDebug() << " 检测到非手动断开，将在3秒后尝试重连...";
		m_reconnectTimer->start(3000); // 3秒后尝试重连
	} else {
		qDebug() << " 已手动断开，不进行重连";
	}
	
	emit disconnected(); // 通知外部
}

void NetworkManager::onReadyRead()
{
	//1. 读取所有可用数据
	QByteArray data = socket->readAll();
	if (data.isEmpty()) {
		qDebug() << "接收到空数据";
		return;
	}

	qDebug() << "==== 接收到服务器数据 ====";
	qDebug() << "原始数据长度：" << data.size() << "字节";
	qDebug() << "原始数据（十六进制）：" << data.toHex();
	qDebug() << "toHex()长度：" << data.toHex().length() << "字符（应该是字节数×2）";
	
	// 逐字节打印前10个字节
	qDebug() << "前10个字节详情：";
	for (int i = 0; i < qMin(10, data.size()); i++) {
		qDebug() << "  [" << i << "] = 0x" 
		         << QString::number((unsigned char)data[i], 16).toUpper().rightJustified(2, '0')
		         << " (十进制:" << (unsigned char)data[i] << ")";
	}

	//2. 检查数据长度（至少要有包头1字节 + 长度4字节 = 5字节）
	if (data.size() < 5) {
		qDebug() << "错误：数据包长度不足，至少需要5字节（包头1 + 长度4）";
		return;
	}

	//3. 解析包头（第1个字节是 0xBB）
	unsigned char header = static_cast<unsigned char>(data[0]);
	qDebug() << "包头：0x" << QString::number(header, 16).toUpper(); //把包头转换成16进制显示大写

	if (header != 0xBB) {
		qDebug() << "警告：包头不是0xBB ，：" << QString::number(header, 16).toUpper();
	}

	//4. 解析长度信息 1到4
	quint32 jsonLength = 0;
	jsonLength = (static_cast<unsigned char>(data[1]) << 24) |  // 最高字节
	             (static_cast<unsigned char>(data[2]) << 16) |
	             (static_cast<unsigned char>(data[3]) << 8)  |
	             (static_cast<unsigned char>(data[4]));         // 最低字节
	
	qDebug() << "JSON数据长度：" << jsonLength << "字节";

	//5. 检查实际数据长度是否匹配
	int Length = 1 + 4 + jsonLength; // 包头 + 长度字段 + JSON数据
	
	qDebug() << "长度验证：";
	qDebug() << "  包头(1) + 长度字段(4) + JSON(" << jsonLength << ") = " << Length << "字节";
	qDebug() << "  实际接收：" << data.size() << "字节";
	
	if (data.size() < Length) {
		qDebug() << " 错误：数据长度不对！";
		qDebug() << "  缺少：" << (Length - data.size()) << "字节";
		
		// 尝试提取已有的JSON（容错处理）
		if (data.size() > 5) {
			QByteArray partialJson = data.mid(5);
			qDebug() << "  部分JSON长度：" << partialJson.size() << "字节";
			qDebug() << "  部分JSON内容：" << partialJson;
			qDebug() << "  部分JSON（十六进制）：" << partialJson.toHex();
			
			// 尝试强制解析
			QJsonDocument doc = QJsonDocument::fromJson(partialJson);
			if (!doc.isNull() && doc.isObject()) {
				qDebug() << " 虽然长度不对，但JSON可以解析！尝试继续处理...";
				emit dataReceived(doc.object());
				return;
			}
		}
		return;
	}
	
	qDebug() << " 长度验证通过";

	//6. 提取加密数据或明文JSON（从第5个字节开始）
	QByteArray encryptedOrPlain = data.mid(5, jsonLength);
	qDebug() << "数据部分长度：" << encryptedOrPlain.size() << "字节";
	
	// 7. 解密数据
	QByteArray jsonData;
	if (m_encryptionEnabled)
	{
		qDebug() << " 开始解密数据...";
		jsonData = decryptData(encryptedOrPlain);
		if (jsonData.isEmpty()) {
			qCritical() << " 解密失败，丢弃数据包";
			return;
		}
	} else
	{
		jsonData = encryptedOrPlain;
	}
	
	qDebug() << "JSON字符串：" << jsonData;

	//8. 解析JSON数据
	QJsonDocument doc = QJsonDocument::fromJson(jsonData);

	if (doc.isNull() || !doc.isObject()) {
		qDebug() << " 错误：接收到无效的JSON数据：" << jsonData;
		return;
	}

	QJsonObject message = doc.object();
	qDebug() << "成功解析JSON：" << message;
	qDebug() << "=============================";

	//8. 优先检查是否是设备状态更新消息（服务器主动推送，没有code字段）
	if (message.contains("msg_type") && message["msg_type"].toString() == "device_status") 
	{
		qDebug() << "=== 收到设备状态更新 ===";
		qDebug() << "设备ID：" << message["deviceid"].toString();
		qDebug() << "设备名：" << message["devicename"].toString();
		qDebug() << "类型：" << message["type"].toString();
		if (message["type"].toString() == "temp_humidity") {
			qDebug() << "温度：" << message["value1"].toDouble() << "°C";
			qDebug() << "湿度：" << message["value2"].toDouble() << "%";
		}
		emit deviceStatusUpdate(message);
		return;  //  直接返回
	}
	
	//9. 发送通用信号给UI层（LoginWidget/RegisterWidget等会接收）
	emit dataReceived(message);
	
	//10. 解析响应类型，发送特定信号（MainWidget使用）
	QString type = message["type"].toString();
	
	
	if (type.isEmpty() && message.contains("code")) {
		int code = message["code"].toInt();
		QString msg = message["message"].toString();
		bool success = (code == 200);
		
		qDebug() << "检测到服务器格式响应 - code:" << code << "message:" << msg;
		
		// 检测账号下线（错误码403，账号在其他地方登录）
		if (code == 403 && msg.contains("账号在其他地方登录")) {
			qWarning() << " 检测到账号在其他地方登录，即将断开连接";
			emit accountKickedOut(msg);
			return;  
		}
		
		// 根据message内容判断具体响应类型
		if (msg.contains("注销") && msg.contains("成功")) {
			qDebug() << "触发 cancelAccountResponse 信号：" << success << msg;
			emit cancelAccountResponse(success, msg);
			return;
		}
		else if (msg.contains("退出") && msg.contains("成功")) {
			qDebug() << "触发 logoutResponse 信号：" << success << msg;
			emit logoutResponse(success, msg);
			return;
		}
		else if (msg.contains("密码") && msg.contains("重置")) {
			qDebug() << "触发 resetPasswordResponse 信号：" << success << msg;
			emit resetPasswordResponse(success, msg);
			return;
		}
		else if (msg.contains("验证码已发送")) {
			qDebug() << "触发 changePasswordCodeResponse 信号：" << success << msg;
			emit changePasswordCodeResponse(success, msg);
			return;
		}
		else if (msg.contains("密码") && msg.contains("修改")) {
			qDebug() << "触发 changePasswordResponse 信号：" << success << msg;
			emit changePasswordResponse(success, msg);
			return;
		}
		else if (msg.contains("房间") && msg.contains("添加")) {
			qDebug() << "触发 addRoomResponse 信号：" << success << msg;
			emit addRoomResponse(success, msg);
			return;
		}
		else if (msg.contains("房间") && msg.contains("删除")) {
			qDebug() << "触发 deleteRoomResponse 信号：" << success << msg;
			emit deleteRoomResponse(success, msg);
			return;
		}
		else if (msg.contains("设备") && msg.contains("添加")) {
			qDebug() << "触发 addDeviceResponse 信号：" << success << msg;
			emit addDeviceResponse(success, msg);
			return;
		}
		else if (msg.contains("设备") && msg.contains("删除")) {
			qDebug() << "触发 deleteDeviceResponse 信号：" << success << msg;
			emit deleteDeviceResponse(success, msg);
			return;
		}
		else if (msg.contains("设备") && (msg.contains("控制") || msg.contains("开启") || msg.contains("关闭"))) {
			qDebug() << "触发 deviceControlResponse 信号：" << success << msg;
			QString deviceid = message.value("deviceid").toString();
			emit deviceControlResponse(success, deviceid, msg);
			return;
		}
		else if (msg.contains("风扇") && msg.contains("速度")) {
			qDebug() << "触发 fanSpeedControlResponse 信号：" << success << msg;
			QString deviceid = message.value("deviceid").toString();
			int speed = message.value("speed").toInt();
			emit fanSpeedControlResponse(success, deviceid, speed, msg);
			return;
		}
		else if (msg.contains("扫描") || msg.contains("设备列表")) {
			qDebug() << "触发 deviceScanResponse 信号：" << success << msg;
			QJsonArray devices = message.value("data").toArray();
			emit deviceScanResponse(success, msg, devices);
			return;
		}
		else if (!success) {
			// 失败情况，根据具体错误信息判断
			qDebug() << "操作失败：" << msg;
			// 可以根据需要触发对应的失败信号
		}
	}
	
	// 标准type字段处理（保持向后兼容）
	if (type == "logoutResponse") {
		bool success = message["success"].toBool();
		QString msg = message["message"].toString();
		qDebug() << "触发 logoutResponse 信号：" << success << msg;
		emit logoutResponse(success, msg);
	}
	else if (type == "cancelAccountResponse") {
		bool success = message["success"].toBool();
		QString msg = message["message"].toString();
		qDebug() << "触发 cancelAccountResponse 信号：" << success << msg;
		emit cancelAccountResponse(success, msg);
	}
	else if (type == "resetPasswordResponse") {
		bool success = message["success"].toBool();
		QString msg = message["message"].toString();
		qDebug() << "触发 resetPasswordResponse 信号：" << success << msg;
		emit resetPasswordResponse(success, msg);
	}
	else if (type == "userListResponse") {
		QJsonArray userList = message["userList"].toArray();
		qDebug() << "触发 userListReceived 信号，用户数量：" << userList.size();
		emit userListReceived(userList);
	}
}

void NetworkManager::onErrorOccurred(QAbstractSocket::SocketError error)
{
	Q_UNUSED(error); //不使用参数
	QString errorString = socket->errorString();
	emit errorOccurred(errorString);
}

// ==================== 用户相关请求方法 ====================
// 注意：登录、注册、获取验证码在各自Widget中直接使用sendMessage()处理

/*退出登录请求*/
void NetworkManager::requestLogout(const QString& username, const QString& userKey)
{
	QJsonObject request;
	request["user"] = "logout";
	request["token"] = userKey;

	qDebug() << "=== 发送退出登录请求 ===";
	qDebug() << "用户名：" << username;
	qDebug() << "用户密钥：" << userKey;
	
	sendMessage(request);
}

/*注销账号请求*/
void NetworkManager::requestCancelAccount(const QString& username, const QString& userKey, const QString& userpassword)
{
	QJsonObject request;
	request["user"] = "writeoff";
	request["username"] = username;
	request["token"] = userKey;
	request["password"] = userpassword;
	qDebug() << "=== 发送注销账号请求 ===";
	qDebug() << "用户名：" << username;
	
	sendMessage(request);
}

/*重置密码请求*/
void NetworkManager::requestResetPassword(const QString& email, const QString& newPassword, const QString& verifyCode)
{
	QJsonObject request;
	request["user"] = "resetPassword";
	request["email"] = email;
	request["newPassword"] = newPassword;
	request["verifyCode"] = verifyCode;

	qDebug() << "=== 发送重置密码请求 ===";
	qDebug() << "邮箱：" << email;
	
	sendMessage(request);
}

// 1.请求修改密码验证码
void NetworkManager::requestChangePasswordCode(const QString& email)
{
	QJsonObject request;
	request["user"] = "change";
	request["username"] = email;

	qDebug() << "=== 发送修改密码验证码请求 ===";
	qDebug() << "邮箱：" << email;
	
	sendMessage(request);
}

//2. 提交修改密码请求
void NetworkManager::requestChangePassword(const QString& email, const QString& newPassword, const QString& verifyCode)
{
	QJsonObject request;
	request["user"] = "changeidentify";
	request["username"] = email;
	request["password"] = newPassword;
	request["identify"] = verifyCode;

	qDebug() << "=== 发送修改密码请求 ===";
	qDebug() << "邮箱：" << email;
	qDebug() << "验证码：" << verifyCode;
	
	sendMessage(request);
}

// ==================== 房间管理请求方法 ====================

/*添加房间请求*/
void NetworkManager::requestAddRoom(const QString& token, const QString& roomname, const QString& type)
{
	QJsonObject request;
	request["room"] = "roomadd";
	request["token"] = token;
	request["roomname"] = roomname;
	request["type"] = type;

	qDebug() << "=== 发送添加房间请求 ===";
	qDebug() << "房间名：" << roomname;
	qDebug() << "房间类型：" << type;
	
	sendMessage(request);
}

/*删除房间请求*/
void NetworkManager::requestDeleteRoom(const QString& token, const QString& roomname)
{
	QJsonObject request;
	request["room"] = "roomdelete";
	request["token"] = token;
	request["roomname"] = roomname;

	qDebug() << "=== 发送删除房间请求 ===";
	qDebug() << "房间名：" << roomname;
	
	sendMessage(request);
}

// ==================== 设备管理请求方法 ====================

/*添加设备请求*/
void NetworkManager::requestAddDevice(const QString& token, const QString& roomname, const QString& deviceid, 
                                      const QString& devicename, const QString& type)
{
	QJsonObject request;
	request["device"] = "deviceadd";
	request["token"] = token;
	request["roomname"] = roomname;
	request["deviceid"] = deviceid;
	request["devicename"] = devicename;
	request["type"] = type;

	qDebug() << "=== 发送添加设备请求 ===";
	qDebug() << "Token：" << token;
	qDebug() << "房间名：" << roomname;
	qDebug() << "设备ID：" << deviceid;
	qDebug() << "设备名：" << devicename;
	qDebug() << "设备类型：" << type;
	
	sendMessage(request);
}

/*删除设备请求*/
void NetworkManager::requestDeleteDevice(const QString& token, const QString& deviceid)
{
	QJsonObject request;
	request["device"] = "devicedelete";
	request["token"] = token;
	request["deviceid"] = deviceid;

	qDebug() << "=== 发送删除设备请求 ===";
	qDebug() << "设备ID：" << deviceid;
	
	sendMessage(request);
}

/*扫描设备请求*/
void NetworkManager::requestDeviceScan(const QString& token)
{
	QJsonObject request;
	request["device"] = "devicescan";
	request["token"] = token;

	qDebug() << "=== 发送扫描设备请求 ===";
	qDebug() << "Token：" << token;
	
	sendMessage(request);
}

/*设备开关控制请求*/
void NetworkManager::requestDeviceControl(const QString& token, const QString& deviceid, bool isOn)
{
	QJsonObject request;
	request["device"] = "devicecontrol";
	request["token"] = token;
	request["deviceid"] = deviceid;
	request["command"] = isOn ? "turn_on" : "turn_off";  // 或者使用 true/false，看服务器要求
	request["value1"] = "0";
	request["value2"] = "0";


	qDebug() << "=== 发送设备控制请求 ===";
	qDebug() << "设备ID：" << deviceid;
	qDebug() << "状态：" << (isOn ? "开启" : "关闭");
	
	sendMessage(request);
}

/*风扇速度控制请求*/
void NetworkManager::requestFanSpeedControl(const QString& token, const QString& deviceid, int speed)
{
	QJsonObject request;
	request["device"] = "devicecontrol";
	request["token"] = token;
	request["deviceid"] = deviceid;
	request["command"] = "setvalue";
	request["value1"] = speed;
	request["value2"] = "0";

	qDebug() << "=== 发送风扇速度控制请求 ===";
	qDebug() << "设备ID：" << deviceid;
	qDebug() << "速度档位：" << speed;
	
	sendMessage(request);
}

// ==================== AES-256-GCM 加密实现 ====================

/*十六进制字符串转字节数组*/
void NetworkManager::hexStringToBytes(const QString& hexStr, unsigned char* bytes, int length)
{
	for (int i = 0; i < length; i++) {
		QString byteStr = hexStr.mid(i * 2, 2);
		bytes[i] = static_cast<unsigned char>(byteStr.toUInt(nullptr, 16));
	}
}

/*AES-256-GCM 加密*/
QByteArray NetworkManager::encryptData(const QByteArray& plaintext)
{
	if (!m_encryptionEnabled) {
		return plaintext; // 未启用加密，直接返回明文
	}
	
	// 1. 生成12字节随机IV
	unsigned char iv[12];
	if (RAND_bytes(iv, 12) != 1) {
		qCritical() << "生成随机IV失败";
		return QByteArray();
	}
	
	// 2. 准备密钥（从十六进制字符串转为字节数组）
	unsigned char key[32];
	hexStringToBytes(m_encryptionKey, key, 32);
	
	// 3. 创建加密上下文
	EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
	if (!ctx) {
		qCritical() << "创建加密上下文失败";
		return QByteArray();
	}
	
	// 4. 初始化加密操作
	if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, key, iv) != 1) {
		qCritical() << "初始化加密失败";
		EVP_CIPHER_CTX_free(ctx);
		return QByteArray();
	}
	
	// 5. 加密数据
	int len;
	int ciphertext_len;
	unsigned char* ciphertext = new unsigned char[plaintext.size() + 16];
	
	if (EVP_EncryptUpdate(ctx, ciphertext, &len, 
	                      reinterpret_cast<const unsigned char*>(plaintext.data()), 
	                      plaintext.size()) != 1) {
		qCritical() << "加密数据失败";
		delete[] ciphertext;
		EVP_CIPHER_CTX_free(ctx);
		return QByteArray();
	}
	ciphertext_len = len;
	
	// 6. 完成加密
	if (EVP_EncryptFinal_ex(ctx, ciphertext + len, &len) != 1) {
		qCritical() << "完成加密失败";
		delete[] ciphertext;
		EVP_CIPHER_CTX_free(ctx);
		return QByteArray();
	}
	ciphertext_len += len;
	
	// 7. 获取认证标签（Tag）
	unsigned char tag[16];
	if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, 16, tag) != 1) {
		qCritical() << "获取Tag失败";
		delete[] ciphertext;
		EVP_CIPHER_CTX_free(ctx);
		return QByteArray();
	}
	
	// 8. 释放上下文
	EVP_CIPHER_CTX_free(ctx);
	
	// 9. 封装数据包：[IV(12)][Tag(16)][密文]
	QByteArray encrypted;
	encrypted.append(reinterpret_cast<char*>(iv), 12);
	encrypted.append(reinterpret_cast<char*>(tag), 16);
	encrypted.append(reinterpret_cast<char*>(ciphertext), ciphertext_len);
	
	delete[] ciphertext;
	
	qDebug() << " 加密成功：明文" << plaintext.size() << "字节 → 加密数据" << encrypted.size() << "字节";
	
	return encrypted;
}

/*AES-256-GCM 解密*/
QByteArray NetworkManager::decryptData(const QByteArray& encryptedData)
{
	if (!m_encryptionEnabled) {
		return encryptedData; // 未启用加密，直接返回数据
	}
	
	// 1. 检查数据长度（至少：IV(12) + Tag(16) = 28字节）
	if (encryptedData.size() < 28) {
		qCritical() << "加密数据长度不足：" << encryptedData.size() << "字节（至少需要28字节）";
		return QByteArray();
	}
	
	// 2. 解析数据包
	unsigned char iv[12];
	unsigned char tag[16];
	memcpy(iv, encryptedData.data(), 12);
	memcpy(tag, encryptedData.data() + 12, 16);
	int ciphertext_len = encryptedData.size() - 28;
	const unsigned char* ciphertext = reinterpret_cast<const unsigned char*>(encryptedData.data() + 28);
	
	// 3. 准备密钥
	unsigned char key[32];
	hexStringToBytes(m_encryptionKey, key, 32);
	
	// 4. 创建解密上下文
	EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
	if (!ctx) {
		qCritical() << "创建解密上下文失败";
		return QByteArray();
	}
	
	// 5. 初始化解密操作
	if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, key, iv) != 1) {
		qCritical() << "初始化解密失败";
		EVP_CIPHER_CTX_free(ctx);
		return QByteArray();
	}
	
	// 6. 解密数据
	int len;
	int plaintext_len;
	unsigned char* plaintext = new unsigned char[ciphertext_len + 16];
	
	if (EVP_DecryptUpdate(ctx, plaintext, &len, ciphertext, ciphertext_len) != 1) {
		qCritical() << "解密数据失败";
		delete[] plaintext;
		EVP_CIPHER_CTX_free(ctx);
		return QByteArray();
	}
	plaintext_len = len;
	
	// 7. 设置Tag并验证
	if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, 16, tag) != 1) {
		qCritical() << "设置Tag失败";
		delete[] plaintext;
		EVP_CIPHER_CTX_free(ctx);
		return QByteArray();
	}
	
	// 8. 完成解密并验证Tag
	int ret = EVP_DecryptFinal_ex(ctx, plaintext + len, &len);
	
	EVP_CIPHER_CTX_free(ctx);
	
	if (ret > 0) {
		// Tag验证成功，数据完整
		plaintext_len += len;
		QByteArray result(reinterpret_cast<char*>(plaintext), plaintext_len);
		delete[] plaintext;
		
		qDebug() << "解密成功：加密数据" << encryptedData.size() << "字节 → 明文" << result.size() << "字节";
		
		return result;
	} else {
		// Tag验证失败，数据被篡改或密钥错误
		qCritical() << " 解密失败：Tag验证失败！数据可能被篡改或密钥错误";
		delete[] plaintext;
		return QByteArray();
	}
}

// ==================== TCP长连接管理实现 ====================

/*设置用户Token（登录成功后调用）*/
void NetworkManager::setUserToken(const QString& token)
{
	m_userToken = token;
	qDebug() << " 已保存用户Token：" << token.left(10) << "...";
	
	if (isConnected()) {
		sendTokenLogin();	
	}
}




/*尝试重连*/
void NetworkManager::attemptReconnect()
{
	m_reconnectAttempts++;
	
	// 最多尝试10次
	if (m_reconnectAttempts > 10) {
		qCritical() << " 重连失败：已达到最大尝试次数（10次）";
		m_reconnectAttempts = 0;
		return;
	}
	
	qDebug() << " 尝试重连服务器（第" << m_reconnectAttempts << "次）";
	socket->connectToHost(serverIP, serverPort);
}

/*发送tokenlogin包（私有方法）*/
void NetworkManager::sendTokenLogin()
{
	if (m_userToken.isEmpty()) {
		qWarning() << " Token为空，无法发送tokenlogin";
		return;
	}
	
	QJsonObject tokenLogin;
	tokenLogin["user"] = "tokenlogin";
	tokenLogin["token"] = m_userToken;
	
	qDebug() << " 发送tokenlogin包，Token：" << m_userToken.left(10) << "...";
	sendMessage(tokenLogin);
}
