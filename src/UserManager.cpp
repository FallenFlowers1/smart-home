#include "UserManager.h"
#include "sql.h"
#include <string>
#include "VerificationCode.h"
#include "Email.h"
#include "Snowflake.h"
#include "json.hpp"

UserManager::UserManager(SqlManager* sql)
    : sql_manager_(sql), snowflake_(1)
{

}

ServiceResult UserManager::registerUser(RegisterRequest &info)
{
    // 1. 检查用户是否已经存在
    if(sql_manager_->userExists(info.username))
    {
        printf("数据库存在该账号，不可注册\n");
        return ServiceResult::Error(ServiceCode::AlreadyExists, "User already exists.");
    }
    else
    {
        // 2. 发送注册验证码
        printf("数据库里未查询到该账号，可注册，正在发送验证码...\n");
        EmailUtil eul;
        if(eul.sendVerificationCode(info.username)) {
            printf("发送邮箱成功\n");
            return ServiceResult::OK("Verification code sent.");
        } else {
            printf("发送邮箱失败\n");
            return ServiceResult::Error(ServiceCode::InternalError, "Failed to send email.");
        }
    }
}

ServiceResult UserManager::loginUser(LoginRequest& info)
{
    printf("===== 登录请求开始 =====\n");
    printf("[DEBUG] 接收到的用户名: %s\n", info.username.c_str());
    printf("[DEBUG] 接收到的密码: %s (长度: %zu)\n", info.password.c_str(), info.password.length());
    
    int userId = -1;
    
    // 验证用户名和密码，并获取userId
    if(sql_manager_->queryUser(info.username, info.password, userId))
    {
        printf("✅ 数据库验证成功！userId: %d\n", userId);
        
        // 生成新的Token
        int64_t token = snowflake_.nextId();
        printf("[DEBUG] Generated Token: %lld\n", (long long)token);
        
        // 将Token保存到数据库的users表中
        std::string tokenStr = std::to_string(token);
        if (!sql_manager_->updateUserToken(info.username, tokenStr)) {
            printf("⚠️  Warning: Failed to save token to database\n");
        }
        
        // 返回登录成功的结果
        nlohmann::json data;
        data["token"] = tokenStr;
        data["userId"] = userId;
        printf("===== 登录请求结束（成功）=====\n");
        return ServiceResult::OK("Login successful", data);
    }
    else
    {
        printf("❌ 登录失败！数据库中未找到匹配的用户名和密码\n");
        printf("===== 登录请求结束（失败）=====\n");
        return ServiceResult::Error(ServiceCode::InvalidCredentials, "Invalid username or password.");
    }
}

ServiceResult UserManager::recoverPassword(UpdatePasswordRequest& info)
{
    if(sql_manager_->UpdatePassword(info.username, info.password))
    {
        printf("修改成功\n");
        return ServiceResult::OK("Password updated successfully.");
    }
    else
    {
        printf("修改失败\n");
        return ServiceResult::Error(ServiceCode::Failed, "Failed to update password.");
    }
} 

ServiceResult UserManager::ForgotPassword(ForgetRequest &info)
{
    EmailUtil a;
    if(!a.isValidEmailFormat(info.username))
    {
        printf("邮箱格式不对\n");
        return ServiceResult::Error(ServiceCode::InvalidInput, "Invalid email format.");
    }

    // 1. 检查用户是否存在
    if(!sql_manager_->userExists(info.username))
    {
        printf("该用户不存在，无法找回密码\n");
        return ServiceResult::Error(ServiceCode::NotFound, "User not found.");
    }

    // 2. 发送忘记密码验证码
    printf("用户存在，正在发送忘记密码验证码...\n");
    if(a.sendVerificationCode(info.username)) {
        printf("发送邮箱成功\n");
        return ServiceResult::OK("Verification code sent for password reset.");
    } else {
        printf("发送邮箱失败\n");
        return ServiceResult::Error(ServiceCode::InternalError, "Failed to send email.");
    }
}


ServiceResult UserManager::RegistrationVerification(RegisterIdentifyRequest &info)
{
    EmailUtil a;
    if(!a.isValidEmailFormat(info.username))
    {
        printf("邮箱格式不对\n");
        return ServiceResult::Error(ServiceCode::InvalidInput, "Invalid email format.");
    }
    
    VerificationCodeManager manager;
    if(!manager.verifyCode(info.username, info.identify))
    {
        printf("验证码失败\n");
        return ServiceResult::Error(ServiceCode::InvalidCredentials, "Verification code is wrong.");
    }
  
    // 验证码成功，继续执行数据库插入
    printf("验证成功\n");

    if (sql_manager_->InsertUser(info.username, info.password)) {
        printf("注册成功，用户已写入数据库\n");
        return ServiceResult::OK("User registered successfully.");
    }
    else
    {
        printf("注册失败，写入数据库时发生错误\n");
        return ServiceResult::Error(ServiceCode::InternalError, "Failed to write user to database.");
    }
}

ServiceResult UserManager::ForgotPasswordIdentify(ForgetRequestIdenty &info)
{
    // 1. 验证验证码
    VerificationCodeManager manager;
    if(!manager.verifyCode(info.username, info.identify))
    {
        printf("验证码失败\n");
        return ServiceResult::Error(ServiceCode::InvalidCredentials, "Verification code is wrong.");
    }
  
    printf("验证成功，正在修改密码...\n");

    // 2. 更新数据库中的密码
    if (sql_manager_->UpdatePassword(info.username, info.newpassword)) {
        printf("密码修改成功\n");
        return ServiceResult::OK("Password updated successfully.");
    }
    else
    {
        printf("密码修改失败\n");
        return ServiceResult::Error(ServiceCode::InternalError, "Failed to update password in database.");
    }
}
