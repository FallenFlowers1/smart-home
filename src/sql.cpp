#include "sql.h"
#include "ConnectionPool.h"  // 使用连接池
#include <iostream>  // For std::cout, std::endl
#include <cstdio> // For fprintf and stderr
#include <cstring> // For strlen, memset, memcpy

SqlManager::SqlManager():conn(nullptr), initialized_(false) {}

SqlManager::~SqlManager()
{
    // 不再需要关闭单一连接，连接池会统一管理
    // 保留旧代码以防万一，但通常 conn 应该是 nullptr
    if (conn) {
        mysql_close(conn);
        conn = nullptr;
    }
}

bool SqlManager::Init(const string& host, const string& user, const string& password, const string& db, unsigned int port /*= 3306*/)
{
    // 新实现：不再创建单一连接，连接池在 Application 中统一初始化
    // 这个方法只是标记 SqlManager 已初始化（保持接口兼容性）
    // 参数不再使用，但保留以保持接口兼容
    (void)host;
    (void)user;
    (void)password;
    (void)db;
    (void)port;
    
    initialized_ = true;
    std::cout << "[SqlManager] 使用连接池模式（不创建单一连接）" << std::endl;
    return true;
}

bool SqlManager::InsertUser(const string &username, const string &password)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "InsertUser: Failed to get connection from pool\n");
        return false;
    }
    
    string sql = "INSERT INTO users (username, password) VALUES ('" + username + "', '" + password + "')";
    if(mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "InsertUser failed: %s\n", mysql_error(conn));
        return false;
    }
    return true;
    // ConnectionGuard 析构时自动归还连接到池
}

bool SqlManager::queryUser(const string &username, const string &password,int& userId)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "queryUser: Failed to get connection from pool\n");
        return false;
    }
    
    // 1. 只查询 id 列
    string sql = "SELECT id FROM users WHERE username='" + username + "' AND password='" + password + "'";
    printf("[SQL] 执行查询: %s\n", sql.c_str());
    
    if (mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "❌ [SQL ERROR] 查询执行失败: %s\n", mysql_error(conn));
        return false;
    }
    
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        // 对于SELECT查询，获取不到结果集就是个错误
        if(mysql_field_count(conn) > 0) {
            fprintf(stderr, "❌ [SQL ERROR] 无法获取结果集: %s\n", mysql_error(conn));
        } else {
            printf("[SQL] 查询执行成功，但没有返回结果集（不应该发生）\n");
        }
        return false;
    }
    
    int num_rows = mysql_num_rows(res);
    printf("[SQL] 查询返回 %d 行结果\n", num_rows);
    
    bool found = (num_rows > 0);
    if (found) {
        // 2. 如果找到了，就获取这一行数据
        MYSQL_ROW row = mysql_fetch_row(res);
        if (row && row[0]) {
            // 3. 将字符串类型的id转换为整数，并赋给userId
            userId = atoi(row[0]); 
            printf("[SQL] ✅ 找到匹配用户，userId = %d\n", userId);
        } else {
            // 如果获取行失败，也当作没找到
            printf("[SQL] ❌ 获取行数据失败\n");
            found = false; 
        }
    } else {
        printf("[SQL] ❌ 未找到匹配的用户（用户名或密码错误）\n");
        
        // 额外检查：看看该用户名是否存在
        string check_sql = "SELECT id, password FROM users WHERE username='" + username + "'";
        printf("[SQL] 检查用户是否存在: %s\n", check_sql.c_str());
        if (mysql_query(conn, check_sql.c_str()) == 0) {
            MYSQL_RES* check_res = mysql_store_result(conn);
            if (check_res) {
                int check_rows = mysql_num_rows(check_res);
                if (check_rows > 0) {
                    MYSQL_ROW check_row = mysql_fetch_row(check_res);
                    if (check_row) {
                        printf("[SQL] 💡 用户名存在！userId=%s, 数据库中的密码=%s\n", 
                               check_row[0] ? check_row[0] : "NULL", 
                               check_row[1] ? check_row[1] : "NULL");
                        printf("[SQL] 💡 你提供的密码=%s\n", password.c_str());
                        printf("[SQL] 💡 密码不匹配！\n");
                    }
                } else {
                    printf("[SQL] 💡 用户名 '%s' 不存在于数据库中\n", username.c_str());
                }
                mysql_free_result(check_res);
            }
        }
    }
    
    mysql_free_result(res);
    return found;
}

bool SqlManager::userExists(const string &username)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "userExists: Failed to get connection from pool\n");
        return false;
    }
    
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
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "UpdatePassword: Failed to get connection from pool\n");
        return false;
    }
    
    string sql = "UPDATE users SET password='" + newPassword + "' WHERE username='" + username + "'";
    if(mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "UpdatePassword failed: %s\n", mysql_error(conn));
        return false;
    }
    return true;
}

bool SqlManager::updateUserToken(const string& username, const string& token)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "updateUserToken: Failed to get connection from pool\n");
        return false;
    }
    
    string sql = "UPDATE users SET token='" + token + "' WHERE username='" + username + "'";
    if(mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "updateUserToken failed: %s\n", mysql_error(conn));
        return false;
    }
    return true;
}

bool SqlManager::clearToken(const std::string& token)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();

    if (!conn) {
        fprintf(stderr, "clearToken: Failed to get connection from pool\n");
        return false;
    }

    std::string sql = "UPDATE users SET token=NULL WHERE token='" + token + "'";
    if (mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "clearToken failed: %s\n", mysql_error(conn));
        return false;
    }

    if (mysql_affected_rows(conn) == 0) {
        fprintf(stderr, "clearToken: no rows updated (token may already be invalid)\n");
        return false;
    }

    return true;
}

bool SqlManager::DeleteData(const string &username)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "DeleteData: Failed to get connection from pool\n");
        return false;
    }
    
    string sql = "DELETE FROM users WHERE username='" + username + "'";
    if(mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "DeleteData failed: %s\n", mysql_error(conn));
        return false;
    }
    return true;
}

bool SqlManager::deleteUser(int userId)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "deleteUser: Failed to get connection from pool\n");
        return false;
    }
    
    char sql[512];
    // 删除用户相关的所有数据：房间、设备、人脸特征等
    // 注意：这里简化处理，实际应该使用事务确保数据一致性
    
    // 1. 删除用户的所有房间（通过外键级联会自动删除相关设备）
    snprintf(sql, sizeof(sql), "DELETE FROM rooms WHERE userid=%d", userId);
    if(mysql_query(conn, sql) != 0) {
        fprintf(stderr, "deleteUser (delete rooms) failed: %s\n", mysql_error(conn));
        // 继续尝试删除其他数据
    }
    
    // 2. 删除用户的人脸特征
    snprintf(sql, sizeof(sql), "DELETE FROM face_features WHERE user_id='%d'", userId);
    mysql_query(conn, sql); // 忽略错误，继续执行
    
    // 3. 删除用户记录
    snprintf(sql, sizeof(sql), "DELETE FROM users WHERE id=%d", userId);
    if(mysql_query(conn, sql) != 0) {
        fprintf(stderr, "deleteUser (delete user) failed: %s\n", mysql_error(conn));
        return false;
    }
    
    return true;
}

// --- Device Management ---

bool SqlManager::insertDevice(const std::string& deviceId, const std::string& deviceName, const std::string& type, int roomId)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "insertDevice: Failed to get connection from pool\n");
        return false;
    }
    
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
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "deviceExists: Failed to get connection from pool\n");
        return false;
    }
    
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

bool SqlManager::getDeviceInfo(const std::string& deviceId, DeviceInfo& outDevice)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "getDeviceInfo: Failed to get connection from pool\n");
        return false;
    }
    
    char sql[512];
    snprintf(sql, sizeof(sql), 
             "SELECT deviceid, devicename, type, status, online, value1, value2 FROM device WHERE deviceid='%s'",
             deviceId.c_str());

    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "getDeviceInfo (mysql_query) failed: %s\n", mysql_error(conn));
        return false;
    }
    
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        fprintf(stderr, "getDeviceInfo (mysql_store_result) failed: %s\n", mysql_error(conn));
        return false;
    }
    
    MYSQL_ROW row = mysql_fetch_row(res);
    if (!row) {
        mysql_free_result(res);
        return false; // 设备不存在
    }
    
    // 填充设备信息
    outDevice.deviceid = row[0] ? row[0] : "";
    outDevice.devicename = row[1] ? row[1] : "";
    outDevice.type = row[2] ? row[2] : "";
    outDevice.status = row[3] ? atoi(row[3]) : 0;
    outDevice.online = row[4] ? atoi(row[4]) : 0;
    outDevice.value1 = row[5] ? atof(row[5]) : 0.0;
    outDevice.value2 = row[6] ? atof(row[6]) : 0.0;
    
    mysql_free_result(res);
    return true;
}

bool SqlManager::updateDeviceStatus(const std::string& deviceId, int power, int online, double value1, double value2)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "updateDeviceStatus: Failed to get connection from pool\n");
        return false;
    }
    
    // 更新设备状态：status（power）、online、value1、value2
    char sql[512];
    snprintf(sql, sizeof(sql), 
             "UPDATE device SET status=%d, online=%d, value1=%f, value2=%f WHERE deviceid='%s'",
             power, online, value1, value2, deviceId.c_str());
    
    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "updateDeviceStatus failed: %s\n", mysql_error(conn));
        return false;
    }
    
    // 检查是否有行被更新
    my_ulonglong affected_rows = mysql_affected_rows(conn);
    if (affected_rows == 0) {
        // 注意：affected_rows=0 可能是因为设备不存在，也可能是因为值没有变化
        // 我们通过再次查询来确认设备是否存在
        char check_sql[256];
        snprintf(check_sql, sizeof(check_sql), "SELECT deviceid FROM device WHERE deviceid='%s'", deviceId.c_str());
        if (mysql_query(conn, check_sql) == 0) {
            MYSQL_RES* check_res = mysql_store_result(conn);
            if (check_res) {
                bool device_exists = (mysql_num_rows(check_res) > 0);
                mysql_free_result(check_res);
                
                if (device_exists) {
                    // 设备存在但值没变化，这不是错误
                    return true;
                } else {
                    // 设备不存在，这是真正的错误
                    fprintf(stderr, "updateDeviceStatus: Device '%s' not found\n", deviceId.c_str());
                    return false;
                }
            }
        }
        // 查询失败，保守返回false
        fprintf(stderr, "updateDeviceStatus: Device '%s' check failed\n", deviceId.c_str());
        return false;
    }
    
    return true;
}


// --- Face Feature Management ---

bool SqlManager::addFaceFeature(const string& user_id, const vector<float>& feature)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "addFaceFeature: Failed to get connection from pool\n");
        return false;
    }
    
    // 使用 "INSERT ... ON DUPLICATE KEY UPDATE ..." 可以在用户已存在时更新特征，不存在时插入新特征。
    // 这使得 add 和 update 可以用同一个函数实现。
    const char* sql = "INSERT INTO face_features (user_id, feature_data) VALUES (?, ?) ON DUPLICATE KEY UPDATE feature_data = VALUES(feature_data)";
    
    MYSQL_STMT* stmt = mysql_stmt_init(conn);
    if (!stmt) {
        fprintf(stderr, "mysql_stmt_init() failed\n");
        return false;
    }

    if (mysql_stmt_prepare(stmt, sql, strlen(sql)) != 0) {
        fprintf(stderr, "mysql_stmt_prepare() failed: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return false;
    }

    // 将 vector<float> 转换为二进制数据
    const char* feature_blob = reinterpret_cast<const char*>(feature.data());
    unsigned long feature_size = feature.size() * sizeof(float);

    MYSQL_BIND params[2];
    memset(params, 0, sizeof(params));

    // 绑定 user_id (字符串)
    params[0].buffer_type = MYSQL_TYPE_STRING;
    params[0].buffer = (char*)user_id.c_str();
    params[0].buffer_length = user_id.length();

    // 绑定 feature_data (二进制BLOB)
    params[1].buffer_type = MYSQL_TYPE_BLOB;
    params[1].buffer = (char*)feature_blob;
    params[1].length = &feature_size;

    if (mysql_stmt_bind_param(stmt, params) != 0) {
        fprintf(stderr, "mysql_stmt_bind_param() failed: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return false;
    }

    if (mysql_stmt_execute(stmt) != 0) {
        const char* error_msg = mysql_stmt_error(stmt);
        fprintf(stderr, "mysql_stmt_execute() failed: %s\n", error_msg);
        // 如果是外键约束错误，提供更友好的提示
        if (strstr(error_msg, "foreign key constraint") != nullptr) {
            fprintf(stderr, "❌ 外键约束失败: 用户 '%s' 不存在于 users 表中，请先注册该用户\n", user_id.c_str());
        }
        mysql_stmt_close(stmt);
        return false;
    }

    mysql_stmt_close(stmt);
    return true;
}

bool SqlManager::deleteFaceFeature(const string& user_id)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "deleteFaceFeature: Failed to get connection from pool\n");
        return false;
    }
    
    string sql = "DELETE FROM face_features WHERE user_id='" + user_id + "'";
    if(mysql_query(conn, sql.c_str()) != 0) {
        fprintf(stderr, "deleteFaceFeature failed: %s\n", mysql_error(conn));
        return false;
    }
    return true;
}

bool SqlManager::getAllFaceFeatures(map<string, vector<float>>& all_features)
{
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "getAllFaceFeatures: Failed to get connection from pool\n");
        return false;
    }
    
    all_features.clear();
    const char* sql = "SELECT user_id, feature_data FROM face_features";

    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "getAllFaceFeatures (mysql_query) failed: %s\n", mysql_error(conn));
        return false;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        fprintf(stderr, "getAllFaceFeatures (mysql_store_result) failed: %s\n", mysql_error(conn));
        return false;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        unsigned long* lengths = mysql_fetch_lengths(res);
        
        string user_id = row[0];
        const char* feature_blob = row[1];
        unsigned long feature_size = lengths[1];

        if (feature_size > 0 && (feature_size % sizeof(float) == 0)) {
            vector<float> feature(feature_size / sizeof(float));
            memcpy(feature.data(), feature_blob, feature_size);
            all_features[user_id] = feature;
        }
    }

    mysql_free_result(res);
    return true;
}

// 根据用户ID获取所有房间
bool SqlManager::getRoomsByUserId(int userId, std::vector<RoomInfo>& rooms) {
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "getRoomsByUserId: Failed to get connection from pool\n");
        return false;
    }
    
    char sql[256];
    snprintf(sql, sizeof(sql), "SELECT id, roomname FROM rooms WHERE userid = %d", userId);
    
    printf("[SQL] 查询用户房间: %s\n", sql);

    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "❌ [SQL ERROR] getRoomsByUserId failed: %s\n", mysql_error(conn));
        return false;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        fprintf(stderr, "❌ [SQL ERROR] 无法获取房间结果集\n");
        return false;
    }

    int num_rows = mysql_num_rows(res);
    printf("[SQL] 找到 %d 个房间\n", num_rows);

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        RoomInfo room;
        room.id = atoi(row[0]);
        room.roomname = row[1];
        rooms.push_back(room);
        printf("[SQL] 房间: id=%d, roomname=%s\n", room.id, room.roomname.c_str());
    }

    mysql_free_result(res);
    
    if (num_rows == 0) {
        printf("[SQL] 💡 用户 %d 还没有创建任何房间\n", userId);
    }
    
    return true;
}

// 根据房间ID获取所有设备
bool SqlManager::getDevicesByRoomId(int roomId, std::vector<DeviceInfo>& devices) {
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "getDevicesByRoomId: Failed to get connection from pool\n");
        return false;
    }
    
    char sql[512];
    snprintf(sql, sizeof(sql), "SELECT deviceid, devicename, type, status, online, value1, value2 FROM device WHERE roomid = %d", roomId);

    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "getDevicesByRoomId failed: %s\n", mysql_error(conn));
        return false;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return false;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        DeviceInfo device;
        device.deviceid = row[0];
        device.devicename = row[1];
        device.type = row[2];
        device.status = atoi(row[3]);
        device.online = atoi(row[4]);
        device.value1 = (row[5] != NULL) ? atof(row[5]) : 0.0;
        device.value2 = (row[6] != NULL) ? atof(row[6]) : 0.0;
        devices.push_back(device);
    }

    mysql_free_result(res);
    return true;
}

bool SqlManager::getUserIdByToken(const std::string& token, int& outUserId) {
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "getUserIdByToken: Failed to get connection from pool\n");
        return false;
    }

    // 1. 准备 SQL 查询语句
    std::string query = "SELECT id FROM users WHERE token = '" + token + "' LIMIT 1";

    // 2. 执行查询
    if (mysql_query(conn, query.c_str())) {
        // 查询失败，打印错误信息
        fprintf(stderr, "MySQL query error: %s\n", mysql_error(conn));
        return false;
    }

    // 3. 获取查询结果
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) {
        // 获取结果失败
        return false;
    }

    // 4. 处理结果
    bool found = false;
    MYSQL_ROW row = mysql_fetch_row(result);
    if (row) {
        // 找到了匹配的行，提取 userId
        outUserId = std::stoi(row[0]);
        found = true;
    }

    // 5. 释放结果集
    mysql_free_result(result);

    return found;
}

bool SqlManager::isDeviceOwnedByUser(int userId, const std::string& deviceId) {
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "isDeviceOwnedByUser: Failed to get connection from pool\n");
        return false;
    }

    // 1. 准备 SQL 查询语句 (已修正)
    std::string query = "SELECT COUNT(*) FROM device "
                        "JOIN rooms ON device.roomid = rooms.id "
                        "WHERE device.deviceid = '" + deviceId + "' " // <-- 使用 deviceid 字段
                        "AND rooms.userid = " + std::to_string(userId); // <-- 使用 userid 字段

    // 2. 执行查询
    if (mysql_query(conn, query.c_str())) {
        fprintf(stderr, "MySQL query error: %s\n", mysql_error(conn));
        return false;
    }

    // 3. 获取结果
    MYSQL_RES* result = mysql_store_result(conn);
    if (!result) {
        return false;
    }

    // 4. 处理结果
    bool owned = false;
    MYSQL_ROW row = mysql_fetch_row(result);
    if (row) {
        int count = std::stoi(row[0]);
        if (count > 0) {
            // 如果计数大于0，说明找到了匹配项，用户拥有该设备
            owned = true;
        }
    }

    // 5. 释放结果集
    mysql_free_result(result);

    return owned;
}

// --- Room Management Implementation ---

bool SqlManager::addRoom(int userId, const std::string& roomname, const std::string& type) {
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "addRoom: Failed to get connection from pool\n");
        return false;
    }
    
    char sql[512];
    snprintf(sql, sizeof(sql), 
             "INSERT INTO rooms (userid, roomname, type) VALUES (%d, '%s', '%s')",
             userId, roomname.c_str(), type.c_str());
    
    printf("[SQL] addRoom 执行SQL: %s\n", sql);
    
    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "❌ addRoom failed: %s\n", mysql_error(conn));
        return false;
    }
    
    printf("[SQL] ✅ addRoom 成功\n");
    return true;
}

bool SqlManager::deleteRoom(int userId, const std::string& roomname) {
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "deleteRoom: Failed to get connection from pool\n");
        return false;
    }
    
    // 注意：删除房间时，应该考虑该房间下的设备怎么处理
    // 这里简单地只删除房间，假设数据库有外键约束或应用层已处理设备
    char sql[512];
    snprintf(sql, sizeof(sql), 
             "DELETE FROM rooms WHERE userid = %d AND roomname = '%s'",
             userId, roomname.c_str());
    
    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "deleteRoom failed: %s\n", mysql_error(conn));
        return false;
    }
    
    // 检查是否真的删除了行
    return mysql_affected_rows(conn) > 0;
}

bool SqlManager::getRoomIdByName(int userId, const std::string& roomname, int& outRoomId) {
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "getRoomIdByName: Failed to get connection from pool\n");
        return false;
    }
    
    char sql[512];
    snprintf(sql, sizeof(sql), 
             "SELECT id FROM rooms WHERE userid = %d AND roomname = '%s' LIMIT 1",
             userId, roomname.c_str());
    
    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "getRoomIdByName (mysql_query) failed: %s\n", mysql_error(conn));
        return false;
    }
    
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        return false;
    }
    
    bool found = false;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (row) {
        outRoomId = atoi(row[0]);
        found = true;
    }
    
    mysql_free_result(res);
    return found;
}

// --- Device Delete Implementation ---

bool SqlManager::deleteDevice(const std::string& deviceId) {
    // 从连接池获取连接
    ConnectionGuard guard(ConnectionPool::getInstance());
    MYSQL* conn = guard.get();
    
    if (!conn) {
        fprintf(stderr, "deleteDevice: Failed to get connection from pool\n");
        return false;
    }
    
    char sql[256];
    snprintf(sql, sizeof(sql), "DELETE FROM device WHERE deviceid = '%s'", deviceId.c_str());
    
    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "deleteDevice failed: %s\n", mysql_error(conn));
        return false;
    }
    
    // 检查是否真的删除了行
    return mysql_affected_rows(conn) > 0;
}