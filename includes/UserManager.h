#ifndef USERMANAGER_H
#define USERMANAGER_H
#include "sql.h"
#include "JsonHelper.h"
#include "PacketParse.h"
#include "Snowflake.h"
#include <string>
#include "protocol.h"
using namespace std;

class UserManager
{
public:
UserManager(SqlManager* sql);
~UserManager()=default;
ServiceResult registerUser(RegisterRequest & info);
ServiceResult loginUser(LoginRequest& info);
ServiceResult recoverPassword(UpdatePasswordRequest& info);
ServiceResult ForgotPassword(ForgetRequest& info);
ServiceResult RegistrationVerification(RegisterIdentifyRequest& info);
ServiceResult ForgotPasswordIdentify(ForgetRequestIdenty &info);

private:
SqlManager* sql_manager_;
Snowflake snowflake_;

};

#endif
