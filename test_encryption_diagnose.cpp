/**
 * AES-GCM 加密诊断工具
 * 用于测试和诊断客户端-服务器的加密问题
 */

#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include "includes/AESCrypto.h"
#include "includes/PacketParse.h"

using namespace std;

// 打印十六进制数据
void printHex(const string& label, const uint8_t* data, size_t len) {
    cout << label << " (" << len << " bytes): ";
    for (size_t i = 0; i < len; i++) {
        cout << hex << setw(2) << setfill('0') << (int)data[i];
        if ((i + 1) % 16 == 0) cout << "\n                ";
        else if ((i + 1) % 4 == 0) cout << " ";
    }
    cout << dec << endl;
}

void printHex(const string& label, const vector<uint8_t>& data) {
    printHex(label, data.data(), data.size());
}

void printHex(const string& label, const string& data) {
    printHex(label, (const uint8_t*)data.data(), data.size());
}

// 测试1：验证密钥
void testKeyFormat() {
    cout << "\n========== 测试1：密钥格式验证 ==========" << endl;
    
    string key1 = "MySecretKey123456789012345678901";
    cout << "密钥字符串: \"" << key1 << "\"" << endl;
    cout << "密钥长度: " << key1.length() << " 字节" << endl;
    
    // 打印密钥的十六进制表示
    printHex("密钥(HEX)", key1);
    
    // 打印每个字符的ASCII值
    cout << "\n密钥的ASCII码:\n";
    for (size_t i = 0; i < key1.length(); i++) {
        cout << "  [" << i << "] '" << key1[i] << "' = 0x" 
             << hex << setw(2) << setfill('0') << (int)(uint8_t)key1[i] << dec;
        if ((i + 1) % 4 == 0) cout << endl;
    }
    cout << endl;
}

// 测试2：加密解密循环测试
void testEncryptDecrypt() {
    cout << "\n========== 测试2：加密/解密循环测试 ==========" << endl;
    
    string key = "MySecretKey123456789012345678901";
    AESCrypto crypto(key);
    
    string plaintext = "{\"type\":\"login\",\"username\":\"test\",\"password\":\"123456\"}";
    cout << "原始明文: " << plaintext << endl;
    cout << "明文长度: " << plaintext.length() << " 字节" << endl;
    
    // 加密
    cout << "\n--- 加密过程 ---" << endl;
    vector<uint8_t> ciphertext = crypto.encrypt(plaintext);
    
    if (ciphertext.empty()) {
        cout << "[ERROR] 加密失败！" << endl;
        return;
    }
    
    cout << "密文总长度: " << ciphertext.size() << " 字节" << endl;
    cout << "  - IV:   12 字节" << endl;
    cout << "  - Tag:  16 字节" << endl;
    cout << "  - 数据: " << (ciphertext.size() - 28) << " 字节" << endl;
    
    // 提取各部分
    vector<uint8_t> iv(ciphertext.begin(), ciphertext.begin() + 12);
    vector<uint8_t> tag(ciphertext.begin() + 12, ciphertext.begin() + 28);
    vector<uint8_t> encrypted(ciphertext.begin() + 28, ciphertext.end());
    
    printHex("\nIV", iv);
    printHex("Tag", tag);
    printHex("加密数据(前32字节)", encrypted.data(), min(32, (int)encrypted.size()));
    
    // 解密
    cout << "\n--- 解密过程 ---" << endl;
    string decrypted = crypto.decrypt(ciphertext);
    
    if (decrypted.empty()) {
        cout << "[ERROR] 解密失败！" << endl;
        return;
    }
    
    cout << "解密后明文: " << decrypted << endl;
    
    // 验证
    if (plaintext == decrypted) {
        cout << "[SUCCESS] ✅ 加密/解密成功，数据一致！" << endl;
    } else {
        cout << "[ERROR] ❌ 解密后的数据与原文不一致！" << endl;
    }
}

// 测试3：完整数据包格式测试
void testCompletePacket() {
    cout << "\n========== 测试3：完整数据包格式测试 ==========" << endl;
    
    string key = "MySecretKey123456789012345678901";
    ParsePacket parser(key);
    
    string json = "{\"code\":200,\"message\":\"success\"}";
    cout << "JSON数据: " << json << endl;
    
    // 创建数据包
    cout << "\n--- 发送端：创建数据包 ---" << endl;
    vector<uint8_t> packet = parser.makePacket(json, 0xAA);
    
    cout << "数据包总长度: " << packet.size() << " 字节" << endl;
    
    // 解析包头
    uint8_t flag = packet[0];
    uint32_t length = (packet[1] << 24) | (packet[2] << 16) | (packet[3] << 8) | packet[4];
    
    cout << "包头结构:" << endl;
    cout << "  - Flag:   0x" << hex << setw(2) << setfill('0') << (int)flag << dec << endl;
    cout << "  - Length: " << length << " 字节 (数据部分)" << endl;
    cout << "  - 总长度: " << packet.size() << " 字节 (包头5字节 + 数据" << length << "字节)" << endl;
    
    // 打印完整数据包（十六进制）
    cout << "\n完整数据包(HEX):" << endl;
    printHex("  包头", packet.data(), 5);
    printHex("  IV", packet.data() + 5, 12);
    printHex("  Tag", packet.data() + 17, 16);
    printHex("  密文(前32字节)", packet.data() + 33, min(32, (int)(packet.size() - 33)));
    
    // 接收端解析
    cout << "\n--- 接收端：解析数据包 ---" << endl;
    ParsePacket receiver(key);
    receiver.appendData(packet);
    vector<string> messages = receiver.parsePacket();
    
    if (messages.empty()) {
        cout << "[ERROR] ❌ 解析失败，没有提取到消息！" << endl;
        return;
    }
    
    cout << "解析出的消息数量: " << messages.size() << endl;
    cout << "解析出的JSON: " << messages[0] << endl;
    
    // 验证
    if (json == messages[0]) {
        cout << "[SUCCESS] ✅ 数据包创建和解析成功！" << endl;
    } else {
        cout << "[ERROR] ❌ 解析后的数据与原文不一致！" << endl;
    }
}

// 测试4：模拟接收客户端数据
void testClientDataFormat() {
    cout << "\n========== 测试4：客户端数据格式验证 ==========" << endl;
    cout << "\n请提供客户端发送的原始数据包（十六进制格式）" << endl;
    cout << "示例格式: AA 00 00 00 3C 01 02 03..." << endl;
    cout << "或者按Enter跳过此测试" << endl;
    cout << "\n输入: ";
    
    string input;
    getline(cin, input);
    
    if (input.empty()) {
        cout << "跳过客户端数据测试" << endl;
        return;
    }
    
    // 解析十六进制输入
    vector<uint8_t> clientData;
    for (size_t i = 0; i < input.length(); i++) {
        if (isxdigit(input[i])) {
            string byteStr;
            byteStr += input[i];
            if (i + 1 < input.length() && isxdigit(input[i + 1])) {
                byteStr += input[++i];
            }
            clientData.push_back(stoi(byteStr, nullptr, 16));
        }
    }
    
    if (clientData.size() < 5) {
        cout << "[ERROR] 数据太短，至少需要5字节包头" << endl;
        return;
    }
    
    cout << "\n接收到的数据:" << endl;
    printHex("原始数据", clientData);
    
    // 解析包头
    uint8_t flag = clientData[0];
    uint32_t length = (clientData[1] << 24) | (clientData[2] << 16) | 
                      (clientData[3] << 8) | clientData[4];
    
    cout << "\n包头分析:" << endl;
    cout << "  - Flag: 0x" << hex << setw(2) << setfill('0') << (int)flag << dec << endl;
    cout << "  - Length: " << length << " 字节" << endl;
    cout << "  - 实际数据长度: " << (clientData.size() - 5) << " 字节" << endl;
    
    if (clientData.size() < 5 + length) {
        cout << "[WARNING] ⚠️  数据不完整！期望 " << length << " 字节，实际只有 " 
             << (clientData.size() - 5) << " 字节" << endl;
    }
    
    // 尝试解密
    string key = "MySecretKey123456789012345678901";
    ParsePacket parser(key);
    parser.appendData(clientData);
    vector<string> messages = parser.parsePacket();
    
    if (messages.empty()) {
        cout << "\n[ERROR] ❌ 解密失败！" << endl;
        cout << "\n可能的原因:" << endl;
        cout << "  1. 密钥不一致 - 请确认客户端使用的密钥是: \"" << key << "\"" << endl;
        cout << "  2. IV/Tag顺序不对 - 应该是 [IV(12)][Tag(16)][密文]" << endl;
        cout << "  3. 数据损坏 - 检查网络传输是否完整" << endl;
        cout << "  4. 加密模式不对 - 必须使用 AES-256-GCM" << endl;
    } else {
        cout << "\n[SUCCESS] ✅ 解密成功！" << endl;
        cout << "解密后的数据: " << messages[0] << endl;
    }
}

// 测试5：密钥比较工具
void testKeyComparison() {
    cout << "\n========== 测试5：密钥比较工具 ==========" << endl;
    cout << "\n服务器配置的密钥: \"MySecretKey123456789012345678901\"" << endl;
    cout << "请输入客户端使用的密钥（直接粘贴字符串）: ";
    
    string clientKey;
    getline(cin, clientKey);
    
    string serverKey = "MySecretKey123456789012345678901";
    
    cout << "\n比较结果:" << endl;
    cout << "  服务器密钥长度: " << serverKey.length() << " 字节" << endl;
    cout << "  客户端密钥长度: " << clientKey.length() << " 字节" << endl;
    
    if (serverKey == clientKey) {
        cout << "\n[SUCCESS] ✅ 密钥完全一致！" << endl;
    } else {
        cout << "\n[ERROR] ❌ 密钥不一致！" << endl;
        cout << "\n逐字节比较:" << endl;
        
        size_t maxLen = max(serverKey.length(), clientKey.length());
        for (size_t i = 0; i < maxLen; i++) {
            cout << "  [" << setw(2) << i << "] ";
            
            if (i < serverKey.length()) {
                cout << "服务器: '" << serverKey[i] << "' (0x" 
                     << hex << setw(2) << setfill('0') << (int)(uint8_t)serverKey[i] << dec << ")";
            } else {
                cout << "服务器: (无)     ";
            }
            
            cout << "  |  ";
            
            if (i < clientKey.length()) {
                cout << "客户端: '" << clientKey[i] << "' (0x" 
                     << hex << setw(2) << setfill('0') << (int)(uint8_t)clientKey[i] << dec << ")";
            } else {
                cout << "客户端: (无)";
            }
            
            if (i < serverKey.length() && i < clientKey.length()) {
                if (serverKey[i] == clientKey[i]) {
                    cout << "  ✓";
                } else {
                    cout << "  ✗ 不同！";
                }
            }
            cout << endl;
        }
    }
}

int main() {
    cout << "=====================================" << endl;
    cout << "  AES-GCM 加密诊断工具" << endl;
    cout << "=====================================" << endl;
    
    // 运行所有基础测试
    testKeyFormat();
    testEncryptDecrypt();
    testCompletePacket();
    
    // 交互式测试
    cout << "\n\n=====================================" << endl;
    cout << "  交互式诊断" << endl;
    cout << "=====================================" << endl;
    
    testClientDataFormat();
    testKeyComparison();
    
    cout << "\n\n=====================================" << endl;
    cout << "  诊断完成" << endl;
    cout << "=====================================" << endl;
    cout << "\n如果所有基础测试都通过，但客户端仍然解密失败，" << endl;
    cout << "请检查以下几点：" << endl;
    cout << "  1. 客户端和服务器的密钥字符串必须完全一致（包括大小写）" << endl;
    cout << "  2. 客户端必须使用 AES-256-GCM 模式" << endl;
    cout << "  3. 数据包格式必须是: [Flag][Length][IV(12)][Tag(16)][密文]" << endl;
    cout << "  4. Length 必须是大端序（Big-Endian）32位整数" << endl;
    cout << "  5. 客户端不能对密钥做任何转换（不要hex编码/解码）" << endl;
    
    return 0;
}

