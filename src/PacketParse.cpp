#include "PacketParse.h"
using namespace std;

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
        string json(recvBuffer.begin()+5,recvBuffer.begin()+5+len);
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
    uint32_t len = jsonStr.size();
    packet.push_back((len >> 24) & 0xFF);
    packet.push_back((len >> 16) & 0xFF);
    packet.push_back((len >> 8) & 0xFF);
    packet.push_back(len & 0xFF);
    packet.insert(packet.end(),jsonStr.begin(),jsonStr.end());
    //insert����һ�����ݣ�push_back���ڵ����ֽ�
    return packet;
}
