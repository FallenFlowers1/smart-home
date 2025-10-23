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
