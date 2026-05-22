#ifndef CONNECTIONPOOL_H
#define CONNECTIONPOOL_H

#include <mysql/mysql.h>
#include <string>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <memory>

/**
 * MySQL数据库连接池
 * 
 * 特点：
 * - 线程安全：使用互斥锁保护连接队列
 * - 自动管理：连接自动创建和释放
 * - 阻塞获取：无可用连接时等待
 * - 单例模式：全局唯一实例
 * 
 * 使用示例：
 *   auto& pool = ConnectionPool::getInstance();
 *   pool.init("localhost", "user", "pass", "db", 10);
 *   
 *   MYSQL* conn = pool.getConnection();
 *   // 使用连接...
 *   pool.releaseConnection(conn);
 */
class ConnectionPool {
public:
    /**
     * 获取连接池单例
     */
    static ConnectionPool& getInstance();
    
    /**
     * 初始化连接池
     * @param host 数据库主机地址
     * @param user 数据库用户名
     * @param password 数据库密码
     * @param database 数据库名
     * @param port 数据库端口
     * @param poolSize 连接池大小
     * @return 初始化成功返回true
     */
    bool init(const std::string& host, 
              const std::string& user,
              const std::string& password, 
              const std::string& database,
              unsigned int port = 3306,
              int poolSize = 10);
    
    /**
     * 从连接池获取一个连接
     * @return MySQL连接指针，若失败返回nullptr
     * @note 如果池中没有可用连接，会阻塞等待
     */
    MYSQL* getConnection();
    
    /**
     * 将连接归还到连接池
     * @param conn 要归还的连接
     */
    void releaseConnection(MYSQL* conn);
    
    /**
     * 获取当前可用连接数
     */
    int getAvailableConnectionCount();
    
    /**
     * 销毁连接池，关闭所有连接
     */
    void destroy();
    
    // 禁止拷贝和赋值
    ConnectionPool(const ConnectionPool&) = delete;
    ConnectionPool& operator=(const ConnectionPool&) = delete;

private:
    ConnectionPool();
    ~ConnectionPool();
    
    /**
     * 创建一个新的MySQL连接
     */
    MYSQL* createConnection();

private:
    std::string host_;
    std::string user_;
    std::string password_;
    std::string database_;
    unsigned int port_;
    int poolSize_;
    
    std::queue<MYSQL*> connectionQueue_;  // 可用连接队列
    std::mutex mutex_;                     // 保护连接队列的互斥锁
    std::condition_variable condition_;    // 条件变量，用于等待可用连接
    bool initialized_;                     // 是否已初始化
};

/**
 * RAII风格的连接管理类
 * 自动获取和释放连接
 * 
 * 使用示例：
 *   {
 *       ConnectionGuard guard(ConnectionPool::getInstance());
 *       MYSQL* conn = guard.get();
 *       // 使用连接...
 *   }  // 离开作用域自动释放连接
 */
class ConnectionGuard {
public:
    explicit ConnectionGuard(ConnectionPool& pool) 
        : pool_(pool), conn_(pool.getConnection()) {}
    
    ~ConnectionGuard() {
        if (conn_) {
            pool_.releaseConnection(conn_);
        }
    }
    
    MYSQL* get() const { return conn_; }
    
    // 禁止拷贝
    ConnectionGuard(const ConnectionGuard&) = delete;
    ConnectionGuard& operator=(const ConnectionGuard&) = delete;

private:
    ConnectionPool& pool_;
    MYSQL* conn_;
};

#endif // CONNECTIONPOOL_H

