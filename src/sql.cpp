#include "sql.h"
#include <cstdio> // For fprintf and stderr

SqlManager::SqlManager():conn(nullptr){}

SqlManager::~SqlManager()
{
    if (conn) {
        mysql_close(conn);
    }
}

bool SqlManager::Init(const string& host, const string& user, const string& password, const string& db, unsigned int port /*= 3306*/)
{
    conn = mysql_init(nullptr);
    if(!conn) {
        fprintf(stderr, "mysql_init failed\n");
        return false;
    }
    
    if(!mysql_real_connect(conn, host.c_str(), user.c_str(), password.c_str(), db.c_str(), port, nullptr, 0)) {
        fprintf(stderr, "mysql_real_connect failed: %s\n", mysql_error(conn));
        mysql_close(conn);
        conn = nullptr;
        return false;
    }
    
    return true;
}

bool SqlManager::InsertUser(const string &username, const string &password)
{
    string sql = "INSERT INTO users (username, password) VALUES ('" + username + "', '" + password + "')";
    if(mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "InsertUser failed: %s\n", mysql_error(conn));
        return false;
    }
    return true;
}

bool SqlManager::queryUser(const string &username, const string &password)
{
    string sql = "SELECT * FROM users WHERE username='" + username + "' AND password='" + password + "'";
    if (mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "queryUser (mysql_query) failed: %s\n", mysql_error(conn));
        return false;
    }
    
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        // 这不一定是错误，例如对于没有返回结果集的查询（如INSERT），但对于SELECT是错误
        if(mysql_field_count(conn) > 0) {
            fprintf(stderr, "queryUser (mysql_store_result) failed: %s\n", mysql_error(conn));
            return false;
        }
        return true; // 对于没有结果集的查询，认为成功
    }
    
    bool found = (mysql_num_rows(res) > 0);
    mysql_free_result(res);
    return found;
}

bool SqlManager::userExists(const string &username)
{
    string sql = "SELECT * FROM users WHERE username='" + username + "'";
    if (mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "userExists (mysql_query) failed: %s\n", mysql_error(conn));
        return false;
    }
    
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        if(mysql_field_count(conn) > 0) {
            fprintf(stderr, "userExists (mysql_store_result) failed: %s\n", mysql_error(conn));
        }
        // 如果没有结果集，意味着用户不存在
        return false;
    }
    
    bool found = (mysql_num_rows(res) > 0);
    mysql_free_result(res);
    return found;
}

bool SqlManager::UpdatePassword(const string& username, const string& newPassword)
{
    string sql = "UPDATE users SET password='" + newPassword + "' WHERE username='" + username + "'";
    if(mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "UpdatePassword failed: %s\n", mysql_error(conn));
        return false;
    }
    return true;
}

bool SqlManager::DeleteData(const string &username)
{
    string sql = "DELETE FROM users WHERE username='" + username + "'";
    if(mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "DeleteData failed: %s\n", mysql_error(conn));
        return false;
    }
    return true;
}

// --- Device Management ---

bool SqlManager::insertDevice(const std::string& deviceId, const std::string& deviceName, const std::string& type, int roomId)
{
    // 注意：这里的实现方式容易受到SQL注入攻击。在生产环境中，应使用预处理语句（prepared statements）。
    char sql[1024];
    // 假设新绑定的设备状态为1（已绑定），在线状态为1（在线）
    snprintf(sql, sizeof(sql), "INSERT INTO device (deviceid, devicename, type, roomid, status, online) VALUES ('%s', '%s', '%s', %d, 1, 1)",
             deviceId.c_str(), deviceName.c_str(), type.c_str(), roomId);

    if(mysql_query(conn, sql) != 0) {
        fprintf(stderr, "insertDevice failed: %s\n", mysql_error(conn));
        return false;
    }
    return true;
}

bool SqlManager::deviceExists(const std::string& deviceId)
{
    char sql[256];
    snprintf(sql, sizeof(sql), "SELECT deviceid FROM device WHERE deviceid='%s'", deviceId.c_str());

    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "deviceExists (mysql_query) failed: %s\n", mysql_error(conn));
        return false; // 查询失败，保守地返回false
    }
    
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        if(mysql_field_count(conn) > 0) {
            fprintf(stderr, "deviceExists (mysql_store_result) failed: %s\n", mysql_error(conn));
        }
        return false; // 没有结果集，意味着设备不存在
    }
    
    bool found = (mysql_num_rows(res) > 0);
    mysql_free_result(res);
    return found;
}
