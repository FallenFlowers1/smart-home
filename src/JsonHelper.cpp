#include "JsonHelper.h"

using json = nlohmann::json;
using std::string;




string Response::makeRegisterResponse(int code, const string &error)
{
    json j;
    j["code"] = code;
    if (error.empty())
        j["error"] = nullptr;
    else
        j["error"] = error;
    return j.dump();
}

bool RegisterJsonHelper::Parse(const string& jsonStr, RegisterRequest& info)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("username") || !j.contains("password"))
            return false;
        if (!j["username"].is_string() || !j["password"].is_string())
            return false;
        info.username = j["username"];
        info.password = j["password"];
        
        return true;
    }
    catch (...) {
        return false;
    }
}

bool LoginJsonHelper::Parse(const string& jsonStr, LoginRequest& info)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("username") || !j.contains("password"))
            return false;
        if (!j["username"].is_string() || !j["password"].is_string())
            return false;
        info.username = j["username"];
        info.password = j["password"];
        return true;
    }
    catch (...) {
        return false;
    }
}

bool UpdateJsonHelper::Parse(const string& jsonStr, UpdatePasswordRequest& info)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("username") || !j.contains("password") || !j.contains("identify"))
            return false;
        if (!j["username"].is_string() || !j["password"].is_string() || !j["identify"].is_string())
            return false;
        info.username = j["username"];
        info.password = j["password"];
        info.identify = j["identify"];
        return true;
    }
    catch (...) {
        return false;
    }
}

string GetUserJsonHelper::GetUserType(const string &jsonStr)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("user"))
            return "";
        if (!j["user"].is_string())
            return "";
        return j["user"].get<string>();
    }
    catch (...) {
        return "";
    }
}

bool RegisterIdentifyJsonHelper::Parse(const string &jsonStr, RegisterIdentifyRequest &info)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("username") || !j.contains("password")||!j.contains("identify"))
            return false;
        if (!j["username"].is_string() || !j["password"].is_string())
            return false;
        info.username = j["username"];
        info.password = j["password"];
        info.identify = j["identify"];
        return true;
    }
    catch (...) {
        return false;
    }
    return false;
}

bool ForgetRequestJsonHelper::Parse(const string& jsonStr, ForgetRequest& info)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("username"))
            return false;
        if (!j["username"].is_string())
            return false;
        info.username = j["username"];
        return true;
    }
    catch (...) {
        return false;
    }
}

bool ForgetRequestIdentyJsonHelper::Parse(const string& jsonStr, ForgetRequestIdenty& info)
{
    try {
        json j = json::parse(jsonStr);
        if (!j.contains("username") || !j.contains("identify") || !j.contains("newpassword"))
            return false;
        if (!j["username"].is_string() || !j["identify"].is_string() || !j["newpassword"].is_string())
            return false;
        info.username = j["username"];
        info.identify = j["identify"];
        info.newpassword = j["newpassword"];
        return true;
    }
    catch (...) {
        return false;
    }
}
