#ifndef EMAIL_H
#define EMAIL_H

// ���乤����ͷ�ļ�
#include <string>
#include "VerificationCode.h"
#include <curl/curl.h>

class EmailUtil
{

public:
	//注册的邮箱格式是否正确
	static bool isValidEmailFormat(const std::string& email);
	//发送验证码
	bool sendVerificationCode(const std::string& email);
	//邮箱是否存在
	bool isEmailExist(const std::string& email);

};

#endif