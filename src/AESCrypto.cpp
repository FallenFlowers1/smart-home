#include "AESCrypto.h"
#include <openssl/aes.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <cstring>
#include <stdexcept>
#include <iostream>

AESCrypto::AESCrypto(const std::string& key) : key_(key)
{
    // 确保密钥长度正确
    if (key_.size() != AES_KEY_LENGTH) {
        // 如果密钥长度不够，填充到32字节
        if (key_.size() < AES_KEY_LENGTH) {
            key_.resize(AES_KEY_LENGTH, '\0');
        } else {
            // 如果太长，截断到32字节
            key_ = key_.substr(0, AES_KEY_LENGTH);
        }
    }
    
    std::cout << "AES加密模块已初始化（AES-256-GCM模式）" << std::endl;
}

// ==================== GCM模式加密（推荐使用） ====================

std::vector<uint8_t> AESCrypto::encrypt(const std::string& plaintext)
{
    // 生成随机IV（GCM推荐12字节）
    unsigned char iv[GCM_IV_LENGTH];
    if (RAND_bytes(iv, GCM_IV_LENGTH) != 1) {
        std::cerr << "生成随机IV失败（GCM模式）" << std::endl;
        return std::vector<uint8_t>();
    }
    
    // 创建加密上下文
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        std::cerr << "创建加密上下文失败" << std::endl;
        return std::vector<uint8_t>();
    }
    
    // 初始化GCM加密
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1) {
        std::cerr << "初始化GCM加密失败" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return std::vector<uint8_t>();
    }
    
    // 设置IV长度
    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, GCM_IV_LENGTH, NULL) != 1) {
        std::cerr << "设置IV长度失败" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return std::vector<uint8_t>();
    }
    
    // 设置密钥和IV
    if (EVP_EncryptInit_ex(ctx, NULL, NULL, (const unsigned char*)key_.c_str(), iv) != 1) {
        std::cerr << "设置密钥和IV失败" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return std::vector<uint8_t>();
    }
    
    // 准备输出缓冲区
    std::vector<uint8_t> ciphertext(plaintext.size() + AES_BLOCK_SIZE);
    int len = 0;
    int ciphertext_len = 0;
    
    // 执行加密
    if (EVP_EncryptUpdate(ctx, ciphertext.data(), &len, 
                          (const unsigned char*)plaintext.c_str(), 
                          plaintext.size()) != 1) {
        std::cerr << "GCM加密数据失败" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return std::vector<uint8_t>();
    }
    ciphertext_len = len;
    
    // 完成加密（GCM不需要填充）
    if (EVP_EncryptFinal_ex(ctx, ciphertext.data() + len, &len) != 1) {
        std::cerr << "完成GCM加密失败" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return std::vector<uint8_t>();
    }
    ciphertext_len += len;
    
    // 获取认证标签（Tag）
    unsigned char tag[GCM_TAG_LENGTH];
    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, GCM_TAG_LENGTH, tag) != 1) {
        std::cerr << "获取GCM认证标签失败" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return std::vector<uint8_t>();
    }
    
    // 清理
    EVP_CIPHER_CTX_free(ctx);
    
    // 调整密文大小
    ciphertext.resize(ciphertext_len);
    
    // 返回格式：IV(12字节) + Tag(16字节) + 密文
    std::vector<uint8_t> result;
    result.reserve(GCM_IV_LENGTH + GCM_TAG_LENGTH + ciphertext_len);
    result.insert(result.end(), iv, iv + GCM_IV_LENGTH);
    result.insert(result.end(), tag, tag + GCM_TAG_LENGTH);
    result.insert(result.end(), ciphertext.begin(), ciphertext.end());
    
    return result;
}

// ==================== CBC模式加密（兼容旧版本） ====================

std::vector<uint8_t> AESCrypto::encryptCBC(const std::string& plaintext)
{
    // 生成随机IV（初始化向量）
    unsigned char iv[AES_BLOCK_SIZE];
    if (RAND_bytes(iv, AES_BLOCK_SIZE) != 1) {
        std::cerr << "Failed to generate random IV" << std::endl;
        return std::vector<uint8_t>();
    }
    
    // 创建加密上下文
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        std::cerr << "Failed to create cipher context" << std::endl;
        return std::vector<uint8_t>();
    }
    
    // 初始化加密操作
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, 
                           (const unsigned char*)key_.c_str(), iv) != 1) {
        std::cerr << "Failed to initialize encryption" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return std::vector<uint8_t>();
    }
    
    // 准备输出缓冲区（最大可能大小：明文长度 + 块大小）
    std::vector<uint8_t> ciphertext(plaintext.size() + AES_BLOCK_SIZE);
    int len = 0;
    int ciphertext_len = 0;
    
    // 执行加密
    if (EVP_EncryptUpdate(ctx, ciphertext.data(), &len, 
                          (const unsigned char*)plaintext.c_str(), 
                          plaintext.size()) != 1) {
        std::cerr << "Failed to encrypt data" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return std::vector<uint8_t>();
    }
    ciphertext_len = len;
    
    // 完成加密（处理填充）
    if (EVP_EncryptFinal_ex(ctx, ciphertext.data() + len, &len) != 1) {
        std::cerr << "Failed to finalize encryption" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return std::vector<uint8_t>();
    }
    ciphertext_len += len;
    
    // 清理
    EVP_CIPHER_CTX_free(ctx);
    
    // 调整输出大小
    ciphertext.resize(ciphertext_len);
    
    // 返回格式：IV(16字节) + 密文
    std::vector<uint8_t> result;
    result.insert(result.end(), iv, iv + AES_BLOCK_SIZE);
    result.insert(result.end(), ciphertext.begin(), ciphertext.end());
    
    return result;
}

// ==================== GCM模式解密（推荐使用） ====================

std::string AESCrypto::decrypt(const std::vector<uint8_t>& ciphertext)
{
    // 检查数据长度（至少需要 IV + Tag）
    if (ciphertext.size() < GCM_IV_LENGTH + GCM_TAG_LENGTH) {
        std::cerr << "GCM密文太短（至少需要IV+Tag）" << std::endl;
        return "";
    }
    
    // 提取IV（前12字节）
    unsigned char iv[GCM_IV_LENGTH];
    std::memcpy(iv, ciphertext.data(), GCM_IV_LENGTH);
    
    // 提取Tag（12-28字节）
    unsigned char tag[GCM_TAG_LENGTH];
    std::memcpy(tag, ciphertext.data() + GCM_IV_LENGTH, GCM_TAG_LENGTH);
    
    // 创建解密上下文
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        std::cerr << "创建解密上下文失败" << std::endl;
        return "";
    }
    
    // 初始化GCM解密
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1) {
        std::cerr << "初始化GCM解密失败" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }
    
    // 设置IV长度
    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, GCM_IV_LENGTH, NULL) != 1) {
        std::cerr << "设置IV长度失败" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }
    
    // 设置密钥和IV
    if (EVP_DecryptInit_ex(ctx, NULL, NULL, (const unsigned char*)key_.c_str(), iv) != 1) {
        std::cerr << "设置密钥和IV失败" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }
    
    // 准备输出缓冲区
    int cipher_data_offset = GCM_IV_LENGTH + GCM_TAG_LENGTH;
    int cipher_data_len = ciphertext.size() - cipher_data_offset;
    std::vector<uint8_t> plaintext(cipher_data_len);
    int len = 0;
    int plaintext_len = 0;
    
    // 执行解密（跳过IV和Tag部分）
    if (EVP_DecryptUpdate(ctx, plaintext.data(), &len, 
                          ciphertext.data() + cipher_data_offset, 
                          cipher_data_len) != 1) {
        std::cerr << "GCM解密数据失败" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }
    plaintext_len = len;
    
    // 设置Tag用于验证
    if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, GCM_TAG_LENGTH, tag) != 1) {
        std::cerr << "设置GCM认证标签失败" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }
    
    // 完成解密并验证Tag
    if (EVP_DecryptFinal_ex(ctx, plaintext.data() + len, &len) != 1) {
        std::cerr << "GCM认证标签验证失败！数据可能被篡改或损坏！" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }
    plaintext_len += len;
    
    // 清理
    EVP_CIPHER_CTX_free(ctx);
    
    // 返回解密后的字符串
    return std::string((char*)plaintext.data(), plaintext_len);
}

// ==================== CBC模式解密（兼容旧版本） ====================

std::string AESCrypto::decryptCBC(const std::vector<uint8_t>& ciphertext)
{
    // 检查数据长度（至少需要IV）
    if (ciphertext.size() < AES_BLOCK_SIZE) {
        std::cerr << "CBC ciphertext too short" << std::endl;
        return "";
    }
    
    // 提取IV
    unsigned char iv[AES_BLOCK_SIZE];
    std::memcpy(iv, ciphertext.data(), AES_BLOCK_SIZE);
    
    // 创建解密上下文
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        std::cerr << "Failed to create cipher context" << std::endl;
        return "";
    }
    
    // 初始化解密操作
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, 
                           (const unsigned char*)key_.c_str(), iv) != 1) {
        std::cerr << "Failed to initialize decryption" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }
    
    // 准备输出缓冲区
    std::vector<uint8_t> plaintext(ciphertext.size());
    int len = 0;
    int plaintext_len = 0;
    
    // 执行解密（跳过IV部分）
    if (EVP_DecryptUpdate(ctx, plaintext.data(), &len, 
                          ciphertext.data() + AES_BLOCK_SIZE, 
                          ciphertext.size() - AES_BLOCK_SIZE) != 1) {
        std::cerr << "Failed to decrypt data" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }
    plaintext_len = len;
    
    // 完成解密（处理填充）
    if (EVP_DecryptFinal_ex(ctx, plaintext.data() + len, &len) != 1) {
        std::cerr << "Failed to finalize decryption (possibly wrong key or corrupted data)" << std::endl;
        EVP_CIPHER_CTX_free(ctx);
        return "";
    }
    plaintext_len += len;
    
    // 清理
    EVP_CIPHER_CTX_free(ctx);
    
    // 返回解密后的字符串
    return std::string((char*)plaintext.data(), plaintext_len);
}

std::string AESCrypto::generateRandomKey()
{
    unsigned char key[AES_KEY_LENGTH];
    if (RAND_bytes(key, AES_KEY_LENGTH) != 1) {
        std::cerr << "生成随机密钥失败" << std::endl;
        return "";
    }
    return std::string((char*)key, AES_KEY_LENGTH);
}

