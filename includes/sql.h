#ifndef SQL_H
#define SQL_H
#include <string>
#include <vector>
#include <map>
#include <mysql/mysql.h>
using namespace std;

// 前向声明或定义结构体（在类之前）
struct DeviceInfo {
    std::string deviceid;
    std::string devicename;
    std::string type;
    int status;
    int online;
    double value1;  // 设备参数1（温度/亮度/风速等）
    double value2;  // 设备参数2（湿度等）
};

struct RoomInfo {
    int id;
    std::string roomname;
    std::vector<DeviceInfo> devices; // 每个房间都包含一个设备列表
};

class SqlManager
{
public:
    SqlManager();
    ~SqlManager();
    bool Init(const string& host, const string& user, const string& password, const string& db, unsigned int port = 3306);
    bool InsertUser(const string &username,const string &password);
    bool queryUser(const string &username,const string &password,int& userId);
    bool userExists(const string &username);
    bool UpdatePassword(const string& username, const string& newPassword);
    bool updateUserToken(const string& username, const string& token);
    bool clearToken(const std::string& token);
    bool DeleteData(const string& username);
    bool deleteUser(int userId);  // 删除用户账号
    // --- Face Feature Management ---
    bool addFaceFeature(const string& user_id, const vector<float>& feature);
    bool deleteFaceFeature(const string& user_id);
    bool getAllFaceFeatures(map<string, vector<float>>& all_features);
    // --- Device Management ---
    bool insertDevice(const std::string& deviceId, const std::string& deviceName, const std::string& type, int roomId);
    bool deviceExists(const std::string& deviceId);
    bool getDeviceInfo(const std::string& deviceId, DeviceInfo& outDevice);
    bool getUserIdByToken(const std::string& token, int& outUserId);
    bool isDeviceOwnedByUser(int userId, const std::string& deviceId);
    bool updateDeviceStatus(const std::string& deviceId, int power, int online, double value1, double value2);
    // --- Room Management ---
    bool getRoomsByUserId(int userId, std::vector<RoomInfo>& rooms);
    bool getDevicesByRoomId(int roomId, std::vector<DeviceInfo>& devices);
    bool addRoom(int userId, const std::string& roomname, const std::string& type);
    bool deleteRoom(int userId, const std::string& roomname);
    bool getRoomIdByName(int userId, const std::string& roomname, int& outRoomId);
    // --- Device Delete ---
    bool deleteDevice(const std::string& deviceId);
private:

MYSQL *conn;  // 保留以防兼容性需要，但不再使用（使用连接池）
string PATH;
bool initialized_;  // 标记是否已初始化

};

#endif
