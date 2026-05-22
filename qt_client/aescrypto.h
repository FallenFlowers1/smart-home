#ifndef AESCRYPTO_H
#define AESCRYPTO_H

#include <QByteArray>
#include <QString>

/**
 * AES-256-GCM 加密解密类（Qt版本）
 * 与服务器端完全兼容
 */
class AESCrypto
{
public:
    /**
     * 构造函数
     * @param key 32字节的密钥（AES-256）
     */
    explicit AESCrypto(const QString &key);
    
    /**
     * 使用GCM模式解密数据
     * @param ciphertext 密文数据（格式：IV(12字节) + Tag(16字节) + 密文）
     * @return 解密后的明文，失败返回空字符串
     */
    QString decrypt(const QByteArray &ciphertext);
    
    /**
     * 使用GCM模式加密数据
     * @param plaintext 明文数据
     * @return 加密后的数据（格式：IV(12字节) + Tag(16字节) + 密文）
     */
    QByteArray encrypt(const QString &plaintext);

private:
    QByteArray key_;  // 32字节密钥
    static const int AES_KEY_LENGTH = 32;      // AES-256密钥长度
    static const int GCM_IV_LENGTH = 12;       // GCM推荐的IV长度
    static const int GCM_TAG_LENGTH = 16;      // GCM认证标签长度
};

#endif // AESCRYPTO_H

