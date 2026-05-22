#include "ConnectionPool.h"
#include <iostream>
#include <cstdio>

ConnectionPool::ConnectionPool() 
    : port_(3306), poolSize_(10), initialized_(false) {
}

ConnectionPool::~ConnectionPool() {
    destroy();
}

ConnectionPool& ConnectionPool::getInstance() {
    static ConnectionPool instance;
    return instance;
}

bool ConnectionPool::init(const std::string& host, 
                         const std::string& user,
                         const std::string& password, 
                         const std::string& database,
                         unsigned int port,
                         int poolSize) {
    if (initialized_) {
        std::cerr << "ConnectionPool already initialized!" << std::endl;
        return false;
    }
    
    host_ = host;
    user_ = user;
    password_ = password;
    database_ = database;
    port_ = port;
    poolSize_ = poolSize;
    
    // 创建初始连接
    for (int i = 0; i < poolSize_; ++i) {
        MYSQL* conn = createConnection();
        if (conn) {
            connectionQueue_.push(conn);
        } else {
            std::cerr << "Failed to create initial connection " << i << std::endl;
            // 清理已创建的连接
            destroy();
            return false;
        }
    }
    
    initialized_ = true;
    std::cout << "ConnectionPool initialized with " << poolSize_ << " connections" << std::endl;
    return true;
}

MYSQL* ConnectionPool::createConnection() {
    MYSQL* conn = mysql_init(nullptr);
    if (!conn) {
        std::cerr << "mysql_init() failed" << std::endl;
        return nullptr;
    }
    
    // 设置连接超时
    unsigned int timeout = 5;
    mysql_options(conn, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);
    
    // 注意：MYSQL_OPT_RECONNECT 在 MySQL 8.0+ 已废弃
    // 我们在 getConnection() 中使用 mysql_ping() 手动处理重连
    
    // 连接数据库
    if (!mysql_real_connect(conn, host_.c_str(), user_.c_str(), 
                           password_.c_str(), database_.c_str(), 
                           port_, nullptr, 0)) {
        std::cerr << "mysql_real_connect() failed: " << mysql_error(conn) << std::endl;
        mysql_close(conn);
        return nullptr;
    }
    
    // 设置字符集为UTF-8
    if (mysql_set_character_set(conn, "utf8mb4") != 0) {
        std::cerr << "Failed to set charset to utf8mb4: " << mysql_error(conn) << std::endl;
    }
    
    return conn;
}

MYSQL* ConnectionPool::getConnection() {
    std::unique_lock<std::mutex> lock(mutex_);
    
    // 等待直到有可用连接
    while (connectionQueue_.empty()) {
        std::cout << "No available connections, waiting..." << std::endl;
        condition_.wait(lock);
    }
    
    // 从队列中取出一个连接
    MYSQL* conn = connectionQueue_.front();
    connectionQueue_.pop();
    
    // 检查连接是否有效
    if (mysql_ping(conn) != 0) {
        std::cerr << "Connection lost, reconnecting..." << std::endl;
        mysql_close(conn);
        conn = createConnection();
        if (!conn) {
            std::cerr << "Failed to recreate connection!" << std::endl;
            // 创建失败，返回nullptr
            return nullptr;
        }
    }
    
    return conn;
}

void ConnectionPool::releaseConnection(MYSQL* conn) {
    if (!conn) {
        return;
    }
    
    std::unique_lock<std::mutex> lock(mutex_);
    connectionQueue_.push(conn);
    
    // 通知等待线程有可用连接了
    condition_.notify_one();
}

int ConnectionPool::getAvailableConnectionCount() {
    std::unique_lock<std::mutex> lock(mutex_);
    return connectionQueue_.size();
}

void ConnectionPool::destroy() {
    std::unique_lock<std::mutex> lock(mutex_);
    
    // 关闭所有连接
    while (!connectionQueue_.empty()) {
        MYSQL* conn = connectionQueue_.front();
        connectionQueue_.pop();
        if (conn) {
            mysql_close(conn);
        }
    }
    
    initialized_ = false;
    std::cout << "ConnectionPool destroyed" << std::endl;
}

