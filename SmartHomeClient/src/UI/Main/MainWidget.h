#pragma once
#include <QMap>
#include <QList>
#include <QGridLayout>
#include "Devices/Base/Device.h"
#include "Devices/Base/DevieceCard.h"
#include <QtWidgets/QWidget>
#include "Core/Network/NetworkManager.h"
#include <QMessageBox>
#include <QTimer>  // 用于模拟温湿度数据更新
#include <QVector>  // 用于存储历史数据
#include <QDateTime>  // 用于时间戳
#include <QStorageInfo>  // 用于检测存储设备信息
#include <QCheckBox>  // 用于"不再提示"选项
#include "UI/Dialogs/CameraDialog.h"  // 摄像头对话框
#include <QThread>
// 温湿度历史数据点结构
struct TempHumidityDataPoint
{
    QDateTime timestamp;  // 时间戳
    double temperature;   // 温度
    double humidity;      // 湿度
    
    // 默认构造函数
    TempHumidityDataPoint() 
        : timestamp(QDateTime::currentDateTime())
        , temperature(0.0)
        , humidity(0.0) 
    {}
    
    // 带参数的构造函数
    TempHumidityDataPoint(double temp, double humi) 
        : timestamp(QDateTime::currentDateTime())
        , temperature(temp)
        , humidity(humi) 
    {}
};

namespace Ui {
    class MainWidgetClass;
}

class MainWidget : public QWidget 
{
    Q_OBJECT
    
public:
    MainWidget(const QString& username, const QString& userKey, const QString& password, const QJsonArray& roomsData, NetworkManager* networkManager, QThread* networkThread, QWidget* parent = nullptr);
    ~MainWidget();

protected:
    // 重写此函数以监听Windows底层消息（u盘插入）
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;

signals:
    void logoutRequested();  // 退出登录信号  
private slots:
    // 房间切换槽函数
    void onRoomButtonClicked();  
    
    // 底部按钮点击
    void onHomeButtonClicked(); 
    void onProfileButtonClicked();
    
    // 添加设备按钮点击
    void onAddDeviceButtonClicked();
    
     /*设备控制槽函数*/
	// 设备开关切换
    void onDeviceToggled(const QString& deviceId, bool isOn);
	
    // 风扇速度改变
    void onFanSpeedChanged(const QString& deviceId, int speed);

	// 设备移除
    void onDeviceRemoved(const QString& deviceId);
    
    // 设备绑定
    void onDeviceBindRequested(const QString& deviceId);
    
    // 添加房间按钮点击
	void onAddRoomButtonClicked();
	
	// 扫描设备按钮点击
	void onScanDeviceButtonClicked();

    //我的页面功能
    void onUserLogoutClicked();
    void onDeleteAccountClicked();
    void onUserManagementClicked();
    void onChangePasswordClicked();  // 修改密码
    void onFingerprintManagementClicked();  // 指纹管理
    void onFaceRecognitionManagementClicked();  // 人脸识别管理

    //网络响应处理槽函数
    void onNetworkConnected();
    void onNetworkDisconnected();
    void onNetworkDataReceived(const QJsonObject& data);
    void onNetworkError(const QString& error);
    
    //温湿度模拟数据更新（测试用）
    void updateMockTemperatureHumidity();
    
    //设备双击事件处理（打开温湿度图表）
    void onDeviceDoubleClicked(const QString& deviceId);
   
   
    //处理退出登录
    void onLogoutResponse(bool success, const QString& message);
    void onCancelAccountResponse(bool success, const QString& message);
    
    //房间管理响应处理
    void onAddRoomResponse(bool success, const QString& message);
    void onDeleteRoomResponse(bool success, const QString& message);
    
    //设备管理响应处理
    void onAddDeviceResponse(bool success, const QString& message);
    void onDeleteDeviceResponse(bool success, const QString& message);
    void onDeviceScanResponse(bool success, const QString& message, const QJsonArray& devices);
    void onBindDeviceResponse(bool success, const QString& message);
    
    // 设备状态实时更新处理（服务器推送）
    void onDeviceStatusUpdate(const QJsonObject& statusData);
    
    // 从扫描对话框绑定设备
    void onBindDeviceFromDialog(const QString& deviceId, const QString& deviceName, const QString& deviceType);
    
    // 设备控制响应槽函数
    void onDeviceControlResponse(bool success, const QString& deviceid, const QString& message);
    void onFanSpeedControlResponse(bool success, const QString& deviceid, int speed, const QString& message);
    
    //  U盘检测和数据导出相关槽函数
    void onUsbDeviceInserted(const QString& drivePath);  // U盘插入时触发
    void onExportDataToUsb();  // 导出数据到U盘

private:
	void setupConnections();  // 设置信号槽连接
	void loadStyleSheet(); // 加载样式表
	void setupProfileButtonShadows(); // 为"我的"页面按钮添加样式

    void initializeDevices();  // 初始化模拟设备数据
    void loadRoomDevices(const QString& roomName);  // 加载指定房间的设备
    void clearDeviceCards();  // 清空当前显示的设备卡片
    void addDevice(const QString& roomName, const QString& deviceName, DeviceType deviceType);  // 添加新设备
    QPushButton* createAddDeviceButton();  // 创建添加设备按钮
    QPushButton* createScanDeviceButton();  // 创建扫描设备按钮
    
    // 从服务器数据加载房间和设备
    void loadRoomsFromServer(const QJsonArray& roomsData);  // 从服务器数据创建房间和设备
    
    // 设备绑定状态持久化
    void saveDeviceBindStatus(const QString& deviceId, bool isBound);  // 保存设备绑定状态
    bool loadDeviceBindStatus(const QString& deviceId);  // 加载设备绑定状态
    void clearAllBindStatus();  // 清除所有绑定状态（用于退出登录）
    
    // 设备查找辅助方法
    Device* findDeviceById(const QString& deviceId);  // 根据设备ID查找设备对象
    DeviceCard* findDeviceCardById(const QString& deviceId);  // 根据设备ID查找设备卡片
    
    //  U盘检测和数据导出辅助函数
    QStringList getRemovableDrives();  // 获取所有可移动磁盘（U盘）列表
    bool exportTempHumidityDataToCSV(const QString& filePath);  // 导出温湿度数据为CSV文件
    int getTotalDataPointsCount() const;  // 获取所有温湿度数据点的总数量
  
    
    Ui::MainWidgetClass* ui;
    int m_currentPage;
    // 设备管理
    QMap<QString, QList<Device*>> m_roomDevices;  // 房间 -> 设备列表

    QString m_currentRoom;  // 当前选中的房间

    QList<DeviceCard*> m_deviceCards;  // 当前显示的设备卡片

    QList<QPushButton*> m_roomButtons;  // 房间按钮列表

    //网络管理器和用户信息
    NetworkManager* m_networkManager;
    QString m_currentUsername;   // 当前登录用户名
    QString m_currentUserKey;    // 当前用户密钥
    QString m_currentPassword;   // 当前用户密码（用于注销验证）

    //网络线程成员
    QThread* m_networkThread;

    //临时存储变量（用于网络请求）
    QString m_tempInputPassword;  // 临时存储用户输入的密码（注销验证用）

    // ========== 温湿度数据模式配置 ==========

    QTimer* m_tempHumidityTimer;  // 定时器：模拟温湿度数据更新
    bool m_useMockData;           // 数据模式标志位（true=模拟数据，false=服务器数据）
    
    //温湿度历史数据存储
    QMap<QString, QVector<TempHumidityDataPoint>> m_tempHumidityHistory;  // 设备ID -> 历史数据
    int m_maxHistoryPoints;  // 最大保存数据点数量
    
    //  U盘检测相关成员变量
    QStringList m_previousDrives;  // 上一次检测到的磁盘列表，用于对比检测新插入的U盘
    bool m_autoExportEnabled;      // 是否启用自动导出功能

    // 设备控制待处理操作（用于失败时恢复状态）
    struct PendingDeviceOperation 
    {
        QString deviceId;
        bool oldState;      // 旧的开关状态
        int oldSpeed;       // 旧的风扇速度
    };
    QMap<QString, PendingDeviceOperation> m_pendingOperations;  // 设备ID -> 待处理操作

    //新增：请求类型枚举
    enum RequestType {
        REQUEST_NONE,
        REQUEST_LOGOUT,
        REQUEST_CANCEL_ACCOUNT,
        REQUEST_ADD_ROOM,
        REQUEST_DELETE_ROOM,
        REQUEST_ADD_DEVICE,
        REQUEST_DELETE_DEVICE,
        REQUEST_DEVICE_SCAN,
        REQUEST_BIND_DEVICE
    };
    RequestType m_currentRequest;
    
    //临时存储待添加/删除的房间信息
    QString m_tempRoomName;
    QString m_tempRoomType;
    
    //临时存储待添加/删除/绑定的设备信息
    QString m_tempDeviceId;
    QString m_tempDeviceName;
    QString m_tempDeviceType;
    QString m_tempDeviceRoom;
    QString m_tempBindDeviceId;  // 临时存储待绑定的设备ID

};
