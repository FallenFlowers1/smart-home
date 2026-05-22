#include "MockDatabase.h"
#include <iostream>
#include <cstring>

MockDatabase::MockDatabase() 
    : next_user_id_(1), next_room_id_(1)
{
    std::cout << "[MockDatabase] Initialized with in-memory test data" << std::endl;
    
    // 预加载测试数据
    // 创建一个测试用户
    User test_user;
    test_user.id = next_user_id_++;
    test_user.username = "test@example.com";
    test_user.password = "test123";
    test_user.token = "test_token_12345";
    mock_users_["test@example.com"] = test_user;
    
    // 创建测试房间
    Room test_room;
    test_room.id = next_room_id_++;
    test_room.userid = test_user.id;
    test_room.roomname = "客厅";
    mock_rooms_[test_room.id] = test_room;
    
    // 创建测试设备
    Device test_device;
    test_device.deviceid = "device_001";
    test_device.devicename = "智能灯泡";
    test_device.type = "light";
    test_device.roomid = test_room.id;
    mock_devices_["device_001"] = test_device;
    
    std::cout << "[MockDatabase] 预加载测试数据完成" << std::endl;
}

MockDatabase::~MockDatabase()
{
    std::cout << "[MockDatabase] Destroyed" << std::endl;
}

// 模拟查询用户
bool MockDatabase::queryUser(const std::string& username, const std::string& password, int& userId)
{
    std::cout << "[MockDatabase] 模拟查询用户: " << username << std::endl;
    
    auto it = mock_users_.find(username);
    if (it != mock_users_.end()) {
        const User& user = it->second;
        if (user.password == password) {
            userId = user.id;
            std::cout << "[MockDatabase] 用户查询成功，userId = " << userId << std::endl;
            return true;
        }
    }
    
    std::cout << "[MockDatabase] 用户查询失败" << std::endl;
    return false;
}

// 模拟保存Token
bool MockDatabase::updateUserToken(const std::string& username, const std::string& token)
{
    std::cout << "[MockDatabase] 模拟保存Token: " << username << " -> " << token << std::endl;
    
    auto it = mock_users_.find(username);
    if (it != mock_users_.end()) {
        it->second.token = token;
        std::cout << "[MockDatabase] Token保存成功" << std::endl;
        return true;
    }
    
    return false;
}

// 模拟获取房间
bool MockDatabase::getRoomsByUserId(int userId, std::vector<RoomInfo>& rooms)
{
    std::cout << "[MockDatabase] 模拟获取房间，userId = " << userId << std::endl;
    
    rooms.clear();
    for (const auto& pair : mock_rooms_) {
        const Room& room = pair.second;
        if (room.userid == userId) {
            RoomInfo room_info;
            room_info.id = room.id;
            room_info.roomname = room.roomname;
            rooms.push_back(room_info);
            std::cout << "[MockDatabase] 找到房间: " << room.roomname << std::endl;
        }
    }
    
    return true;
}

// 模拟获取设备
bool MockDatabase::getDevicesByRoomId(int roomId, std::vector<DeviceInfo>& devices)
{
    std::cout << "[MockDatabase] 模拟获取设备，roomId = " << roomId << std::endl;
    
    devices.clear();
    for (const auto& pair : mock_devices_) {
        const Device& device = pair.second;
        if (device.roomid == roomId) {
            DeviceInfo device_info;
            device_info.deviceid = device.deviceid;
            device_info.devicename = device.devicename;
            device_info.type = device.type;
            device_info.status = 1;
            device_info.online = 1;
            devices.push_back(device_info);
            std::cout << "[MockDatabase] 找到设备: " << device.devicename << std::endl;
        }
    }
    
    return true;
}

// 模拟插入用户
bool MockDatabase::insertUser(const std::string& username, const std::string& password)
{
    std::cout << "[MockDatabase] 模拟插入用户: " << username << std::endl;
    
    if (mock_users_.find(username) != mock_users_.end()) {
        std::cout << "[MockDatabase] 用户已存在" << std::endl;
        return false;
    }
    
    User new_user;
    new_user.id = next_user_id_++;
    new_user.username = username;
    new_user.password = password;
    mock_users_[username] = new_user;
    
    std::cout << "[MockDatabase] 用户插入成功" << std::endl;
    return true;
}
