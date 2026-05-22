#pragma once
#include <QDialog>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>

class DeviceScanDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DeviceScanDialog(const QJsonArray& devices, QWidget* parent = nullptr);
    ~DeviceScanDialog();

signals:
    // 用户选择绑定设备的信号 (设备ID, 设备名称, 设备类型)
    void deviceBindRequested(const QString& deviceId, const QString& deviceName, const QString& deviceType);

private slots:
    void onBindButtonClicked();
    void onCancelButtonClicked();
    void onTableSelectionChanged();

private:
    void setupUI();
    void loadDevices(const QJsonArray& devices);
    
    QTableWidget* m_tableWidget;
    QPushButton* m_bindButton;
    QPushButton* m_cancelButton;
    QLabel* m_titleLabel;
    QLabel* m_countLabel;
    
    QJsonArray m_devicesData;  // 保存设备数据
};

