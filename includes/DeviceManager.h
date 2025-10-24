#ifndef DEVICEMANAGER_H
#define DEVICEMANAGER_H

#include "sql.h"
#include "json.hpp" // 使用 nlohmann/json 库
#include <string>
#include <vector>
#include <map>
#include <iostream>

// 前向声明以解决 MqttClient 和 DeviceManager 之间可能存在的循环依赖
class MqttClient;

// 用于存储设备信息的结构体
struct DeviceInfo {
    std::string deviceId;
    std::string deviceType;
    std::string mac;
};

class DeviceManager {
public:
    // 构造函数，需要传入数据库和MQTT的指针，以便协作
    DeviceManager(SqlManager* sql, MqttClient* mqtt);
    ~DeviceManager();

    // --- 由MQTT回调调用 ---
    // 处理新设备的上线广播
    void handleDeviceAnnouncement(const std::string& payload);

    // --- 由Application层调用，处理客户端请求 ---
    // 获取未绑定设备列表，返回JSON字符串
    std::string getUnboundDevicesAsJson();

    // 绑定设备
    bool bindDevice(const std::string& deviceId, const std::string& deviceName, const std::string& deviceType, int roomId);

private:
    SqlManager* sql_manager_;
    MqttClient* mqtt_client_;

    // 缓存未绑定的设备，key为deviceId
    std::map<std::string, DeviceInfo> unbound_devices_;
};

#endif // DEVICEMANAGER_H
