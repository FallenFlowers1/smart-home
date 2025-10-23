
#ifndef VC_H
#define VC_H

#include <string>
#include <unordered_map>
using std::string;
#include "VerificationCode.h"
#include <random>
// ��֤�������
class VerificationCodeManager {
public:
	// 生产6位验证码
	string generateCode(int length = 6);

	// 邮箱为键，验证码为值，保存在哈希表里
	void saveCode(const string& email, const string& code);

	// 根据传入的参数与哈希表记录的键值做比对
	bool verifyCode(const string& email, const string& code);

private:
	static std::unordered_map<string, string> sentCodes;
};

#endif