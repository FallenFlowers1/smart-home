#ifndef TCPCLIENT_H
#define TCPCLIENT_H

#include <QObject>
#include <QTcpSocket>
#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include "aescrypto.h"

class TCPClient : public QObject
{
    Q_OBJECT
public:
    explicit TCPClient(QObject *parent = nullptr);
    ~TCPClient();

    // 连接到服务器
    void connectToServer(const QString &host, quint16 port);
    
    // 断开连接
    void disconnectFromServer();
    
    // 发送JSON数据
    void sendJsonData(const QJsonObject &json);
    
    // 获取连接状态
    bool isConnected() const;
    
    // 设置加密密钥
    void setEncryptionKey(const QString &key);
    
    // 启用/禁用加密
    void setEncryptionEnabled(bool enabled);

signals:
    void connected();
    void disconnected();
    void messageReceived(const QJsonObject &json);
    void errorOccurred(const QString &error);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError socketError);

private:
    QTcpSocket *socket_;
    QByteArray receiveBuffer_;
    AESCrypto *crypto_;
    bool encryptionEnabled_;
    
    // 解析接收到的数据包
    void parsePacket();
};

#endif // TCPCLIENT_H
