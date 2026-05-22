#ifndef AESCRYPTO_H
#define AESCRYPTO_H

#include <string>
#include <vector>
#include <cstdint>

/**
 * AES加密工具类
 * 使用AES-256-GCM模式进行加密/解密（认证加密）
 * 
 * 特点：
 * - AES-256：密钥长度32字节，军事级安全
 * - GCM模式：提供加密+认证，防篡改和重放攻击
 * - 无需填充：GCM是流模式，不需要PKCS7填充
 * - 自带认证：使用16字节Tag验证数据完整性
 * 
 * GCM优于CBC的原因：
 * 1. 内置认证标签，防止数据被篡改
 * 2. 无需填充，性能更好
 * 3. 支持硬件加速（AES-NI）
 * 4. 更安全，抗已知攻击
 */
class AESCrypto
{
public:
    /**
     * 构造函数
     * @param key 32字节的密钥（AES-256）
     */
    AESCrypto(const std::string& key);
    
    /**
     * 使用GCM模式加密数据（推荐）
     * @param plaintext 明文数据
     * @return 加密后的数据（格式：IV(12字节) + Tag(16字节) + 密文）
     */
    std::vector<uint8_t> encrypt(const std::string& plaintext);
    
    /**
     * 使用GCM模式解密数据（推荐）
     * @param ciphertext 密文数据（格式：IV(12字节) + Tag(16字节) + 密文）
     * @return 解密后的明文，失败返回空字符串
     * @note 如果Tag验证失败，会返回空字符串（数据被篡改或损坏）
     */
    std::string decrypt(const std::vector<uint8_t>& ciphertext);
    
    /**
     * 使用CBC模式加密数据（兼容旧版本）
     * @param plaintext 明文数据
     * @return 加密后的数据（格式：IV(16字节) + 密文）
     * @deprecated 建议使用GCM模式的encrypt()方法
     */
    std::vector<uint8_t> encryptCBC(const std::string& plaintext);
    
    /**
     * 使用CBC模式解密数据（兼容旧版本）
     * @param ciphertext 密文数据（格式：IV(16字节) + 密文）
     * @return 解密后的明文，失败返回空字符串
     * @deprecated 建议使用GCM模式的decrypt()方法
     */
    std::string decryptCBC(const std::vector<uint8_t>& ciphertext);
    
    /**
     * 生成随机密钥（用于测试或初始化）
     * @return 32字节的随机密钥
     */
    static std::string generateRandomKey();

private:
    std::string key_;  // 32字节密钥
    static const int AES_KEY_LENGTH = 32;      // AES-256密钥长度
    static const int AES_BLOCK_SIZE = 16;      // AES块大小（CBC模式）
    static const int GCM_IV_LENGTH = 12;       // GCM推荐的IV长度
    static const int GCM_TAG_LENGTH = 16;      // GCM认证标签长度
};

#endif // AESCRYPTO_H

