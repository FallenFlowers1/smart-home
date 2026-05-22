#include "aescrypto.h"
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/err.h>
#include <QDebug>
#include <cstring>

AESCrypto::AESCrypto(const QString &key)
{
    QByteArray keyBytes;
    
    // 判断是十六进制格式还是ASCII格式
    if (key.length() == 64) {
        // 64个字符，可能是十六进制格式（代表32字节）
        bool isHex = true;
        for (QChar c : key) {
            if (!c.isDigit() && !QString("abcdefABCDEF").contains(c)) {
                isHex = false;
                break;
            }
        }
        
        if (isHex) {
            // 十六进制格式：将hex字符串转换为32字节
            qDebug() << "🔑 检测到十六进制格式密钥，正在转换...";
            keyBytes = QByteArray::fromHex(key.toUtf8());
            qDebug() << "✅ 密钥已转换为32字节二进制格式";
        } else {
            // 虽然是64个字符，但不是纯十六进制，当作ASCII密钥（会被截断）
            keyBytes = key.toUtf8();
            qWarning() << "⚠️  密钥长度64字节，将截断为32字节";
        }
    } else {
        // 其他长度，直接作为ASCII密钥
        keyBytes = key.toUtf8();
        if (key.length() == 32) {
            qDebug() << "🔑 检测到ASCII格式密钥（32字节）";
        } else {
            qWarning() << "⚠️  AES密钥长度异常:" << key.length() << "字节";
            qWarning() << "   标准长度: 32字节(ASCII) 或 64字符(十六进制)";
        }
    }
    
    // 确保密钥长度为32字节
    if (keyBytes.size() < AES_KEY_LENGTH) {
        // 填充到32字节（Qt 5.9兼容写法）
        int oldSize = keyBytes.size();
        keyBytes.resize(AES_KEY_LENGTH);
        // 手动填充0
        for (int i = oldSize; i < AES_KEY_LENGTH; ++i) {
            keyBytes[i] = '\0';
        }
    } else if (keyBytes.size() > AES_KEY_LENGTH) {
        // 截断到32字节
        keyBytes = keyBytes.left(AES_KEY_LENGTH);
    }
    
    key_ = keyBytes;
    qDebug() << "AESCrypto initialized with key length:" << key_.size();
}

QString AESCrypto::decrypt(const QByteArray &ciphertext)
{
    // 检查数据长度（至少需要 IV + Tag）
    if (ciphertext.size() < GCM_IV_LENGTH + GCM_TAG_LENGTH) {
        qWarning() << "Ciphertext too short:" << ciphertext.size();
        return QString();
    }
    
    // 提取IV（前12字节）
    const unsigned char *iv = reinterpret_cast<const unsigned char*>(ciphertext.data());
    
    // 提取Tag（12-28字节）
    const unsigned char *tag = reinterpret_cast<const unsigned char*>(ciphertext.data() + GCM_IV_LENGTH);
    
    // 密文数据（28字节之后）
    int cipher_data_offset = GCM_IV_LENGTH + GCM_TAG_LENGTH;
    int cipher_data_len = ciphertext.size() - cipher_data_offset;
    const unsigned char *cipher_data = reinterpret_cast<const unsigned char*>(ciphertext.data() + cipher_data_offset);
    
    // 创建解密上下文
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        qWarning() << "Failed to create cipher context";
        return QString();
    }
    
    // 初始化GCM解密
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1) {
        qWarning() << "Failed to initialize GCM cipher";
        EVP_CIPHER_CTX_free(ctx);
        return QString();
    }
    
    // 设置IV长度
    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, GCM_IV_LENGTH, NULL) != 1) {
        qWarning() << "Failed to set IV length";
        EVP_CIPHER_CTX_free(ctx);
        return QString();
    }
    
    // 设置密钥和IV
    if (EVP_DecryptInit_ex(ctx, NULL, NULL, 
                           reinterpret_cast<const unsigned char*>(key_.data()), 
                           iv) != 1) {
        qWarning() << "Failed to set key and IV";
        EVP_CIPHER_CTX_free(ctx);
        return QString();
    }
    
    // 准备输出缓冲区
    QByteArray plaintext;
    plaintext.resize(cipher_data_len + 16); // 预留一些空间
    int len = 0;
    int plaintext_len = 0;
    
    // 执行解密
    if (EVP_DecryptUpdate(ctx, 
                          reinterpret_cast<unsigned char*>(plaintext.data()), 
                          &len, 
                          cipher_data, 
                          cipher_data_len) != 1) {
        qWarning() << "Failed to decrypt data";
        EVP_CIPHER_CTX_free(ctx);
        return QString();
    }
    plaintext_len = len;
    
    // 设置Tag用于验证
    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, GCM_TAG_LENGTH, 
                            const_cast<unsigned char*>(tag)) != 1) {
        qWarning() << "Failed to set GCM tag";
        EVP_CIPHER_CTX_free(ctx);
        return QString();
    }
    
    // 完成解密并验证Tag
    if (EVP_DecryptFinal_ex(ctx, 
                            reinterpret_cast<unsigned char*>(plaintext.data()) + len, 
                            &len) != 1) {
        qWarning() << "GCM tag verification failed! Data may be tampered!";
        unsigned long err = ERR_get_error();
        char err_buf[256];
        ERR_error_string_n(err, err_buf, sizeof(err_buf));
        qWarning() << "OpenSSL error:" << err_buf;
        EVP_CIPHER_CTX_free(ctx);
        return QString();
    }
    plaintext_len += len;
    
    // 清理
    EVP_CIPHER_CTX_free(ctx);
    
    // 调整大小并返回
    plaintext.resize(plaintext_len);
    return QString::fromUtf8(plaintext);
}

QByteArray AESCrypto::encrypt(const QString &plaintext)
{
    QByteArray plaintextBytes = plaintext.toUtf8();
    
    // 生成随机IV
    unsigned char iv[GCM_IV_LENGTH];
    if (RAND_bytes(iv, GCM_IV_LENGTH) != 1) {
        qWarning() << "Failed to generate random IV";
        return QByteArray();
    }
    
    // 创建加密上下文
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        qWarning() << "Failed to create cipher context";
        return QByteArray();
    }
    
    // 初始化GCM加密
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1) {
        qWarning() << "Failed to initialize GCM cipher";
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    // 设置IV长度
    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, GCM_IV_LENGTH, NULL) != 1) {
        qWarning() << "Failed to set IV length";
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    // 设置密钥和IV
    if (EVP_EncryptInit_ex(ctx, NULL, NULL, 
                           reinterpret_cast<const unsigned char*>(key_.data()), 
                           iv) != 1) {
        qWarning() << "Failed to set key and IV";
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    // 准备输出缓冲区
    QByteArray ciphertext;
    ciphertext.resize(plaintextBytes.size() + 16);
    int len = 0;
    int ciphertext_len = 0;
    
    // 执行加密
    if (EVP_EncryptUpdate(ctx, 
                          reinterpret_cast<unsigned char*>(ciphertext.data()), 
                          &len, 
                          reinterpret_cast<const unsigned char*>(plaintextBytes.data()), 
                          plaintextBytes.size()) != 1) {
        qWarning() << "Failed to encrypt data";
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    ciphertext_len = len;
    
    // 完成加密
    if (EVP_EncryptFinal_ex(ctx, 
                            reinterpret_cast<unsigned char*>(ciphertext.data()) + len, 
                            &len) != 1) {
        qWarning() << "Failed to finalize encryption";
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    ciphertext_len += len;
    
    // 获取Tag
    unsigned char tag[GCM_TAG_LENGTH];
    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, GCM_TAG_LENGTH, tag) != 1) {
        qWarning() << "Failed to get GCM tag";
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    // 清理
    EVP_CIPHER_CTX_free(ctx);
    
    // 调整大小
    ciphertext.resize(ciphertext_len);
    
    // 返回格式：IV(12字节) + Tag(16字节) + 密文
    QByteArray result;
    result.append(reinterpret_cast<const char*>(iv), GCM_IV_LENGTH);
    result.append(reinterpret_cast<const char*>(tag), GCM_TAG_LENGTH);
    result.append(ciphertext);
    
    return result;
}

