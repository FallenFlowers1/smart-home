#include "PacketParse.h"
#include "Config.h"
using namespace std;

ParsePacket::ParsePacket() 
    : crypto_(new AESCrypto(Config::AES_KEY)), 
      encryption_enabled_(Config::ENCRYPTION_ENABLED)  // 从配置文件读取
{
}

ParsePacket::ParsePacket(const std::string& aes_key)
    : crypto_(new AESCrypto(aes_key)),
      encryption_enabled_(true)
{
}

void ParsePacket::setEncryptionEnabled(bool enabled) {
    encryption_enabled_ = enabled;
}

bool ParsePacket::isEncryptionEnabled() const {
    return encryption_enabled_;
}

void ParsePacket::appendData(const vector<uint8_t> &newData)
{
    recvBuffer.insert(recvBuffer.end(),newData.begin(),newData.end());
}

vector<string> ParsePacket::parsePacket()
{
    vector<string> result;
    uint32_t len = 0;
    while(recvBuffer.size()>=5)
    {
        // 打印前5个字节，调试用
        printf("flag: 0x%02X, len bytes: 0x%02X 0x%02X 0x%02X 0x%02X\n", recvBuffer[0], recvBuffer[1], recvBuffer[2], recvBuffer[3], recvBuffer[4]);
        len = (recvBuffer[1]<<24) | (recvBuffer[2]<<16) | (recvBuffer[3]<<8) | recvBuffer[4];
        printf("解析出的len: %u\n", len);
        if(recvBuffer.size()<5+len)
        {
            cout<<"长度小于标准头"<<endl;
            break;
        }
        
        // 提取数据部分
        vector<uint8_t> data(recvBuffer.begin()+5, recvBuffer.begin()+5+len);
        
        string json;
        if (encryption_enabled_) {
            // 智能检测：判断是加密数据还是明文数据
            bool is_plaintext = false;
            
            // 检测方法：JSON明文通常以 '{' 或 '[' 开头
            if (data.size() > 0 && (data[0] == '{' || data[0] == '[')) {
                // 进一步验证：检查是否像JSON字符串
                string test_str(data.begin(), data.end());
                if (test_str.find("\"") != string::npos || test_str.find(":") != string::npos) {
                    is_plaintext = true;
                    cout << "[INFO] 检测到明文JSON数据（客户端未加密）" << endl;
                }
            }
            
            if (is_plaintext) {
                // 客户端发送的是明文，直接使用
                json = string(data.begin(), data.end());
                cout << "[DEBUG] 使用明文数据: " << json << endl;
            } else {
                // 客户端发送的是加密数据，进行解密
                cout << "[DEBUG] 收到加密数据包，数据长度: " << data.size() << " 字节" << endl;
                if (data.size() >= 28) {
                    cout << "[DEBUG] IV (前12字节): ";
                    for (int i = 0; i < 12 && i < data.size(); i++) {
                        printf("%02x", data[i]);
                    }
                    cout << endl;
                    cout << "[DEBUG] Tag (12-28字节): ";
                    for (int i = 12; i < 28 && i < data.size(); i++) {
                        printf("%02x", data[i]);
                    }
                    cout << endl;
                    cout << "[DEBUG] 密文长度: " << (data.size() - 28) << " 字节" << endl;
                } else {
                    cout << "[ERROR] 数据包太短，无法解密（至少需要28字节）" << endl;
                }
                
                // 解密数据
                json = crypto_->decrypt(data);
                if (json.empty()) {
                    cout << "[ERROR] 解密失败，跳过此数据包" << endl;
                    recvBuffer.erase(recvBuffer.begin(), recvBuffer.begin()+5+len);
                    continue;
                }
                cout << "[DEBUG] 数据包已解密，明文: " << json << endl;
            }
        } else {
            // 不加密，直接转换为字符串
            json = string(data.begin(), data.end());
        }
        
        result.push_back(json);
        cout << "[DEBUG] Pushed a packet to result, size is now: " << result.size() << endl;
        recvBuffer.erase(recvBuffer.begin(),recvBuffer.begin()+5+len);
    }
    cout << "recvBuffer.size()=" << recvBuffer.size() << endl;
    cout << "len=" << len << endl;
    return result;
}

vector<uint8_t> ParsePacket::makePacket(const string &jsonStr, uint8_t flag)
{
    vector<uint8_t> packet;
    packet.push_back(flag);
    
    vector<uint8_t> data;
    if (encryption_enabled_) {
        // 加密数据
        data = crypto_->encrypt(jsonStr);
        cout << "[DEBUG] 数据包已加密，明文长度: " << jsonStr.size() 
             << ", 密文长度: " << data.size() << endl;
    } else {
        // 不加密，直接转换为字节
        data = vector<uint8_t>(jsonStr.begin(), jsonStr.end());
    }
    
    uint32_t len = data.size();
    packet.push_back((len >> 24) & 0xFF);
    packet.push_back((len >> 16) & 0xFF);
    packet.push_back((len >> 8) & 0xFF);
    packet.push_back(len & 0xFF);
    packet.insert(packet.end(), data.begin(), data.end());
    //insert����һ�����ݣ�push_back���ڵ����ֽ�
    return packet;
}
