#ifndef PACKETPARSE_H
#define PACKETPARSE_H
#include <cstdio>
#include <vector>
#include <iostream>
#include <string>
#include <cstdint>

using std::string;
using std::vector;
class ParsePacket
{
public:
    void appendData(const vector<uint8_t>&newData );//uint8_t��ͬ��char,��ʾһ���ֽ�
    vector<string> parsePacket();
    vector<uint8_t> makePacket(const string&jsonStr,uint8_t flag = 0xAA);
    private:
    vector<uint8_t> recvBuffer;
};


#endif
