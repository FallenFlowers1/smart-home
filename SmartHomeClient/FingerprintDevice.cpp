#pragma execution_character_set("utf-8")
#include "FingerprintDevice.h"
#include <QDebug>

FingerprintDevice::FingerprintDevice(QObject* parent)
	: QObject(parent)
	, m_serialPort(nullptr)
	, m_modbus(nullptr)
	, m_timeoutTimer(nullptr)
	, m_currentOperation(OP_NONE)
	, m_currentUserId(0)
	, m_nextFingerprintId(10001)  // 从10001开始分配指纹ID
{
	// 创建串口对象
	m_serialPort = new QSerialPort(this);

	// 创建Modbus协议对象
	m_modbus = new ModbusProtocol();

	// 创建超时定时器
	m_timeoutTimer = new QTimer(this);
	m_timeoutTimer->setInterval(10000);
	m_timeoutTimer->setSingleShot(true); // 单次触发

	// 连接串口、定时器
	connect(m_serialPort, &QSerialPort::readyRead, 
		this, &FingerprintDevice::onReadyRead); // 串口有数据时调用槽函数去处理这些数据
	connect(m_timeoutTimer, &QTimer::timeout, 
		this, &FingerprintDevice::onTimeout); // 超时到了调用槽函数去处理超时事件
	qDebug() << "FingerprintDevice 初始化成功";
}

FingerprintDevice::~FingerprintDevice()
{
	if (m_serialPort && m_serialPort->isOpen())
	{
		m_serialPort->close();
	}

	delete m_modbus;

	qDebug() << "析构成功";
}

bool FingerprintDevice::connectPort(const QString& portName, int baudRate)
{
	//如果打开，先关闭
	if (m_serialPort->isOpen())
	{
		m_serialPort->close();
	}

	//设置串口参数
	m_serialPort->setPortName(portName);
	m_serialPort->setBaudRate(baudRate);
	m_serialPort->setDataBits(QSerialPort::Data8);
	m_serialPort->setParity(QSerialPort::NoParity); //没有校验位
	m_serialPort->setStopBits(QSerialPort::OneStop); //一个停止位
	m_serialPort->setFlowControl(QSerialPort::NoFlowControl); //无流控制

	if (m_serialPort->open(QIODevice::ReadWrite))
	{
		qDebug() << "串口连接成功:" << portName;
		emit connected();
		return true;
	}
	else
	{
		QString error = "无法打开串口：" + m_serialPort->errorString();
		qWarning() << error;
		emit errorOccurred(error);
		return false;
	}
}

void FingerprintDevice::disconnectPort()
{
	if (m_serialPort->isOpen())
	{
		m_serialPort->close();
		qDebug() << "串口已断开";
		emit disconnected();
	}
}

bool FingerprintDevice::isConnected() const
{
	return m_serialPort && m_serialPort->isOpen();
}
/*-----------发送命令---------*/
//先检查串口是否连接
//清空接收缓冲区（准备接收新数据）
//发送命令并刷新缓冲区
//启动超时定时器（3秒内必须收到响应）
void FingerprintDevice::sendCommand(const QByteArray& command)
{
	if (!isConnected())
	{
		emit errorOccurred("串口未连接");
		return;
	}

	// 清空接收缓冲区
	m_receiveBuffer.clear();

	//发送命令
	qint64 bytesWritten = m_serialPort->write(command);
	m_serialPort->flush();

	qDebug() << "发送命令:" << ModbusProtocol::toHexString(command)
		<< "字节数:" << bytesWritten;

	//启动超时定时器
	m_timeoutTimer->start();
}

void FingerprintDevice::onReadyRead()
{
	//读取所有可用数据
	QByteArray data = m_serialPort->readAll();
	m_receiveBuffer.append(data);

	qDebug() << "接收数据:" << ModbusProtocol::toHexString(data)
		<< "缓冲区大小:" << m_receiveBuffer.size();

	// 检查是否接收到完整帧（至少4字节：地址+功能码+CRC）
	if (m_receiveBuffer.size() >= 4)
	{
		m_timeoutTimer->stop();

		processResponse(m_receiveBuffer);

		m_receiveBuffer.clear();
	}
}

void FingerprintDevice::onTimeout()
{
	qWarning() << "命令超时！未收到响应";
	m_receiveBuffer.clear();

	switch (m_currentOperation) 
	{
	case OP_ENROLL:
		emit enrollFinished(0, false, "超时：未收到响应");
		break;
	case OP_DELETE:
		emit deleteFinished(0, false, "");
		break;
	case OP_VERIFY:
		emit verifyFinished(0, false, "");
		break;
	case OP_UNLOCK:
		emit doorUnlocked(false);
		break;
	case OP_LOCK:
		emit doorLocked(false);
		break;
	default:
		break;
	}

	m_currentOperation = OP_NONE;
}

// ========================================
// 处理Modbus响应
// ========================================

//onReadyRead() - 串口收到数据时自动调用
//数据追加到缓冲区（可能一次收不完整）
//收到完整帧后处理响应
//onTimeout() - 3秒内没收到响应则超时
void FingerprintDevice::processResponse(const QByteArray& response)
{
	qDebug() << "处理响应，当前操作:" << m_currentOperation;

	QByteArray outData;
	bool parseOk = false;

	// 根据当前操作解析响应
	switch (m_currentOperation) 
	{
	case OP_ENROLL:
		// 解析录入指纹响应（功能码0x06）
		parseOk = m_modbus->parseResponse(response, 0x01, 0x06, outData);
		if (parseOk) {
			qDebug() << "指纹录入成功! 用户ID:" << m_currentUserId;

			// 添加到指纹列表
			FingerprintInfo info;
			info.userId = m_currentUserId;
			info.userName = m_currentUserName;
			info.fingerprintId = m_nextFingerprintId++;  // 使用全局唯一ID并递增
			info.enrollTime = QDateTime::currentDateTime();
			m_fingerprintList.append(info);

			qDebug() << "分配指纹ID:" << info.fingerprintId << "下一个ID:" << m_nextFingerprintId;
			emit enrollFinished(info.fingerprintId, true, "录入成功");
		}
		else {
			emit enrollFinished(0, false, "录入失败");
		}
		break;

	case OP_UNLOCK:
		// 解析开门响应（功能码0x05）
		parseOk = m_modbus->parseResponse(response, 0x01, 0x05, outData);
		if (parseOk) {
			qDebug() << "门锁已打开";
			emit doorUnlocked(true);
		}
		else {
			emit doorUnlocked(false);
		}
		break;

	case OP_LOCK:
		// 解析关门响应（功能码0x05）
		parseOk = m_modbus->parseResponse(response, 0x01, 0x05, outData);
		if (parseOk) {
			qDebug() << "门锁已关闭";
			emit doorLocked(true);
		}
		else {
			emit doorLocked(false);
		}
		break;

	case OP_DELETE:
		// 解析删除指纹响应（功能码0x06）
		parseOk = m_modbus->parseResponse(response, 0x01, 0x06, outData);
		if (parseOk) 
		{
			qDebug() << "指纹删除成功! 指纹ID:" << m_currentUserId;
			
			// 从指纹列表中移除对应的指纹
			QString deletedUserName = "";
			for (int i = 0; i < m_fingerprintList.size(); i++) {
				if (m_fingerprintList[i].fingerprintId == m_currentUserId) {
					deletedUserName = m_fingerprintList[i].userName;
					m_fingerprintList.removeAt(i);
					qDebug() << "已从列表中移除指纹ID:" << m_currentUserId;
					break;
				}
			}
			
			emit deleteFinished(m_currentUserId, true, deletedUserName);
		}
		else {
			qDebug() << "指纹删除失败";
			emit deleteFinished(0, false, "");
		}
		break;

		// TODO: 其他操作的处理（查询、验证等）

	default:
		qWarning() << "未知操作类型";
		break;
	}

	m_currentOperation = OP_NONE;
}

// ========================================
// 录入指纹
// ========================================
void FingerprintDevice::enrollFingerprint(int userId, const QString& userName)
{
	qDebug() << "开始录入指纹 - 用户ID:" << userId << "用户名:" << userName;

	m_currentOperation = OP_ENROLL;
	m_currentUserId = userId;
	m_currentUserName = userName;

	// 构建Modbus命令：写单个寄存器（寄存器地址0x0010，值=用户ID）
	QByteArray command = m_modbus->buildWriteSingleRegister(0x01, 0x0010, userId);

	sendCommand(command);
}

// ========================================
// 删除指纹
// ========================================
void FingerprintDevice::deleteFingerprint(int fingerprintId)
{
	qDebug() << "开始删除指纹 - 指纹Id" << fingerprintId;

	m_currentOperation = OP_DELETE;
	m_currentUserId = fingerprintId;  // 保存指纹ID（重要！）

	// 构建Modbus命令：写单个寄存器（寄存器地址0x0011，值=指纹ID）
	QByteArray command = m_modbus->buildWriteSingleRegister(0x01, 0x0011, fingerprintId);

	sendCommand(command);
}

// ========================================
// 开门
// ========================================
void FingerprintDevice::unlockDoor()
{
	qDebug() << "执行开门操作";

	m_currentOperation = OP_UNLOCK;

	// 构建Modbus命令：写单个线圈（线圈地址0x0001，值=true开门）
	QByteArray command = m_modbus->buildWriteSingleCoil(0x01, 0x0001, true);

	sendCommand(command);
}

// ========================================
// 关门
// ========================================
void FingerprintDevice::lockDoor()
{
	qDebug() << "执行关门操作";

	m_currentOperation = OP_LOCK;

	// 构建Modbus命令：写单个线圈（线圈地址0x0001，值=false关门）
	QByteArray command = m_modbus->buildWriteSingleCoil(0x01, 0x0001, false);

	sendCommand(command);
}

// ========================================
// 获取指纹列表
// ========================================
QList<FingerprintInfo> FingerprintDevice::getFingerprintList() const
{
	return m_fingerprintList;
}