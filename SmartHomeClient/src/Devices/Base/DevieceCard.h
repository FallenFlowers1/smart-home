#pragma once

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "Device.h"
#include "Widgets/TempHumidityGauge.h"  // 温湿度仪表盘控件

class DeviceCard : public QWidget
{
    Q_OBJECT

public:
 
    explicit DeviceCard(Device* device, QWidget* parent = nullptr);
    ~DeviceCard();
    Device* getDevice() const { return m_device; }

    /*
     更新UI显示（根据设备数据刷新界面）
     */
    void updateUI();

    /*
     安全断开与设备的连接（在删除设备前调用）
     */
    void disconnectDevice();
    
    /*
     设置绑定功能可见性（用于测试模式）
     true=显示绑定按钮，false=隐藏绑定按钮并自动设置为已绑定状态
     */
    void setBindFunctionVisible(bool visible);

protected:

    // 重写paintEvent以支持样式表
    void paintEvent(QPaintEvent* event) override;
    
    // 重写鼠标双击事件（用于打开图表）
    void mouseDoubleClickEvent(QMouseEvent* event) override;

signals:
    /**
     * 设备开关切换信号
     * deviceId 设备ID
     * isOn 是否开启
     */
    void deviceToggled(const QString& deviceId, bool isOn);

    /**
      风扇速度改变信号
      deviceId 设备ID
      speed 当前速度（0-3）
     */
    void fanSpeedChanged(const QString& deviceId, int speed);

    /*
       设备移除信号
       deviceId 设备ID
     */
    void deviceRemoved(const QString& deviceId);
    
    /*
       设备卡片双击信号（用于打开图表等）
       deviceId 设备ID
     */
    void deviceDoubleClicked(const QString& deviceId);
    
    /*
       摄像头打开请求信号（点击摄像头开关时触发）
       deviceId 设备ID
     */
    void cameraOpenRequested(const QString& deviceId);
    
    /*
       设备绑定请求信号（点击绑定按钮时触发）
       deviceId 设备ID
     */
    void deviceBindRequested(const QString& deviceId);

private slots:
    /*
      开关按钮点击槽函数
     */
    void onToggleButtonClicked();

    /**
    风扇增速按钮点击槽函数
     */
    void onFanIncreaseClicked();

    /**
   风扇减速按钮点击槽函数
     */
    void onFanDecreaseClicked();

    /**
 移除设备按钮点击槽函数
     */
    void onRemoveButtonClicked();
    
    /**
 绑定按钮点击槽函数
     */
    void onBindButtonClicked();
    
    /**
 查看仪表盘按钮点击槽函数（温湿度传感器专用）
     */
    void onViewGaugeClicked();

private:
    // ==================== UI初始化方法 ====================
    
    /**
 初始化UI（总控方法）
     */
    void setupUI();

    /**
 创建所有设备共用的控件
     */
    void createCommonWidgets();

    /**
f 创建设备特定的控件（根据设备类型）
     */
    void createDeviceSpecificWidgets();

    /**
 组装布局（根据设备类型排列控件）
     */
    void assembleLayout();

    /**
 连接信号槽
     */
    void connectSignals();

    // ==================== UI更新方法 ====================
    
    /**
 更新开关按钮状态和样式
     */
    void updateToggleButton();

    /**
更新设备特定的UI元素
     */
    void updateDeviceSpecificUI();

private:
    // ==================== 数据成员 ====================
    
    /**
   设备数据对象
     */
    Device* m_device;

    // ==================== UI控件成员 ====================
    
    // 公共控件
    QLabel* m_iconLabel;        // 设备图标
    QLabel* m_nameLabel;        // 设备名称
    QLabel* m_statusLabel;      // 设备状态（在线/离线）
    QLabel* m_infoLabel;        // 设备信息（温度、风速等）
    QPushButton* m_toggleBtn;   // 开关按钮
    QPushButton* m_bindBtn;     // 绑定按钮
    QPushButton* m_removeBtn;   // 移除按钮
    
    // 风扇专属控件
    QPushButton* m_fanIncBtn;   // 风扇增速按钮
    QPushButton* m_fanDecBtn;   // 风扇减速按钮
    
    // 温湿度传感器专属控件
    TempHumidityGauge* m_tempHumidityGauge;  // 温湿度仪表盘（暂不使用，留作备用）
    QPushButton* m_viewGaugeBtn;             // 查看仪表盘按钮

    // 布局
    QVBoxLayout* m_mainLayout;  // 主布局
};

