/**
 * 测试程序：演示如何使用MockDatabase进行测试
 * 
 * 这个程序展示了依赖注入和策略模式的强大之处：
 * - 同样的 Application 代码
 * - 只需要切换一个数据库实现
 * - 就能在生产环境和测试环境之间切换
 */

#include <iostream>
#include "includes/MockDatabase.h"
#include "includes/UserManager.h"
#include "includes/DeviceManager.h"
#include "includes/protocol.h"

using namespace std;

int main() {
    cout << "========================================" << endl;
    cout << "      测试程序：MockDatabase演示        " << endl;
    cout << "========================================" << endl << endl;

    // ============ 场景1：使用Mock数据库进行测试 ============
    cout << "【场景1】使用Mock数据库测试登录流程" << endl;
    cout << "----------------------------------------" << endl;
    
    // 创建Mock数据库（所有数据在内存中，不访问真实数据库）
    MockDatabase mock_db;
    
    // 创建UserManager，注入Mock数据库
    UserManager user_manager(&mock_db);
    
    // 测试登录请求
    LoginRequest login_info;
    login_info.user = "logging";
    login_info.username = "test@example.com";
    login_info.password = "test123";
    
    cout << "\n→ 发起登录请求：" << endl;
    cout << "  用户名: " << login_info.username << endl;
    cout << "  密码: " << login_info.password << endl;
    
    ServiceResult login_result = user_manager.loginUser(login_info);
    
    cout << "\n← 登录结果：" << endl;
    if (login_result.code == ServiceCode::Success) {
        cout << "  ✅ 登录成功！" << endl;
        cout << "  消息: " << login_result.message << endl;
        cout << "  Token: " << login_result.data.dump() << endl;
    } else {
        cout << "  ❌ 登录失败！" << endl;
        cout << "  消息: " << login_result.message << endl;
    }
    
    // ============ 场景2：测试获取房间和设备 ============
    cout << "\n\n【场景2】获取用户的房间和设备列表" << endl;
    cout << "----------------------------------------" << endl;
    
    // 创建DeviceManager，也注入Mock数据库
    DeviceManager device_manager(&mock_db, nullptr);  // nullptr是MQTT，测试中不用
    
    cout << "\n→ 获取用户1的房间和设备..." << endl;
    auto rooms_json = device_manager.getRoomsAndDevicesAsJson(1);  // userId = 1
    
    cout << "\n← 返回的数据：" << endl;
    cout << rooms_json.dump(2) << endl;  // 格式化输出JSON
    
    // ============ 场景3：对比：生产环境使用真实数据库 ============
    cout << "\n\n【场景3】与生产环境对比" << endl;
    cout << "----------------------------------------" << endl;
    cout << "生产环境代码示例：\n" << endl;
    cout << "```cpp" << endl;
    cout << "// 生产环境\n" << endl;
    cout << "SqlManager real_db;  // 真实MySQL数据库\n" << endl;
    cout << "real_db.Init(\"192.168.5.40\", \"root\", \"password\", \"smart_home\");\n" << endl;
    cout << "UserManager user_manager(&real_db);  // 注入真实数据库\n" << endl;
    cout << "ServiceResult result = user_manager.loginUser(login_info);\n" << endl;
    cout << "```\n" << endl;
    
    cout << "测试环境代码示例（你现在看到的）：\n" << endl;
    cout << "```cpp" << endl;
    cout << "// 测试环境\n" << endl;
    cout << "MockDatabase mock_db;  // 内存模拟数据库\n" << endl;
    cout << "UserManager user_manager(&mock_db);  // 注入测试数据库\n" << endl;
    cout << "ServiceResult result = user_manager.loginUser(login_info);\n" << endl;
    cout << "```\n" << endl;
    
    cout << "\n✨ 注意：UserManager的代码完全相同！只需要切换一行（数据库实现）！\n" << endl;
    
    // ============ 场景4：测试错误情况 ============
    cout << "\n【场景4】测试登录失败的情况" << endl;
    cout << "----------------------------------------" << endl;
    
    LoginRequest wrong_login;
    wrong_login.user = "logging";
    wrong_login.username = "test@example.com";
    wrong_login.password = "wrong_password";
    
    cout << "\n→ 发起错误的登录请求（密码错误）：" << endl;
    cout << "  用户名: " << wrong_login.username << endl;
    cout << "  密码: " << wrong_login.password << endl;
    
    ServiceResult wrong_result = user_manager.loginUser(wrong_login);
    
    cout << "\n← 登录结果：" << endl;
    if (wrong_result.code == ServiceCode::Success) {
        cout << "  登录成功" << endl;
    } else {
        cout << "  ✅ 登录失败（符合预期）" << endl;
        cout << "  错误码: " << static_cast<int>(wrong_result.code) << endl;
        cout << "  消息: " << wrong_result.message << endl;
    }
    
    // ============ 总结 ============
    cout << "\n\n========================================" << endl;
    cout << "              总结                      " << endl;
    cout << "========================================" << endl;
    cout << "\n这个测试演示了几个关键概念：\n" << endl;
    cout << "1️⃣  【依赖注入】UserManager 不直接创建数据库\n" << endl;
    cout << "   而是在构造函数中接收数据库指针\n" << endl;
    cout << "2️⃣  【多态】MockDatabase 和 SqlManager 有相同的接口\n" << endl;
    cout << "   UserManager 不需要知道实际用的是哪个实现\n" << endl;
    cout << "3️⃣  【灵活性】生产和测试代码几乎完全相同\n" << endl;
    cout << "   只需要改一行就能切换环境\n" << endl;
    cout << "4️⃣  【可维护性】修改 UserManager 时\n" << endl;
    cout << "   不用担心会影响数据库实现\n" << endl;
    cout << "5️⃣  【可测试性】测试时使用内存数据库\n" << endl;
    cout << "   速度快，不依赖真实数据库服务\n" << endl;
    
    cout << "\n========================================" << endl;
    
    return 0;
}
