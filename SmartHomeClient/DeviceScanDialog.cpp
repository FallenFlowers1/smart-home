#pragma execution_character_set("utf-8")
#include "DeviceScanDialog.h"
#include <QHeaderView>
#include <QMessageBox>
#include <QDebug>

DeviceScanDialog::DeviceScanDialog(const QJsonArray& devices, QWidget* parent)
    : QDialog(parent)
    , m_tableWidget(nullptr)
    , m_bindButton(nullptr)
    , m_cancelButton(nullptr)
    , m_titleLabel(nullptr)
    , m_countLabel(nullptr)
    , m_devicesData(devices)
{
    setupUI();
    loadDevices(devices);
}

DeviceScanDialog::~DeviceScanDialog()
{
    qDebug() << "DeviceScanDialog 销毁";
}

void DeviceScanDialog::setupUI()
{
    setWindowTitle("扫描到的设备");
    setMinimumSize(600, 400);
    
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    
    // 标题
    m_titleLabel = new QLabel("扫描到以下未绑定的设备：", this);
    m_titleLabel->setStyleSheet("font-size: 14px; font-weight: bold; color: #2c3e50;");
    mainLayout->addWidget(m_titleLabel);
    
    // 设备数量标签
    m_countLabel = new QLabel("设备数量: 0", this);
    m_countLabel->setStyleSheet("font-size: 12px; color: #7f8c8d;");
    mainLayout->addWidget(m_countLabel);
    
    // 设备列表表格
    m_tableWidget = new QTableWidget(this);
    m_tableWidget->setColumnCount(5);
    m_tableWidget->setHorizontalHeaderLabels({"设备名称", "设备ID", "设备类型", "在线状态", "设备状态"});
    
    // 设置表格样式
    m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tableWidget->horizontalHeader()->setStretchLastSection(true);
    m_tableWidget->setAlternatingRowColors(true);
    
    // 设置列宽
    m_tableWidget->setColumnWidth(0, 150);  // 设备名称
    m_tableWidget->setColumnWidth(1, 180);  // 设备ID
    m_tableWidget->setColumnWidth(2, 100);  // 设备类型
    m_tableWidget->setColumnWidth(3, 80);   // 在线状态
    m_tableWidget->setColumnWidth(4, 80);   // 设备状态
    
    mainLayout->addWidget(m_tableWidget);
    
    // 按钮布局
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    m_bindButton = new QPushButton("绑定选中设备", this);
    m_bindButton->setEnabled(false);  // 默认禁用
    m_bindButton->setStyleSheet(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #4CAF50, stop:1 #45a049);"
        "    color: white;"
        "    border: none;"
        "    padding: 8px 20px;"
        "    border-radius: 4px;"
        "    font-size: 13px;"
        "    font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #45a049, stop:1 #3d8b40);"
        "}"
        "QPushButton:disabled {"
        "    background: #cccccc;"
        "    color: #666666;"
        "}"
    );
    
    m_cancelButton = new QPushButton("关闭", this);
    m_cancelButton->setStyleSheet(
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #95a5a6, stop:1 #7f8c8d);"
        "    color: white;"
        "    border: none;"
        "    padding: 8px 20px;"
        "    border-radius: 4px;"
        "    font-size: 13px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #7f8c8d, stop:1 #6c7a7b);"
        "}"
    );
    
    buttonLayout->addWidget(m_bindButton);
    buttonLayout->addWidget(m_cancelButton);
    mainLayout->addLayout(buttonLayout);
    
    // 连接信号
    connect(m_bindButton, &QPushButton::clicked, this, &DeviceScanDialog::onBindButtonClicked);
    connect(m_cancelButton, &QPushButton::clicked, this, &DeviceScanDialog::onCancelButtonClicked);
    connect(m_tableWidget, &QTableWidget::itemSelectionChanged, this, &DeviceScanDialog::onTableSelectionChanged);
}

void DeviceScanDialog::loadDevices(const QJsonArray& devices)
{
    m_tableWidget->setRowCount(0);  // 清空表格
    
    for (int i = 0; i < devices.size(); ++i)
    {
        QJsonObject deviceObj = devices[i].toObject();
        
        // 读取设备信息
        QString deviceName = deviceObj.value("devicename").toString();
        if (deviceName.isEmpty()) {
            deviceName = deviceObj.value("device_name").toString();
        }
        
        QString deviceId = deviceObj.value("deviceid").toString();
        QString type = deviceObj.value("type").toString();
        int online = deviceObj.value("online").toInt();
        int status = deviceObj.value("status").toInt();
        
        // 添加到表格
        int row = m_tableWidget->rowCount();
        m_tableWidget->insertRow(row);
        
        // 设备名称
        QTableWidgetItem* nameItem = new QTableWidgetItem(deviceName.isEmpty() ? "未命名设备" : deviceName);
        m_tableWidget->setItem(row, 0, nameItem);
        
        // 设备ID
        QTableWidgetItem* idItem = new QTableWidgetItem(deviceId);
        m_tableWidget->setItem(row, 1, idItem);
        
        // 设备类型
        QString typeStr = type.toUpper();
        if (typeStr == "LIGHT") typeStr = "灯";
        else if (typeStr == "FAN") typeStr = "风扇";
        else if (typeStr == "CAMERA") typeStr = "摄像头";
        else if (typeStr == "AIR_CONDITIONER") typeStr = "空调";
        else if (typeStr == "TEMP_HUMIDITY") typeStr = "温湿度传感器";
        
        QTableWidgetItem* typeItem = new QTableWidgetItem(typeStr);
        m_tableWidget->setItem(row, 2, typeItem);
        
        // 在线状态
        QTableWidgetItem* onlineItem = new QTableWidgetItem(online == 1 ? "在线" : "离线");
        onlineItem->setForeground(online == 1 ? QBrush(QColor("#27ae60")) : QBrush(QColor("#e74c3c")));
        m_tableWidget->setItem(row, 3, onlineItem);
        
        // 设备状态
        QTableWidgetItem* statusItem = new QTableWidgetItem(status == 1 ? "正常" : "故障");
        statusItem->setForeground(status == 1 ? QBrush(QColor("#27ae60")) : QBrush(QColor("#e67e22")));
        m_tableWidget->setItem(row, 4, statusItem);
    }
    
    // 更新设备数量
    m_countLabel->setText(QString("设备数量: %1").arg(devices.size()));
    
    qDebug() << "加载了" << devices.size() << "个未绑定设备到扫描对话框";
}

void DeviceScanDialog::onBindButtonClicked()
{
    int currentRow = m_tableWidget->currentRow();
    if (currentRow < 0) {
        QMessageBox::warning(this, "提示", "请先选择要绑定的设备");
        return;
    }
    
    // 获取选中的设备信息
    QString deviceId = m_tableWidget->item(currentRow, 1)->text();
    QString deviceName = m_tableWidget->item(currentRow, 0)->text();
    QString deviceType = m_tableWidget->item(currentRow, 2)->text();
    
    // 转换设备类型回英文
    if (deviceType == "灯") deviceType = "LIGHT";
    else if (deviceType == "风扇") deviceType = "FAN";
    else if (deviceType == "摄像头") deviceType = "CAMERA";
    else if (deviceType == "空调") deviceType = "AIR_CONDITIONER";
    else if (deviceType == "温湿度传感器") deviceType = "TEMP_HUMIDITY";
    
    qDebug() << "用户选择绑定设备：" << deviceName << "ID：" << deviceId << "类型：" << deviceType;
    
    // 发送绑定请求信号
    emit deviceBindRequested(deviceId, deviceName, deviceType);
    
    // 关闭对话框
    accept();
}

void DeviceScanDialog::onCancelButtonClicked()
{
    reject();
}

void DeviceScanDialog::onTableSelectionChanged()
{
    // 有选中行时启用绑定按钮
    m_bindButton->setEnabled(m_tableWidget->currentRow() >= 0);
}

