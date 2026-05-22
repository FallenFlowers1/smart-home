#ifndef PACKETPARSE_H
#define PACKETPARSE_H
#include <cstdio>
#include <vector>
#include <iostream>
#include <string>
#include <cstdint>
#include <memory>
#include "AESCrypto.h"

using std::string;
using std::vector;
class ParsePacket
{
public:
    ParsePacket();
    ParsePacket(const std::string& aes_key);  // 使用指定密钥
    
    void appendData(const vector<uint8_t>&newData );//uint8_t��ͬ��char,��ʾһ���ֽ�
    vector<string> parsePacket();
    vector<uint8_t> makePacket(const string&jsonStr,uint8_t flag = 0xAA);
    
    // 启用/禁用加密
    void setEncryptionEnabled(bool enabled);
    bool isEncryptionEnabled() const;
    
private:
    vector<uint8_t> recvBuffer;
    std::unique_ptr<AESCrypto> crypto_;  // AES加密器
    bool encryption_enabled_;  // 是否启用加密
};


#endif
