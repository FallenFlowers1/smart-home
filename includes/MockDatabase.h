#ifndef MOCKDATABASE_H
#define MOCKDATABASE_H

#include "sql.h"  // 为了简化，我们先继承SqlManager而不是IDatabase
#include <map>
#include <vector>

// 用于测试的模拟数据库 - 不真正访问数据库，而是使用内存数据
class MockDatabase : public SqlManager {
public:
    MockDatabase();
    ~MockDatabase();
    
    // 重写关键方法用于测试
    bool queryUser(const std::string& username, const std::string& password, int& userId) override;
    bool updateUserToken(const std::string& username, const std::string& token) override;
    bool getRoomsByUserId(int userId, std::vector<RoomInfo>& rooms) override;
    bool getDevicesByRoomId(int roomId, std::vector<DeviceInfo>& devices) override;
    bool insertUser(const std::string& username, const std::string& password) override;

private:
    // 使用简单的 map 来存储测试数据（所有数据存在内存中）
    struct User {
        int id;
        std::string username;
        std::string password;
        std::string token;
    };
    
    struct Room {
        int id;
        int userid;
        std::string roomname;
    };
    
    struct Device {
        std::string deviceid;
        std::string devicename;
        std::string type;
        int roomid;
    };
    
    std::map<std::string, User> mock_users_;           // username -> User
    std::map<int, Room> mock_rooms_;                   // room id -> Room
    std::map<std::string, Device> mock_devices_;       // deviceid -> Device
    
    int next_user_id_;
    int next_room_id_;
};

#endif
