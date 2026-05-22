#include "Device.h"
#include <QtMath>  // for qAbs

Device::Device()
    : m_type(DeviceType::UNKNOWN)
    , m_status(DeviceStatus::OFFLINE)
    , m_isOn(false)
    , m_isBound(false)
    , m_temperature(0.0)
    , m_humidity(0.0)
    , m_fanSpeed(0)
{
}

Device::Device(const QJsonObject& json) {
    m_id = json["id"].toString();
    m_name = json["name"].toString();
    m_roomId = json["roomId"].toString();

    int typeInt = json["type"].toInt();
    m_type = static_cast<DeviceType>(typeInt);

    int statusInt = json["status"].toInt();
    m_status = static_cast<DeviceStatus>(statusInt);

    m_isOn = json["isOn"].toBool();
    m_isBound = json["isBound"].toBool(false);  // 默认未绑定
    m_temperature = json["temperature"].toDouble();
    m_humidity = json["humidity"].toDouble();
    m_fanSpeed = json["fanSpeed"].toInt();

    // 根据设备类型设置默认值
    switch (m_type)
    {
    case DeviceType::FAN:
        if (json["fanSpeed"].isUndefined()) {
            m_fanSpeed = 0;
        }
        break;
    case DeviceType::TEMP_HUMIDITY:
        // 如果温湿度值未设置，默认为0
        if (json["temperature"].isUndefined()) {
            m_temperature = 0.0;
        }
        if (json["humidity"].isUndefined()) {
            m_humidity = 0.0;
        }
        break;
    default:
        break;
    }
}

//// 在界面上显示设备信息  QString type = light.getTypeString();  // "灯"
//QString Device::getTypeString() const {
//    switch (m_type) {
//    case DeviceType::LIGHT:
//        return "灯";
//    case DeviceType::FAN:
//        return "风扇";
//    case DeviceType::AIR_CONDITIONER:
//        return "空调";
//    case DeviceType::CAMERA:
//        return "摄像头";
//    case DeviceType::TEMP_HUMIDITY:
//        return "温湿度";
//    default:
//        return "未知设备";
//    }
//}

//  把修改后的设备信息发送回服务器
QJsonObject Device::toJson() const {
    QJsonObject json;
    json["id"] = m_id;
    json["name"] = m_name;
    json["type"] = static_cast<int>(m_type);
    json["roomId"] = m_roomId;
    json["status"] = static_cast<int>(m_status);
    json["isOn"] = m_isOn;
    json["temperature"] = m_temperature;
    json["humidity"] = m_humidity;
    json["fanSpeed"] = m_fanSpeed;
    return json;
}

//控制方

//控制设备开关
void Device::toggle()
{
    m_isOn = !m_isOn;
}

//风扇速度控制
bool Device::increaseFanSpeed()
{
    if (m_type != DeviceType::FAN || m_fanSpeed >= 3)
    {
        return false;
    }

	m_fanSpeed++;
    return true;
}

bool Device::decreaseFanSpeed()
{
    if (m_type != DeviceType::FAN || m_fanSpeed <= 0)
    {
        return false;
    }
    m_fanSpeed--;
    return true;
}

//设备在线状态检查
bool Device::isOnline() const
{
    if (m_status == DeviceStatus::ONLINE)
    {
        return true;
    }

	return false;
}

//设置设备在线状态
void Device::setOnlineStatus(bool online)
{
	m_status = online ? DeviceStatus::ONLINE : DeviceStatus::OFFLINE;
}

//获取设备状态字符串
QString Device::getStatusString() const
{
    if (m_status == DeviceStatus::ONLINE)
    {
		return m_isOn ? "开启" : "关闭";
    }
    return "离线";
}

QString Device::getSpecificInfo() const
{
    switch (m_type)
    {
    case DeviceType::FAN:
        return QString("风速：%1").arg(m_fanSpeed);
    case DeviceType::TEMP_HUMIDITY:
        // 固定显示一位小数，保持字符串长度一致，避免自动换行
        return QString("温度：%1C, 湿度：%2%")
            .arg(m_temperature, 0, 'f', 1)  // 始终显示1位小数
            .arg(m_humidity, 0, 'f', 1);    // 始终显示1位小数
    default:
        return "";
    }     
}

QString Device::getIconPath() const
{ 
    // 根据设备类型和开关状态返回对应图标
    switch (m_type)
    {
    case DeviceType::LIGHT:
        return m_isOn ? ":/images/Images/light_icon_on.png" : ":/images/Images/light_icon_off.png";
    case DeviceType::FAN:
        return m_isOn ? ":/images/Images/fan_icon_on.png" : ":/images/Images/fan_icon_off.png";
    case DeviceType::AIR_CONDITIONER:
        return m_isOn ? ":/images/Images/ac_icon_on.png" : ":/images/Images/ac_icon_off.png";
    case DeviceType::CAMERA:
        return m_isOn ? ":/images/Images/camera_icon_on.png" : ":/images/Images/camera_icon_off.png";
    case DeviceType::TEMP_HUMIDITY:
        return ":/images/Images/temp_hum_icon.png";
    default:
        return ":/images/Images/unknown_icon.png";
    }
}

// 从服务器数据更新设备状态
bool Device::updateFromServerData(const QJsonObject& data)
{
    bool updated = false;
    
    // 更新在线状态
    if (data.contains("online")) {
        int online = data["online"].toInt();
        DeviceStatus newStatus = (online == 1) ? DeviceStatus::ONLINE : DeviceStatus::OFFLINE;
        if (m_status != newStatus) {
            m_status = newStatus;
            updated = true;
        }
    }
    
    // 更新设备开关状态
    if (data.contains("power")) {
        bool power = (data["power"].toInt() == 1);
        if (m_isOn != power) {
            m_isOn = power;
            updated = true;
        }
    }
    
    // 更新温湿度数据（针对温湿度传感器）
    if (m_type == DeviceType::TEMP_HUMIDITY) {
        if (data.contains("value1")) {
            double newTemp = data["value1"].toDouble();
            if (qAbs(m_temperature - newTemp) > 0.01) {  // 温度变化超过0.01度才更新
                m_temperature = newTemp;
                updated = true;
            }
        }
        
        if (data.contains("value2")) {
            double newHumidity = data["value2"].toDouble();
            if (qAbs(m_humidity - newHumidity) > 0.01) {  // 湿度变化超过0.01%才更新
                m_humidity = newHumidity;
                updated = true;
            }
        }
    }
    
    return updated;  // 返回是否有数据更新
}

