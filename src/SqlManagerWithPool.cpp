/**
 * SqlManager使用连接池的示例代码
 * 
 * 这个文件展示了如何将现有的SqlManager改造为使用连接池
 * 你可以参考这个示例来修改src/sql.cpp中的所有方法
 */

#include "sql.h"
#include "ConnectionPool.h"
#include <cstdio>

/**
 * 示例：使用连接池的查询用户方法
 * 
 * 对比原来的实现：
 * - 原来：使用成员变量 conn
 * - 现在：从连接池获取连接，使用完自动归还
 */
bool SqlManager_QueryUserWithPool(const string& username, const string& password, int& userId) {
    // 使用RAII风格的ConnectionGuard，自动管理连接生命周期
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "Failed to get connection from pool\n");
        return false;
    }
    
    // 构建SQL（注意：这里仍然有SQL注入风险，建议改用预处理语句）
    string sql = "SELECT id FROM users WHERE username='" + username + "' AND password='" + password + "'";
    
    if (mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "queryUser (mysql_query) failed: %s\n", mysql_error(conn));
        return false;
    }
    
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        if(mysql_field_count(conn) > 0) {
            fprintf(stderr, "queryUser (mysql_store_result) failed: %s\n", mysql_error(conn));
        }
        return false;
    }
    
    bool found = (mysql_num_rows(res) > 0);
    if (found) {
        MYSQL_ROW row = mysql_fetch_row(res);
        if (row && row[0]) {
            userId = atoi(row[0]); 
        } else {
            found = false; 
        }
    }
    
    mysql_free_result(res);
    return found;
    
    // ConnectionGuard在这里自动释放连接回池
}

/**
 * 示例：使用连接池的插入用户方法
 */
bool SqlManager_InsertUserWithPool(const string& username, const string& password) {
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "Failed to get connection from pool\n");
        return false;
    }
    
    string sql = "INSERT INTO users (username, password) VALUES ('" + username + "', '" + password + "')";
    if(mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "InsertUser failed: %s\n", mysql_error(conn));
        return false;
    }
    return true;
}

/**
 * 在Application初始化时初始化连接池
 * 
 * 示例代码（添加到你的Application::initialize()方法中）：
 */
void InitializeConnectionPool_Example() {
    // 从配置文件加载配置（假设Config类已经加载）
    auto& pool = ConnectionPool::getInstance();
    
    bool success = pool.init(
        "127.0.0.1",      // host
        "root",           // user
        "123456",         // password
        "smart_home",     // database
        3306,             // port
        10                // pool_size
    );
    
    if (success) {
        printf("Database connection pool initialized successfully\n");
    } else {
        fprintf(stderr, "Failed to initialize database connection pool\n");
    }
}

/**
 * 如何修改现有的SqlManager类：
 * 
 * 方法1：完全改造（推荐）
 * - 删除SqlManager中的 MYSQL* conn 成员变量
 * - 每个方法开头添加 ConnectionGuard guard(ConnectionPool::getInstance());
 * - 所有使用 conn 的地方改为 guard.get()
 * 
 * 方法2：保持兼容
 * - 保留SqlManager的Init方法（但不创建连接）
 * - 在Init中初始化连接池
 * - 每个方法从连接池获取连接使用
 * 
 * 推荐使用方法1，更简洁且线程安全
 */

/**
 * 完整改造后的SqlManager::queryUser示例：
 */
/*
bool SqlManager::queryUser(const string& username, const string& password, int& userId) {
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "Failed to get connection from pool\n");
        return false;
    }
    
    string sql = "SELECT id FROM users WHERE username='" + username + "' AND password='" + password + "'";
    if (mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "queryUser (mysql_query) failed: %s\n", mysql_error(conn));
        return false;
    }
    
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        if(mysql_field_count(conn) > 0) {
            fprintf(stderr, "queryUser (mysql_store_result) failed: %s\n", mysql_error(conn));
        }
        return false;
    }
    
    bool found = (mysql_num_rows(res) > 0);
    if (found) {
        MYSQL_ROW row = mysql_fetch_row(res);
        if (row && row[0]) {
            userId = atoi(row[0]); 
        } else {
            found = false; 
        }
    }
    
    mysql_free_result(res);
    return found;
}
*/

