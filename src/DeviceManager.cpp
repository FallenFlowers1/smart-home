#include "DeviceManager.h"
#include "MqttClient.h" // 包含完整的 MqttClient 定义
#include <iostream>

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
        DeviceInfo new_device;
        new_device.deviceId = deviceId;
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

std::string DeviceManager::getUnboundDevicesAsJson() {
    json device_list = json::array();
    for (const auto& pair : unbound_devices_) {
        json device_obj;
        device_obj["deviceid"] = pair.second.deviceId;
        device_obj["device_type"] = pair.second.deviceType;
        device_list.push_back(device_obj);
    }
    return device_list.dump();
}

bool DeviceManager::bindDevice(const std::string& deviceId, const std::string& deviceName, const std::string& deviceType, int roomId) {
    // 1. 检查设备是否在未绑定缓存中
    if (unbound_devices_.find(deviceId) == unbound_devices_.end()) {
        std::cerr << "[DeviceManager] Bind failed: Device " << deviceId << " not found in unbound cache." << std::endl;
        return false;
    }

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
