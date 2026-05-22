#pragma once
#include <QDialog>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QSerialPortInfo>
#include "FingerprintDevice.h"

class FingerprintDialog : public QDialog {
    Q_OBJECT

public:
    explicit FingerprintDialog(QWidget* parent = nullptr);
    ~FingerprintDialog();

private slots:
    // 串口操作
    void onConnectButtonClicked();
    void onDisconnectButtonClicked();
    void onRefreshPortsButtonClicked();

    // 指纹操作
    void onEnrollButtonClicked(); //录入指纹
    void onDeleteButtonClicked(); //删除指纹
    void onRefreshListButtonClicked(); //刷新指纹列表

    // 门锁控制
    void onUnlockButtonClicked(); //开门
    void onLockButtonClicked(); //关门

    // 设备信号处理
    void onDeviceConnected();  //处理设备连接信号
    void onDeviceDisconnected();  //处理设备断开信号
    void onDeviceError(const QString& error); //处理设备错误
    void onEnrollStarted(); //指纹录入开始
    void onEnrollFinished(int fingerprintId, bool success, const QString& message); //指纹录入完成
    void onDeleteFinished(int fingerprintId, bool success, const QString& userName); //指纹删除完成
    void onDoorUnlocked(bool success); //处理开门结果
    void onDoorLocked(bool success); //处理关门结果

private:
    void setupUI();           // 初始化界面
    void setupConnections();  // 连接信号槽
    void loadStyleSheet();    // 加载样式表
    void updateConnectionStatus(bool connected);
    void updateFingerprintTable(); //更新指纹列表显示
    void refreshSerialPorts();

    // UI组件
    QComboBox* m_portComboBox;      // 端口选择
    QPushButton* m_connectButton;   // 连接按钮
    QPushButton* m_disconnectButton;// 断开按钮
    QLabel* m_statusLabel;          // 状态显示

    QTableWidget* m_fingerprintTable;  // 指纹列表
    QPushButton* m_enrollButton;       // 录入按钮
    QPushButton* m_deleteButton;       // 删除按钮
    QPushButton* m_refreshListButton;  // 刷新列表按钮

    QPushButton* m_unlockButton;       // 开锁按钮
    QPushButton* m_lockButton;         // 锁门按钮
    QLabel* m_doorStatusLabel;         // 门锁状态

    // 设备对象
    FingerprintDevice* m_device;
};