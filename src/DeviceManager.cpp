#include "DeviceManager.h"
#include "MqttClient.h" // 包含完整的 MqttClient 定义
#include "sql.h" // 确保包含了sql头文件
#include <iostream>
#include "UserManager.h" // 可能需要它来验证token

using json = nlohmann::json;

DeviceManager::DeviceManager(SqlManager* sql, MqttClient* mqtt)
    : sql_manager_(sql), mqtt_client_(mqtt) {
    std::cout << "DeviceManager created." << std::endl;
}

DeviceManager::~DeviceManager() {
    std::cout << "DeviceManager destroyed." << std::endl;
}

void DeviceManager::handleDeviceAnnouncement(const std::string& payload) {
    try {
        auto j = json::parse(payload);

        // 从JSON中提取信息
        std::string deviceId = j.at("deviceid").get<std::string>();
        std::string deviceName = j.at("devicename").get<std::string>();
        std::string deviceType = j.at("device_type").get<std::string>();
        std::string mac = j.at("mac").get<std::string>();
        std::string status = j.at("status").get<std::string>();

        // 检查设备状态是否为 "unbound"
        if (status != "unbound") {
            std::cout << "[DeviceManager] Ignoring device " << deviceId << " with status: " << status << std::endl;
            return;
        }

        // 检查设备是否已存在于数据库中
        if (sql_manager_->deviceExists(deviceId)) {
            std::cout << "[DeviceManager] Device " << deviceId << " already exists in database. Ignoring announcement." << std::endl;
            return;
        }

        // 检查设备是否已在缓存中
        if (unbound_devices_.count(deviceId)) {
            std::cout << "[DeviceManager] Device " << deviceId << " is already in unbound cache. Ignoring announcement." << std::endl;
            return;
        }

        // 将新设备添加到未绑定设备缓存中
        UnboundDeviceInfo new_device;
        new_device.deviceId = deviceId;
        new_device.deviceName = deviceName;
        new_device.deviceType = deviceType;
        new_device.mac = mac;
        unbound_devices_[deviceId] = new_device;

        std::cout << "[DeviceManager] New unbound device discovered: " << deviceId << " (" << deviceType << ")" << std::endl;

    } catch (json::parse_error& e) {
        std::cerr << "[DeviceManager] Failed to parse device announcement JSON: " << e.what() << std::endl;
    } catch (json::type_error& e) {
        std::cerr << "[DeviceManager] JSON type error in device announcement: " << e.what() << std::endl;
    }
}

void DeviceManager::handleDeviceStatus(const std::string& topic, const std::string& payload) {
    try {
        // 从topic中提取deviceId: "device/{deviceid}/status"
        size_t start = topic.find("device/") + 7; // "device/"的长度是7
        size_t end = topic.find("/status");
        if (start == std::string::npos || end == std::string::npos) {
            std::cerr << "[DeviceManager] Invalid status topic format: " << topic << std::endl;
            return;
        }
        std::string deviceId = topic.substr(start, end - start);
        
        // 解析状态数据
        auto j = json::parse(payload);
        
        // 提取状态信息
        int power = j.value("power", 0);
        int online = j.value("online", 1);
        double value1 = 0.0;
        double value2 = 0.0;
        
        // value1 和 value2 可能是整数或浮点数
        if (j.contains("value1")) {
            if (j["value1"].is_number_integer()) {
                value1 = static_cast<double>(j["value1"].get<int>());
            } else {
                value1 = j["value1"].get<double>();
            }
        }
        
        if (j.contains("value2")) {
            if (j["value2"].is_number_integer()) {
                value2 = static_cast<double>(j["value2"].get<int>());
            } else {
                value2 = j["value2"].get<double>();
            }
        }
        
        std::cout << "[DeviceManager] 收到设备状态: " << deviceId 
                  << " power=" << power 
                  << " online=" << online
                  << " value1=" << value1
                  << " value2=" << value2 << std::endl;
        
        // 检查设备是否存在于数据库中
        if (!sql_manager_->deviceExists(deviceId)) {
            std::cout << "[DeviceManager] ⚠️ Device " << deviceId << " not in database, skipping database update." << std::endl;
            // 注意：虽然不在数据库中，但仍然会触发推送（Application层会检查）
            return;
        }
        
        // 更新数据库中的设备状态
        bool update_success = sql_manager_->updateDeviceStatus(deviceId, power, online, value1, value2);
        if (update_success) {
            std::cout << "[DeviceManager] ✅ Device " << deviceId << " status updated successfully." << std::endl;
        } else {
            std::cerr << "[DeviceManager] ❌ Failed to update device " << deviceId << " status in database." << std::endl;
        }
        
        // 注意：即使数据库更新失败，推送功能仍会在 Application 层执行
        
    } catch (json::parse_error& e) {
        std::cerr << "[DeviceManager] Failed to parse device status JSON: " << e.what() << std::endl;
    } catch (json::type_error& e) {
        std::cerr << "[DeviceManager] JSON type error in device status: " << e.what() << std::endl;
    } catch (std::exception& e) {
        std::cerr << "[DeviceManager] Error handling device status: " << e.what() << std::endl;
    }
}

// 将字符串设备类型转换为整数枚举值（客户端期望的格式）
int DeviceManager::deviceTypeToInt(const std::string& typeStr) {
    if (typeStr == "LIGHT") return 1;
    if (typeStr == "FAN") return 2;
    if (typeStr == "AIR_CONDITIONER") return 3;
    if (typeStr == "CAMERA") return 4;
    if (typeStr == "TEMP_HUMIDITY") return 5;
    return 0; // UNKNOWN
}

std::string DeviceManager::getUnboundDevicesAsJson() {
    json device_list = json::array();
    for (const auto& pair : unbound_devices_) {
        json device_obj;
        // 同时提供多种字段名格式以兼容客户端不同部分
        device_obj["id"] = pair.second.deviceId;           // Device类使用
        device_obj["deviceid"] = pair.second.deviceId;     // DeviceScanDialog使用
        
        device_obj["name"] = pair.second.deviceName;       // Device类使用
        device_obj["devicename"] = pair.second.deviceName; // DeviceScanDialog使用
        
        device_obj["type"] = pair.second.deviceType;       // DeviceScanDialog使用（字符串）
        device_obj["roomId"] = "";                         // 未绑定设备没有房间ID
        device_obj["online"] = 1;                          // 在线
        device_obj["status"] = 1;                          // 状态正常
        device_obj["isOn"] = false;                        // 默认关闭
        device_obj["isBound"] = false;                     // 未绑定
        
        // 添加温湿度传感器的默认值
        if (pair.second.deviceType == "TEMP_HUMIDITY") {
            device_obj["temperature"] = 0.0;
            device_obj["humidity"] = 0.0;
        }
        // 添加风扇的默认值
        if (pair.second.deviceType == "FAN") {
            device_obj["fanSpeed"] = 0;
        }
        
        device_list.push_back(device_obj);
    }
    
    std::cout << "[DeviceManager] 返回 " << device_list.size() << " 个未绑定设备" << std::endl;
    std::string result = device_list.dump();
    std::cout << "[DeviceManager] 返回的JSON: " << result << std::endl;
    return result;
}

bool DeviceManager::bindDevice(const std::string& deviceId, const std::string& deviceName, const std::string& deviceType, int roomId) {
    std::cout << "[DeviceManager] 开始绑定设备..." << std::endl;
    std::cout << "[DeviceManager] 设备ID: " << deviceId << std::endl;
    std::cout << "[DeviceManager] 设备名称: " << deviceName << std::endl;
    std::cout << "[DeviceManager] 设备类型: " << deviceType << std::endl;
    std::cout << "[DeviceManager] 房间ID: " << roomId << std::endl;
    std::cout << "[DeviceManager] 当前未绑定设备缓存大小: " << unbound_devices_.size() << std::endl;
    
    // 打印所有未绑定设备的ID
    std::cout << "[DeviceManager] 未绑定设备列表:" << std::endl;
    for (const auto& pair : unbound_devices_) {
        std::cout << "  - " << pair.first << " (" << pair.second.deviceType << ")" << std::endl;
    }
    
    // 1. 检查设备是否在未绑定缓存中
    if (unbound_devices_.find(deviceId) == unbound_devices_.end()) {
        std::cerr << "[DeviceManager] ❌ Bind failed: Device " << deviceId << " not found in unbound cache." << std::endl;
        std::cerr << "[DeviceManager] 提示：请确保设备已通过MQTT广播，并且客户端已扫描到该设备" << std::endl;
        return false;
    }
    
    std::cout << "[DeviceManager] ✅ 设备在缓存中找到" << std::endl;

    // 2. 将设备信息插入数据库
    if (!sql_manager_->insertDevice(deviceId, deviceName, deviceType, roomId)) {
        std::cerr << "[DeviceManager] Bind failed: Could not insert device " << deviceId << " into database." << std::endl;
        return false;
    }

    // 3. 从缓存中移除
    unbound_devices_.erase(deviceId);

    // 4. 通过MQTT通知设备绑定成功
    std::string topic = "smarthome/bind/" + deviceId;
    json response_payload;
    response_payload["action"] = "bind_success";
    std::string message = response_payload.dump();

    if (mqtt_client_->publish(topic.c_str(), message)) {
        std::cout << "[DeviceManager] Successfully bound device " << deviceId << " and published success message." << std::endl;
    } else {
        std::cerr << "[DeviceManager] Warning: Device " << deviceId << " bound to DB, but failed to publish success message." << std::endl;
        // 注意：这里可能需要一个补偿机制，比如稍后重试发布
    }

    return true;
}

void DeviceManager::addToUnboundCache(const std::string& deviceId, const std::string& deviceName, const std::string& deviceType, const std::string& mac) {
    UnboundDeviceInfo info;
    info.deviceId = deviceId;
    info.deviceName = deviceName;
    info.deviceType = deviceType;
    info.mac = mac.empty() ? "00:00:00:00:00:00" : mac;
    unbound_devices_[deviceId] = info;
    std::cout << "[DeviceManager] 设备 " << deviceId << " 已重新加入未绑定缓存，可用于扫描" << std::endl;
}

nlohmann::json DeviceManager::getRoomsAndDevicesAsJson(int userId) {
    // 1. 获取该用户的所有房间
    std::vector<RoomInfo> rooms;
    if (!sql_manager_->getRoomsByUserId(userId, rooms)) {
        // 如果查询失败，返回一个空的json对象
        return nlohmann::json(); 
    }

    // 2. 遍历每个房间，为它们填充设备列表
    for (auto& room : rooms) {
        sql_manager_->getDevicesByRoomId(room.id, room.devices);
    }

    // 3. 将C++的vector结构转换为最终的JSON格式
    nlohmann::json roomsJson = nlohmann::json::array(); // 创建一个JSON数组
    for (const auto& room : rooms) {
        nlohmann::json roomJson;
        roomJson["id"] = room.id;
        roomJson["roomname"] = room.roomname;
        
        nlohmann::json devicesJson = nlohmann::json::array();
        for (const auto& device : room.devices) {
            nlohmann::json deviceJson;
            deviceJson["deviceid"] = device.deviceid;
            deviceJson["devicename"] = device.devicename;
            deviceJson["type"] = device.type;
            deviceJson["status"] = device.status;
            deviceJson["online"] = device.online;
            deviceJson["value1"] = device.value1;  // 添加value1（温度/亮度等）
            deviceJson["value2"] = device.value2;  // 添加value2（湿度等）
            devicesJson.push_back(deviceJson);
        }
        roomJson["devices"] = devicesJson;
        roomsJson.push_back(roomJson);
    }

    return roomsJson;
}

ServiceResult DeviceManager::controlDevice(const DeviceControlRequest& info) {
    // 1. 权限验证：通过 token 获取 userId
    int userId = -1;
    if (!sql_manager_->getUserIdByToken(info.token, userId)) {
        // token 无效或在数据库中找不到
        return ServiceResult::Error(ServiceCode::InvalidCredentials, "Invalid or expired token.");
    }

    // 2. 权限验证：验证用户是否拥有该设备
    if (!sql_manager_->isDeviceOwnedByUser(userId, info.deviceid)) {
        // 用户不拥有该设备，或设备不存在
        return ServiceResult::Error(ServiceCode::PermissionDenied, "Permission denied or device not found.");
    }

    // --- 权限验证通过 ---

    // 3. 构建 MQTT 主题 (Topic)
    std::string topic = "device/" + info.deviceid + "/set";

    // 4. 构建 MQTT 消息 (Payload)
    nlohmann::json payload_json;
    payload_json["command"] = info.command;
    if (!info.value1.empty()) {
        payload_json["value1"] = info.value1;
    }
    if (!info.value2.empty()) {
        payload_json["value2"] = info.value2;
    }
    std::string payload = payload_json.dump();

    // 5. 发布 MQTT 消息
    if (mqtt_client_->publish(topic.c_str(), payload)) {
        // 6. 返回成功结果
        return ServiceResult::OK("Command sent successfully.");
    } else {
        // 如果发布失败，返回内部错误
        return ServiceResult::Error(ServiceCode::InternalError, "Failed to publish MQTT message.");
    }
}
