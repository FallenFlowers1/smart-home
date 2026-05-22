#pragma once
#include <QObject>
#include <QSerialPort>
#include <QTimer>
#include <QDateTime>
#include "ModbusProtocol.h"

// 指纹信息结构体
struct FingerprintInfo
{
	int userId;              // 用户ID
	QString userName;        // 用户名
	int fingerprintId;       // 指纹ID
	QDateTime enrollTime;   // 录入时间
};

// 指纹设备类

class FingerprintDevice : public QObject
{
	Q_OBJECT

public:
    explicit FingerprintDevice(QObject* parent = nullptr);
	
	virtual ~FingerprintDevice();

	// 串口管理
	bool connectPort(const QString& partName, int baudRate = 9600);
	void disconnectPort();
	bool isConnected() const;

	// 指纹操作
	void enrollFingerprint(int userId, const QString& userName);
	void deleteFingerprint(int fingerprintTd);
	void verifyFingerprint();
	void queryALLFingerprints();

	// 门锁控制
	void unlockDoor();
	void lockDoor();

	// 获取指纹列表
	QList<FingerprintInfo>getFingerprintList() const;

signals:
	// 串口状态信号
	void connected();
	void disconnected();
	void errorOccurred(const QString& error);

	// 指纹操作结果信号
	void enrollStarted();
	void enrollProgress(int step, int totalSteps);
	void enrollFinished(int fingerprintId, bool success, const QString& message);
	void deleteFinished(int fingerprintId, bool success, const QString&userName);
	void verifyFinished(int userId, bool success, const QString& userName); //验证指纹
	void fingerprintListRecevied(const QList<FingerprintInfo>& list); //查询指纹

	// 门锁状态信号
	void doorUnlocked(bool success);
	void doorLocked(bool sucess);

private slots:
	void onReadyRead();  // 串口接收到数据
	void onTimeout();    // 超时处理

private:
	void sendCommand(const QByteArray& command); // 发送命令
	void processResponse(const QByteArray& response);

	QSerialPort* m_serialPort;        // 串口对象
	ModbusProtocol* m_modbus;         // Modbus协议对象
	QTimer* m_timeoutTimer;           // 超时定时器

	QByteArray m_receiveBuffer;       // 接收缓冲区
	QList<FingerprintInfo> m_fingerprintList;  // 指纹列表

	// 当前操作状态
	enum OperationType
	{
		OP_NONE,
		OP_ENROLL,
		OP_DELETE,
		OP_VERIFY,
		OP_QUERY,
		OP_UNLOCK,
		OP_LOCK
	};
	OperationType m_currentOperation;

	int m_currentUserId;          // 当前操作的用户ID
	QString m_currentUserName;    // 当前操作的用户名
	int m_nextFingerprintId;      // 下一个可用的指纹ID（全局唯一）
};