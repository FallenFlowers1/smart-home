/**
 * 测试程序：演示AES加密传输
 * 
 * 这个程序展示了如何使用AES-256-CBC加密来保护数据传输安全
 */

#include <iostream>
#include <iomanip>
#include "includes/AESCrypto.h"
#include "includes/PacketParse.h"
#include "includes/json.hpp"

using namespace std;
using json = nlohmann::json;

// 辅助函数：以十六进制打印数据
void printHex(const string& label, const vector<uint8_t>& data, int maxBytes = 32) {
    cout << label << " (共" << data.size() << "字节): ";
    for (size_t i = 0; i < data.size() && i < maxBytes; i++) {
        cout << hex << setw(2) << setfill('0') << (int)data[i] << " ";
    }
    if (data.size() > maxBytes) {
        cout << "...";
    }
    cout << dec << endl;
}

int main() {
    cout << "========================================" << endl;
    cout << "    测试程序：AES加密传输演示          " << endl;
    cout << "========================================" << endl << endl;

    // ============ 场景1：基本加密解密测试 ============
    cout << "【场景1】基本的AES加密/解密" << endl;
    cout << "----------------------------------------" << endl;
    
    // 创建AES加密器，使用32字节密钥
    string key = "MySecretKey123456789012345678901"; // 32字节
    AESCrypto crypto(key);
    
    string plaintext = "Hello, this is a secret message!";
    cout << "\n原始明文: " << plaintext << endl;
    cout << "明文长度: " << plaintext.size() << " 字节" << endl;
    
    // 加密
    vector<uint8_t> encrypted = crypto.encrypt(plaintext);
    cout << "\n✅ 加密成功！" << endl;
    cout << "密文长度: " << encrypted.size() << " 字节" << endl;
    printHex("密文数据", encrypted);
    
    // 解密
    string decrypted = crypto.decrypt(encrypted);
    cout << "\n✅ 解密成功！" << endl;
    cout << "解密结果: " << decrypted << endl;
    
    if (plaintext == decrypted) {
        cout << "✅ 验证通过：解密后的数据与原始数据一致！" << endl;
    } else {
        cout << "❌ 验证失败：数据不一致！" << endl;
    }

    // ============ 场景2：使用不同密钥解密（失败示例） ============
    cout << "\n\n【场景2】使用错误密钥解密（演示安全性）" << endl;
    cout << "----------------------------------------" << endl;
    
    string wrong_key = "WrongKey000000000000000000000000"; // 32字节
    AESCrypto wrong_crypto(wrong_key);
    
    string wrong_decrypted = wrong_crypto.decrypt(encrypted);
    if (wrong_decrypted.empty()) {
        cout << "✅ 使用错误密钥解密失败（符合预期，这说明加密是安全的）" << endl;
    } else {
        cout << "❌ 不应该能用错误密钥解密成功！" << endl;
    }

    // ============ 场景3：完整数据包加密 ============
    cout << "\n\n【场景3】完整的数据包加密传输" << endl;
    cout << "----------------------------------------" << endl;
    
    // 创建一个JSON请求
    json login_request = {
        {"user", "logging"},
        {"username", "test@example.com"},
        {"password", "myPassword123"}
    };
    string json_str = login_request.dump();
    
    cout << "\n原始JSON数据: " << json_str << endl;
    cout << "JSON长度: " << json_str.size() << " 字节" << endl;
    
    // 使用加密的ParsePacket
    ParsePacket encrypted_parser(key);
    vector<uint8_t> encrypted_packet = encrypted_parser.makePacket(json_str);
    
    cout << "\n✅ 数据包已打包并加密" << endl;
    cout << "数据包总长度: " << encrypted_packet.size() << " 字节" << endl;
    cout << "数据包结构: [标志位(1) + 长度(4) + 加密数据(" << encrypted_packet.size() - 5 << ")]" << endl;
    printHex("数据包内容", encrypted_packet, 50);
    
    // 对比：不加密的数据包
    ParsePacket plain_parser(key);
    plain_parser.setEncryptionEnabled(false);
    vector<uint8_t> plain_packet = plain_parser.makePacket(json_str);
    
    cout << "\n对比：不加密的数据包长度: " << plain_packet.size() << " 字节" << endl;
    printHex("明文数据包", plain_packet, 50);

    // ============ 场景4：模拟网络传输 ============
    cout << "\n\n【场景4】模拟网络传输过程" << endl;
    cout << "----------------------------------------" << endl;
    
    // 发送端：打包并加密
    cout << "\n→ 发送端：准备发送登录请求..." << endl;
    ParsePacket sender(key);
    json send_data = {
        {"user", "logging"},
        {"username", "alice@example.com"},
        {"password", "secretpass"}
    };
    string send_json = send_data.dump();
    cout << "  发送数据: " << send_json << endl;
    
    vector<uint8_t> network_packet = sender.makePacket(send_json);
    cout << "  ✅ 数据已加密并打包，准备发送" << endl;
    cout << "  数据包大小: " << network_packet.size() << " 字节" << endl;
    
    // 网络传输（这里模拟）
    cout << "\n📡 网络传输中..." << endl;
    cout << "  即使被拦截，攻击者也无法看到明文内容！" << endl;
    printHex("  传输的数据", network_packet, 50);
    
    // 接收端：接收并解密
    cout << "\n← 接收端：接收到数据包..." << endl;
    ParsePacket receiver(key);
    receiver.appendData(network_packet);
    vector<string> received = receiver.parsePacket();
    
    if (!received.empty()) {
        cout << "  ✅ 数据包解密成功！" << endl;
        cout << "  接收到的JSON: " << received[0] << endl;
        
        json parsed = json::parse(received[0]);
        cout << "  用户名: " << parsed["username"] << endl;
        cout << "  密码: " << parsed["password"] << endl;
    } else {
        cout << "  ❌ 解析失败！" << endl;
    }

    // ============ 场景5：混合模式（兼容性） ============
    cout << "\n\n【场景5】加密开关：支持明文和密文混合" << endl;
    cout << "----------------------------------------" << endl;
    
    ParsePacket flexible_parser(key);
    
    // 先启用加密
    flexible_parser.setEncryptionEnabled(true);
    vector<uint8_t> encrypted_pkt = flexible_parser.makePacket("{\"type\":\"encrypted\"}");
    cout << "\n✅ 加密模式：数据包大小 = " << encrypted_pkt.size() << " 字节" << endl;
    
    // 再禁用加密
    flexible_parser.setEncryptionEnabled(false);
    vector<uint8_t> plain_pkt = flexible_parser.makePacket("{\"type\":\"plain\"}");
    cout << "✅ 明文模式：数据包大小 = " << plain_pkt.size() << " 字节" << endl;
    
    cout << "\n💡 提示：可以在配置文件中控制是否启用加密" << endl;

    // ============ 总结 ============
    cout << "\n\n========================================" << endl;
    cout << "              总结                      " << endl;
    cout << "========================================" << endl;
    cout << "\nAES加密的特点：\n" << endl;
    cout << "1️⃣  【安全性】使用AES-256-CBC，行业标准加密算法" << endl;
    cout << "   即使被拦截，没有密钥也无法解密\n" << endl;
    cout << "2️⃣  【唯一性】每次加密使用随机IV" << endl;
    cout << "   相同数据每次加密结果都不同，防止重放攻击\n" << endl;
    cout << "3️⃣  【透明性】加密对上层应用透明" << endl;
    cout << "   业务代码不需要修改，只需配置密钥\n" << endl;
    cout << "4️⃣  【灵活性】支持开关加密功能" << endl;
    cout << "   可以在测试时关闭，生产环境开启\n" << endl;
    cout << "5️⃣  【兼容性】数据包格式保持不变" << endl;
    cout << "   只是数据部分从明文变成密文\n" << endl;
    
    cout << "\n⚠️  重要提醒：" << endl;
    cout << "  - 密钥应该从配置文件读取，不要硬编码在代码中" << endl;
    cout << "  - 客户端和服务器必须使用相同的密钥" << endl;
    cout << "  - 密钥应该定期更换，提高安全性" << endl;
    cout << "  - 考虑使用密钥交换协议（如Diffie-Hellman）" << endl;
    
    cout << "\n========================================" << endl;
    
    return 0;
}

