#include "tcpclient.h"
#include <QDebug>
#include <QDataStream>

TCPClient::TCPClient(QObject *parent)
    : QObject(parent)
    , socket_(new QTcpSocket(this))
    , crypto_(nullptr)
    , encryptionEnabled_(true)
{
    connect(socket_, &QTcpSocket::connected, this, &TCPClient::onConnected);
    connect(socket_, &QTcpSocket::disconnected, this, &TCPClient::onDisconnected);
    connect(socket_, &QTcpSocket::readyRead, this, &TCPClient::onReadyRead);
    connect(socket_, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, &TCPClient::onError);
    
    // 使用服务器相同的密钥（64位十六进制，自动转换为32字节）
    setEncryptionKey("a1b2c3d4e5f6789012345678abcdef0123456789abcdef01234567890abcdef0");
}

TCPClient::~TCPClient()
{
    if (socket_->state() == QAbstractSocket::ConnectedState) {
        socket_->disconnectFromHost();
    }
    if (crypto_) {
        delete crypto_;
    }
}

void TCPClient::setEncryptionKey(const QString &key)
{
    if (crypto_) {
        delete crypto_;
    }
    crypto_ = new AESCrypto(key);
    qDebug() << "Encryption key set";
}

void TCPClient::setEncryptionEnabled(bool enabled)
{
    encryptionEnabled_ = enabled;
    qDebug() << "Encryption" << (enabled ? "enabled" : "disabled");
}

void TCPClient::connectToServer(const QString &host, quint16 port)
{
    qDebug() << "Connecting to" << host << ":" << port;
    socket_->connectToHost(host, port);
}

void TCPClient::disconnectFromServer()
{
    socket_->disconnectFromHost();
}

bool TCPClient::isConnected() const
{
    return socket_->state() == QAbstractSocket::ConnectedState;
}

void TCPClient::sendJsonData(const QJsonObject &json)
{
    if (!isConnected()) {
        qWarning() << "Not connected to server";
        return;
    }

    // 转换JSON为字符串
    QJsonDocument doc(json);
    QByteArray jsonData = doc.toJson(QJsonDocument::Compact);
    
    QByteArray dataToSend = jsonData;
    
    // 如果启用加密，则加密JSON数据
    if (encryptionEnabled_ && crypto_) {
        QString jsonStr = QString::fromUtf8(jsonData);
        dataToSend = crypto_->encrypt(jsonStr);
        qDebug() << "Encrypted data size:" << dataToSend.size();
    }
    
    // 构建数据包: 包头(1字节) + 数据长度(4字节) + 数据
    QByteArray packet;
    QDataStream stream(&packet, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::BigEndian);
    
    // 包头 0xAA
    stream << (quint8)0xAA;
    
    // 数据长度（4字节，大端序）
    stream << (quint32)dataToSend.size();
    
    // 数据（加密或未加密）
    packet.append(dataToSend);
    
    qDebug() << "Sending packet size:" << packet.size();
    qDebug() << "Original JSON:" << jsonData;
    
    socket_->write(packet);
    socket_->flush();
}

void TCPClient::onConnected()
{
    qDebug() << "Connected to server";
    receiveBuffer_.clear();
    emit connected();
}

void TCPClient::onDisconnected()
{
    qDebug() << "Disconnected from server";
    receiveBuffer_.clear();
    emit disconnected();
}

void TCPClient::onReadyRead()
{
    // 读取所有可用数据
    receiveBuffer_.append(socket_->readAll());
    
    // 尝试解析数据包
    parsePacket();
}

void TCPClient::parsePacket()
{
    // 协议：包头(1字节) + 数据长度(4字节) + JSON数据
    while (receiveBuffer_.size() >= 5) { // 至少需要包头和长度字段
        // 检查包头
        quint8 header = static_cast<quint8>(receiveBuffer_[0]);
        if (header != 0xBB) {
            qWarning() << "Invalid packet header:" << QString::number(header, 16);
            receiveBuffer_.remove(0, 1);
            continue;
        }
        
        // 读取数据长度
        QDataStream stream(receiveBuffer_);
        stream.setByteOrder(QDataStream::BigEndian);
        
        quint8 dummyHeader;
        stream >> dummyHeader; // 跳过包头
        
        quint32 dataLength;
        stream >> dataLength;
        
        qDebug() << "Packet header: 0xBB, data length:" << dataLength;
        
        // 检查是否接收完整
        if (receiveBuffer_.size() < (int)(5 + dataLength)) {
            qDebug() << "Waiting for more data. Current buffer size:" << receiveBuffer_.size() 
                     << "Expected:" << (5 + dataLength);
            break; // 等待更多数据
        }
        
        // 提取数据
        QByteArray receivedData = receiveBuffer_.mid(5, dataLength);
        receiveBuffer_.remove(0, 5 + dataLength);
        
        qDebug() << "Received data size:" << receivedData.size();
        
        // 如果启用加密，则解密数据
        QString jsonStr;
        if (encryptionEnabled_ && crypto_) {
            jsonStr = crypto_->decrypt(receivedData);
            if (jsonStr.isEmpty()) {
                qWarning() << "Failed to decrypt data";
                continue;
            }
            qDebug() << "Decrypted JSON:" << jsonStr;
        } else {
            jsonStr = QString::fromUtf8(receivedData);
            qDebug() << "Received JSON:" << jsonStr;
        }
        
        // 解析JSON
        QJsonParseError parseError;
        QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8(), &parseError);
        
        if (parseError.error != QJsonParseError::NoError) {
            qWarning() << "JSON parse error:" << parseError.errorString();
            qWarning() << "Raw data:" << jsonStr.left(200);
            continue;
        }
        
        if (!doc.isObject()) {
            qWarning() << "JSON is not an object";
            continue;
        }
        
        emit messageReceived(doc.object());
    }
}

void TCPClient::onError(QAbstractSocket::SocketError socketError)
{
    QString errorStr = socket_->errorString();
    qWarning() << "Socket error:" << socketError << errorStr;
    emit errorOccurred(errorStr);
}
