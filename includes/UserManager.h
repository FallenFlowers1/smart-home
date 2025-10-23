#ifndef USERMANAGER_H
#define USERMANAGER_H
#include "sql.h"
#include "JsonHelper.h"
#include "PacketParse.h"
#include <string>
#include "protocol.h"
using namespace std;

class UserManager
{
public:
UserManager()=default;
~UserManager()=default;
bool registerUser(RegisterRequest & info);
bool loginUser(LoginRequest& info);
bool recoverPassword(UpdatePasswordRequest& info);
bool ForgotPassword(ForgetRequest& info);
bool RegistrationVerification(RegisterIdentifyRequest& info);
bool ForgotPasswordIdentify(ForgetRequestIdenty &info);

private:

};

#endif