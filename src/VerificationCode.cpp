#include "VerificationCode.h"
#include <random>
using namespace std;

// 在类外定义并初始化静态成员变量
std::unordered_map<string, string> VerificationCodeManager::sentCodes;

string VerificationCodeManager::generateCode(int length)
{
    static const char chars[] = "0123456789";
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(0, 9);
    string code;
    for(int i = 0;i<length;i++)
    {
        code += chars[dis(gen)];
    }
    return code;
}

void VerificationCodeManager::saveCode(const string &email, const string &code)
{
    sentCodes[email]  = code;
}

bool VerificationCodeManager::verifyCode(const string &email, const string &code)
{
   auto it = sentCodes.find(email);
   if(it!=sentCodes.end()&&it->second == code)
   {
    sentCodes.erase(it);
    return true;
   }
   return false;
    
}
