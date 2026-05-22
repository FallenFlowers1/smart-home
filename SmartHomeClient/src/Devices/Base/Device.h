#pragma once
#include <QString>
#include <QJsonObject>

// 设备类型枚举
enum  DeviceType {
    UNKNOWN = 0,
    LIGHT = 1,          // 灯
    FAN = 2,            // 风扇
    AIR_CONDITIONER = 3,// 空调
    CAMERA = 4,         // 摄像头
    TEMP_HUMIDITY = 5   // 温湿度传感器
};

// 设备状态
enum  DeviceStatus {
    OFFLINE = 0,  // 离线
    ONLINE = 1    // 在线
};

class Device {
public:
    Device();
    Device(const QJsonObject& json);

    // 获取函数
    QString getId() const { return m_id; }
    QString getName() const { return m_name; }
    DeviceType getType() const { return m_type; }
    QString getRoomId() const { return m_roomId; }
    DeviceStatus getStatus() const { return m_status; }
    bool isOn() const { return m_isOn; }
    bool isBound() const { return m_isBound; }

    // 温湿度传感器获取函数
    double getTemperature() const { return m_temperature; }
    double getHumidity() const { return m_humidity; }

    // 风扇专用
    int getFanSpeed() const { return m_fanSpeed; }


    // 设置函数
    void setId(const QString& id) { m_id = id; }
    void setName(const QString& name) { m_name = name; }
    void setType(DeviceType type) { m_type = type; }
    void setRoomId(const QString& roomId) { m_roomId = roomId; }
    void setStatus(DeviceStatus status) { m_status = status; }
    void setIsOn(bool isOn) { m_isOn = isOn; }
    void setIsBound(bool isBound) { m_isBound = isBound; }
    void setTemperature(double temp) { m_temperature = temp; }
    void setHumidity(double humidity) { m_humidity = humidity; }
    void setFanSpeed(int speed) { m_fanSpeed = speed; }
    
    // 从服务器数据更新设备状态（用于实时更新）
    bool updateFromServerData(const QJsonObject& data);

    // 辅助方法
    //QString getTypeString() const;
    QJsonObject toJson() const;

    // 控制方法
	// 切换设备状态
    void toggle();
    // 风扇速度控制
	bool increaseFanSpeed();
	bool decreaseFanSpeed();

    // 设备在线状态检查
    bool isOnline() const;
	// 设置设备在线状态
	void setOnlineStatus(bool online);

	// 获取状态文本
    QString getStatusString() const;
	// 获取特定设备信息
    QString getSpecificInfo() const;
    // 动态图标路径
    QString getIconPath() const;

    // 设备是否有效
    //bool isValid() const;
private:
    QString m_id;
    QString m_name;
    DeviceType m_type;
    QString m_roomId;
    DeviceStatus m_status;
    bool m_isOn;           // 开关状态
    bool m_isBound;        // 绑定状态

    // 设备特定数据
    double m_temperature;  // 温度
    double m_humidity;     // 湿度
    int m_fanSpeed;        // 风扇速度 (0-3)

};