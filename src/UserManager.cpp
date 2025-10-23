#include "UserManager.h"
#include "sql.h"
#include <string>
#include "VerificationCode.h"
#include "Email.h"
bool UserManager::registerUser(RegisterRequest& info)
{
    SqlManager sql;
    if (!sql.Init("192.168.5.39","hyt","Test@1234","hyt",3306)) {
        printf("Database connection failed in registerUser.\n");
        return false;
    }

    // 1. 检查用户是否已经存在
    if(sql.userExists(info.username))
    {
        printf("数据库存在该账号，不可注册\n");
        return false;
    }
    else
    {
        // 2. 发送注册验证码
        printf("数据库里未查询到该账号，可注册，正在发送验证码...\n");
        EmailUtil eul;
        if(eul.sendVerificationCode(info.username)) {
            printf("发送邮箱成功\n");
            return true;
        } else {
            printf("发送邮箱失败\n");
            return false;
        }
    }
}

bool UserManager::loginUser(LoginRequest& info)
{
    SqlManager sql;
    if (!sql.Init("192.168.5.39","hyt","Test@1234","hyt",3306)) {
        printf("Database connection failed in loginUser.\n");
        return false;
    }
    if(sql.queryUser(info.username,info.password))
    {
        printf("数据库存在该用户，登陆成功");
        return true;
    }
    else
    {
        printf("登陆失败");
        return false;
    }
}

bool UserManager::recoverPassword(UpdatePasswordRequest& info)
{
    SqlManager sql;
    if (!sql.Init("192.168.5.39","hyt","Test@123478","hyt",3306)) {
        printf("Database connection failed in recoverPassword.\n");
        return false;
    }
    if(sql.UpdatePassword(info.username,info.password))
    {
        printf("修改成功");
        return true;
    }
    {
        printf("修改失败");
        return false;

    }
} 

bool UserManager::ForgotPassword(ForgetRequest &info)
{
    EmailUtil a;
    if(!a.isValidEmailFormat(info.username))
    {
        printf("邮箱格式不对\n");
        return false;
    }

    SqlManager sql;
    if (!sql.Init("192.168.5.39","hyt","Test@1234","hyt",3306)) {
        printf("Database connection failed in ForgotPassword.\n");
        return false;
    }

    // 1. 检查用户是否存在
    if(!sql.userExists(info.username))
    {
        printf("该用户不存在，无法找回密码\n");
        return false;
    }

    // 2. 发送忘记密码验证码
    printf("用户存在，正在发送忘记密码验证码...\n");
    if(a.sendVerificationCode(info.username)) {
        printf("发送邮箱成功\n");
        return true;
    } else {
        printf("发送邮箱失败\n");
        return false;
    }
}


bool UserManager::RegistrationVerification(RegisterIdentifyRequest &info)
{
   EmailUtil a;
   if(!a.isValidEmailFormat(info.username))
   {
    printf("邮箱格式不对");
    return false;
   }
  VerificationCodeManager manager;
  if(!manager.verifyCode(info.username,info.identify))
  {
    printf("验证码失败");
    return false;
  }
  
    // 验证码成功，继续执行数据库插入
    printf("验证成功");

    SqlManager sql;
    if (!sql.Init("192.168.5.39","hyt","Test@1234","hyt",3306)) {
        printf("Database connection failed in RegistrationVerification.\n");
        return false;
    }
    if (sql.InsertUser(info.username, info.password)) {
        printf("注册成功，用户已写入数据库");
        return true;
    }
    else
    {
        printf("注册失败，写入数据库时发生错误");
        return false;
    }
}

bool UserManager::ForgotPasswordIdentify(ForgetRequestIdenty &info)
{
    // 1. 验证验证码
    VerificationCodeManager manager;
    if(!manager.verifyCode(info.username, info.identify))
    {
        printf("验证码失败\n");
        return false;
    }
  
    printf("验证成功，正在修改密码...\n");

    // 2. 更新数据库中的密码
    SqlManager sql;
    if (!sql.Init("192.168.5.39","hyt","Test@1234","hyt",3306)) {
        printf("Database connection failed in ForgotPasswordIdentify.\n");
        return false;
    }

    if (sql.UpdatePassword(info.username, info.newpassword)) {
        printf("密码修改成功\n");
        return true;
    }
    else
    {
        printf("密码修改失败\n");
        return false;
    }
}
