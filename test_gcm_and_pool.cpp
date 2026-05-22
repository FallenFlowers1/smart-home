/**
 * 测试程序：验证AES-GCM加密和数据库连接池
 * 
 * 编译命令：
 * g++ -std=c++11 -o test_gcm_pool test_gcm_and_pool.cpp \
 *     src/AESCrypto.cpp src/ConnectionPool.cpp \
 *     -I./includes -lssl -lcrypto -lmysqlclient -lpthread
 * 
 * 运行：
 * ./test_gcm_pool
 */

#include <iostream>
#include <string>
#include <cassert>
#include "AESCrypto.h"
#include "ConnectionPool.h"

using namespace std;

// ==================== 测试AES-GCM ====================

void test_aes_gcm_basic() {
    cout << "\n========== 测试1: AES-GCM 基本加密解密 ==========" << endl;
    
    string key = "MySecretKey123456789012345678901"; // 32字节密钥
    AESCrypto crypto(key);
    
    string plaintext = "Hello, AES-GCM!";
    cout << "原始明文: " << plaintext << endl;
    
    // 加密
    auto ciphertext = crypto.encrypt(plaintext);
    cout << "密文长度: " << ciphertext.size() << " 字节" << endl;
    cout << "密文格式: IV(12) + Tag(16) + 数据(" << (ciphertext.size() - 28) << ")" << endl;
    
    // 解密
    string decrypted = crypto.decrypt(ciphertext);
    cout << "解密明文: " << decrypted << endl;
    
    assert(plaintext == decrypted);
    cout << "✅ 测试通过：加密解密成功！" << endl;
}

void test_aes_gcm_tampering() {
    cout << "\n========== 测试2: AES-GCM 防篡改验证 ==========" << endl;
    
    string key = "MySecretKey123456789012345678901";
    AESCrypto crypto(key);
    
    string plaintext = "Secret Message";
    auto ciphertext = crypto.encrypt(plaintext);
    
    // 篡改密文
    cout << "篡改密文中的一个字节..." << endl;
    if (ciphertext.size() > 30) {
        ciphertext[30] ^= 0xFF;  // 翻转一个字节
    }
    
    // 尝试解密被篡改的数据
    string decrypted = crypto.decrypt(ciphertext);
    
    if (decrypted.empty()) {
        cout << "✅ 测试通过：成功检测到数据被篡改！" << endl;
    } else {
        cout << "❌ 测试失败：未能检测到数据篡改！" << endl;
    }
}

void test_aes_gcm_large_data() {
    cout << "\n========== 测试3: AES-GCM 大数据加密 ==========" << endl;
    
    string key = "MySecretKey123456789012345678901";
    AESCrypto crypto(key);
    
    // 生成10KB数据
    string plaintext(10240, 'A');
    cout << "明文大小: " << plaintext.size() << " 字节" << endl;
    
    auto ciphertext = crypto.encrypt(plaintext);
    cout << "密文大小: " << ciphertext.size() << " 字节" << endl;
    
    string decrypted = crypto.decrypt(ciphertext);
    
    assert(plaintext == decrypted);
    cout << "✅ 测试通过：大数据加密解密成功！" << endl;
}

void test_aes_cbc_compatibility() {
    cout << "\n========== 测试4: AES-CBC 兼容性测试 ==========" << endl;
    
    string key = "MySecretKey123456789012345678901";
    AESCrypto crypto(key);
    
    string plaintext = "Testing CBC mode";
    
    // 使用CBC模式加密
    auto ciphertext = crypto.encryptCBC(plaintext);
    cout << "CBC密文长度: " << ciphertext.size() << " 字节" << endl;
    
    // 使用CBC模式解密
    string decrypted = crypto.decryptCBC(ciphertext);
    cout << "解密结果: " << decrypted << endl;
    
    assert(plaintext == decrypted);
    cout << "✅ 测试通过：CBC模式仍然可用！" << endl;
}

// ==================== 测试数据库连接池 ====================

void test_connection_pool_init() {
    cout << "\n========== 测试5: 数据库连接池初始化 ==========" << endl;
    
    auto& pool = ConnectionPool::getInstance();
    
    // 初始化连接池（请根据你的数据库配置修改）
    bool success = pool.init(
        "127.0.0.1",    // host
        "root",         // user  
        "123456",       // password
        "smart_home",   // database
        3306,           // port
        5               // pool_size
    );
    
    if (success) {
        cout << "✅ 连接池初始化成功！" << endl;
        cout << "可用连接数: " << pool.getAvailableConnectionCount() << endl;
    } else {
        cout << "❌ 连接池初始化失败（可能是数据库配置问题）" << endl;
    }
}

void test_connection_pool_get_release() {
    cout << "\n========== 测试6: 连接池获取和释放 ==========" << endl;
    
    auto& pool = ConnectionPool::getInstance();
    
    int initial_count = pool.getAvailableConnectionCount();
    cout << "初始可用连接数: " << initial_count << endl;
    
    // 获取连接
    MYSQL* conn = pool.getConnection();
    if (conn) {
        cout << "成功获取连接" << endl;
        cout << "获取后可用连接数: " << pool.getAvailableConnectionCount() << endl;
        
        // 释放连接
        pool.releaseConnection(conn);
        cout << "释放后可用连接数: " << pool.getAvailableConnectionCount() << endl;
        
        if (pool.getAvailableConnectionCount() == initial_count) {
            cout << "✅ 测试通过：连接成功归还！" << endl;
        } else {
            cout << "❌ 测试失败：连接未正确归还！" << endl;
        }
    } else {
        cout << "❌ 获取连接失败" << endl;
    }
}

void test_connection_guard() {
    cout << "\n========== 测试7: ConnectionGuard RAII测试 ==========" << endl;
    
    auto& pool = ConnectionPool::getInstance();
    int initial_count = pool.getAvailableConnectionCount();
    
    {
        cout << "进入作用域，创建ConnectionGuard..." << endl;
        ConnectionGuard guard(pool);
        MYSQL* conn = guard.get();
        
        if (conn) {
            cout << "通过ConnectionGuard获取到连接" << endl;
            cout << "当前可用连接数: " << pool.getAvailableConnectionCount() << endl;
        }
        
        cout << "即将离开作用域..." << endl;
    }
    
    cout << "已离开作用域" << endl;
    cout << "当前可用连接数: " << pool.getAvailableConnectionCount() << endl;
    
    if (pool.getAvailableConnectionCount() == initial_count) {
        cout << "✅ 测试通过：ConnectionGuard自动释放连接！" << endl;
    } else {
        cout << "❌ 测试失败：连接未自动释放！" << endl;
    }
}

void test_connection_pool_query() {
    cout << "\n========== 测试8: 使用连接池执行查询 ==========" << endl;
    
    auto& pool = ConnectionPool::getInstance();
    ConnectionGuard guard(pool);
    MYSQL* conn = guard.get();
    
    if (!conn) {
        cout << "❌ 获取连接失败" << endl;
        return;
    }
    
    // 执行一个简单的查询
    const char* query = "SELECT COUNT(*) FROM users";
    if (mysql_query(conn, query) == 0) {
        MYSQL_RES* result = mysql_store_result(conn);
        if (result) {
            MYSQL_ROW row = mysql_fetch_row(result);
            if (row) {
                cout << "用户表记录数: " << row[0] << endl;
                cout << "✅ 测试通过：成功执行查询！" << endl;
            }
            mysql_free_result(result);
        }
    } else {
        cout << "⚠️  查询失败: " << mysql_error(conn) << endl;
        cout << "（可能是表不存在，这不影响连接池功能）" << endl;
    }
}

// ==================== 主函数 ====================

int main() {
    cout << "===========================================" << endl;
    cout << "  AES-GCM 和数据库连接池测试程序" << endl;
    cout << "===========================================" << endl;
    
    // AES-GCM测试
    try {
        test_aes_gcm_basic();
        test_aes_gcm_tampering();
        test_aes_gcm_large_data();
        test_aes_cbc_compatibility();
    } catch (const exception& e) {
        cerr << "AES测试异常: " << e.what() << endl;
    }
    
    // 数据库连接池测试
    cout << "\n========================================" << endl;
    cout << "  开始测试数据库连接池..." << endl;
    cout << "========================================" << endl;
    
    try {
        test_connection_pool_init();
        
        // 只有在初始化成功后才继续测试
        auto& pool = ConnectionPool::getInstance();
        if (pool.getAvailableConnectionCount() > 0) {
            test_connection_pool_get_release();
            test_connection_guard();
            test_connection_pool_query();
        } else {
            cout << "\n⚠️  跳过其他连接池测试（初始化失败）" << endl;
        }
    } catch (const exception& e) {
        cerr << "连接池测试异常: " << e.what() << endl;
    }
    
    cout << "\n===========================================" << endl;
    cout << "  所有测试完成！" << endl;
    cout << "===========================================" << endl;
    
    return 0;
}

