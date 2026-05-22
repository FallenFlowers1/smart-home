#include "FaceRecognitionDialog.h"
#include <QMessageBox>
#include <QInputDialog>
#include <QHeaderView>
#include <QSettings>
#include <QFile>

FaceRecognitionDialog::FaceRecognitionDialog(QWidget* parent)
    : QDialog(parent)
    , m_device(new FaceRecognitionDevice(this))
{
    setupUI();
    setupConnections();

    // 自动加载上次保存的服务器配置
    loadServerConfig();
}

FaceRecognitionDialog::~FaceRecognitionDialog()
{
    qDebug() << "FaceRecognitionDialog 开始析构";
    
    // 停止摄像头，释放资源
    if (m_device) {
        m_device->stopCamera();
        
    
        disconnect(m_device, nullptr, this, nullptr);
    }
    
    qDebug() << "FaceRecognitionDialog 析构完成";
}

void FaceRecognitionDialog::setUserToken(const QString& token)
{
    m_device->setUserToken(token);
    qDebug() << "FaceRecognitionDialog 设置用户Token";
}

void FaceRecognitionDialog::setupUI()
{
    setWindowTitle("人脸识别管理");
    resize(1000, 600);
    
    // 加载样式表
    loadStyleSheet();

    // 主布局
    QHBoxLayout* mainLayout = new QHBoxLayout(this);

    // ========== 左侧：视频预览区 ==========
    QVBoxLayout* leftLayout = new QVBoxLayout();

    // 视频预览
    QGroupBox* videoGroup = new QGroupBox("摄像头预览");
    QVBoxLayout* videoLayout = new QVBoxLayout(videoGroup);

    m_videoWidget = new QVideoWidget();
    m_videoWidget->setMinimumSize(480, 360);
    videoLayout->addWidget(m_videoWidget);

    leftLayout->addWidget(videoGroup);

    // 摄像头控制按钮
    QHBoxLayout* cameraControlLayout = new QHBoxLayout();
    m_btnStartCamera = new QPushButton("启动摄像头");
    m_btnStartCamera->setObjectName("btnStartCamera");  // 设置对象名用于QSS
    
    m_btnStopCamera = new QPushButton("停止摄像头");
    m_btnStopCamera->setObjectName("btnStopCamera");  // 设置对象名用于QSS
    m_btnStopCamera->setEnabled(false);  // 初始禁用

    cameraControlLayout->addWidget(m_btnStartCamera);
    cameraControlLayout->addWidget(m_btnStopCamera);
    leftLayout->addLayout(cameraControlLayout);

    // 人脸操作按钮
    QHBoxLayout* faceOpLayout = new QHBoxLayout();
    m_btnRegister = new QPushButton("注册人脸");
    m_btnRegister->setObjectName("btnRegister");  // 设置对象名用于QSS
    m_btnRegister->setEnabled(false);  // 初始禁用
    
    m_btnRecognize = new QPushButton("识别人脸");
    m_btnRecognize->setObjectName("btnRecognize");  // 设置对象名用于QSS
    m_btnRecognize->setEnabled(false);

    faceOpLayout->addWidget(m_btnRegister);
    faceOpLayout->addWidget(m_btnRecognize);
    leftLayout->addLayout(faceOpLayout);

    // 服务器配置
    QGroupBox* configGroup = new QGroupBox("服务器配置");
    QVBoxLayout* configLayout = new QVBoxLayout(configGroup);

    QHBoxLayout* ipLayout = new QHBoxLayout();
    ipLayout->addWidget(new QLabel("服务器IP:"));
    m_editServerIp = new QLineEdit();
    m_editServerIp->setPlaceholderText("请输入服务器IP地址");
    ipLayout->addWidget(m_editServerIp);
    
    QHBoxLayout* portLayout = new QHBoxLayout();
    portLayout->addWidget(new QLabel("端口:"));
    m_editServerPort = new QLineEdit();
    m_editServerPort->setPlaceholderText("请输入端口号");
    portLayout->addWidget(m_editServerPort);

    m_btnSaveConfig = new QPushButton("保存配置");

    configLayout->addLayout(ipLayout);
    configLayout->addLayout(portLayout);
    configLayout->addWidget(m_btnSaveConfig);

    leftLayout->addWidget(configGroup);
    leftLayout->addStretch();

    // ========== 右侧：人脸列表 ==========
    QVBoxLayout* rightLayout = new QVBoxLayout();

    QGroupBox* listGroup = new QGroupBox("已注册人脸列表");
    QVBoxLayout* listLayout = new QVBoxLayout(listGroup);

    // 创建表格
    m_faceTable = new QTableWidget();
    m_faceTable->setColumnCount(2);
    m_faceTable->setHorizontalHeaderLabels({ "用户名", "注册时间" });
    m_faceTable->horizontalHeader()->setStretchLastSection(true);
    m_faceTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_faceTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    listLayout->addWidget(m_faceTable);
    rightLayout->addWidget(listGroup);

    // 列表操作按钮
    QHBoxLayout* listOpLayout = new QHBoxLayout();
    m_btnRefresh = new QPushButton("刷新列表");
    m_btnRefresh->setObjectName("btnRefresh");  // 设置对象名用于QSS
    
    m_btnDelete = new QPushButton("删除选中");
    m_btnDelete->setObjectName("btnDelete");  // 设置对象名用于QSS

    listOpLayout->addWidget(m_btnRefresh);
    listOpLayout->addWidget(m_btnDelete);
    rightLayout->addLayout(listOpLayout);

    // ========== 组装主布局 ==========
    mainLayout->addLayout(leftLayout, 1);
    mainLayout->addLayout(rightLayout, 1);
}

void FaceRecognitionDialog::setupConnections()
{
    // 连接按钮信号
    connect(m_btnStartCamera, &QPushButton::clicked, this, &FaceRecognitionDialog::onStartCameraClicked);
    connect(m_btnStopCamera, &QPushButton::clicked, this, &FaceRecognitionDialog::onStopCameraClicked);
    connect(m_btnRegister, &QPushButton::clicked, this, &FaceRecognitionDialog::onRegisterButtonClicked);
    connect(m_btnRecognize, &QPushButton::clicked, this, &FaceRecognitionDialog::onRecognizeButtonClicked);
    connect(m_btnDelete, &QPushButton::clicked, this, &FaceRecognitionDialog::onDeleteButtonClicked);
    connect(m_btnRefresh, &QPushButton::clicked, this, &FaceRecognitionDialog::onRefreshListButtonClicked);
    connect(m_btnSaveConfig, &QPushButton::clicked, this, &FaceRecognitionDialog::onSaveConfigClicked);

    // 连接设备信号
    connect(m_device, &FaceRecognitionDevice::cameraStarted, this, &FaceRecognitionDialog::onCameraStarted);
    connect(m_device, &FaceRecognitionDevice::cameraStopped, this, &FaceRecognitionDialog::onCameraStopped);
    connect(m_device, &FaceRecognitionDevice::registerFinished, this, &FaceRecognitionDialog::onRegisterFinished);
    connect(m_device, &FaceRecognitionDevice::recognizeFinished, this, &FaceRecognitionDialog::onRecognizeFinished);
    connect(m_device, &FaceRecognitionDevice::deleteFinished, this, &FaceRecognitionDialog::onDeleteFinished);
    connect(m_device, &FaceRecognitionDevice::faceListUpdated, this, &FaceRecognitionDialog::onFaceListUpdated);
    connect(m_device, &FaceRecognitionDevice::deviceError, this, &FaceRecognitionDialog::onDeviceError);
}

// ==================== UI按钮槽函数 ====================
void FaceRecognitionDialog::onStartCameraClicked()
{
    qDebug() << "启动摄像头";
    
    // 设置视频输出（必须在启动前设置）
    m_device->setVideoOutput(m_videoWidget);
    
    // 启动摄像头
    m_device->startCamera();
}

void FaceRecognitionDialog::onStopCameraClicked()
{
    qDebug() << "拍照停止";
    m_device->stopCamera();
}

void FaceRecognitionDialog::onRegisterButtonClicked()
{
    qDebug() << "用户点击注册按钮";
    // 弹出对话框输入用户名
    bool ok;

    QString userName = QInputDialog::getText(this, "注册人脸",
        "请输入用户名：",
        QLineEdit::Normal,
        "", &ok);

    if (ok && !userName.isEmpty())
    {
        qDebug() << "准备注册人脸：" << userName;
        // 先提示用户，点击OK后再拍照注册
        QMessageBox::information(this, "提示", "请面向摄像头，准备拍照");
        m_device->registerFace(userName);
    }
}

void FaceRecognitionDialog::onRecognizeButtonClicked()
{
    qDebug() << "用户点击识别按钮";
    // 先提示用户，点击OK后再拍照识别
    QMessageBox::information(this, "提示", "请面向摄像头，准备识别");
    m_device->recognizeFace();
}

void FaceRecognitionDialog::onDeleteButtonClicked()
{
    // 获取选中的行
    int currentRow = m_faceTable->currentRow();
    if (currentRow < 0)
    {
        QMessageBox::warning(this, "提示", "请先选择要删除的人脸");
        return;
    }

    // 获取用户名
    QString userName = m_faceTable->item(currentRow, 0)->text();

    // 确认删除
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "确认删除",
        QString("确定要删除用户 %1 的人脸吗？").arg(userName),
        QMessageBox::Yes | QMessageBox::No
    );
    
    if (reply == QMessageBox::Yes)
    {
        qDebug() << "删除人脸：" << userName;
        m_device->deleteFace(userName);
    }
}

void FaceRecognitionDialog::onRefreshListButtonClicked()
{
    qDebug() << "用户点击刷新列表";
    m_device->refreshFaceList();
}

// ==================== 设备响应槽函数（由设备类发送信号） ====================
void FaceRecognitionDialog::onCameraStarted()
{
    qDebug() << "摄像头已启动";
    m_btnStartCamera->setEnabled(false);
    m_btnStopCamera->setEnabled(true);
    m_btnRegister->setEnabled(true);
    m_btnRecognize->setEnabled(true);
}

void FaceRecognitionDialog::onCameraStopped()
{
    qDebug() << "摄像头已停止";
    m_btnStartCamera->setEnabled(true);
    m_btnStopCamera->setEnabled(false);
    m_btnRegister->setEnabled(false);
    m_btnRecognize->setEnabled(false);
}

void FaceRecognitionDialog::onRegisterFinished(bool success, const QString& message)
{
    if (success)
    {
        QMessageBox::information(this, "成功", "人脸注册成功！\n" + message);
    }
    else
    {
        QMessageBox::critical(this, "失败", "人脸注册失败：\n" + message);

    }
}

void FaceRecognitionDialog::onRecognizeFinished(bool success, const QString& userName)
{
    if (success)
    {
        QMessageBox::information(this, "识别成功",
            QString("识别到用户：%1").arg(userName));
    }
    else
    {
        QMessageBox::warning(this, "识别失败", "未找到匹配的人脸");
    }
}

void FaceRecognitionDialog::onDeleteFinished(bool success, const QString& message)
{
    if (success)
    {
        QMessageBox::information(this, "成功", "人脸删除成功！");

    }
    else
    {
        QMessageBox::critical(this, "失败", "人脸删除失败：\n" + message);

    }
}

void FaceRecognitionDialog::onFaceListUpdated()
{
    updateFaceTable();
}

void FaceRecognitionDialog::onDeviceError(const QString& error)
{
    QMessageBox::critical(this, "错误", error);
}

void FaceRecognitionDialog::onSaveConfigClicked()
{
    QString ip = m_editServerIp->text().trimmed();
    QString port = m_editServerPort->text().trimmed();

    if (ip.isEmpty() || port.isEmpty())
    {
        QMessageBox::warning(this, "提示", "请输入完整的服务器地址");
        return;
    }

    QString url = QString("http://%1:%2").arg(ip).arg(port);
    m_device->setServerUrl(url);

    // 保存配置到本地（持久化）
    QSettings settings("SmartHome", "FaceRecognition");
    settings.setValue("face_server_ip", ip);
    settings.setValue("face_server_port", port);

    qDebug() << "设置人脸识别服务器：" << url;
    QMessageBox::information(this, "提示", "服务器配置已保存：\n" + url);
}

void FaceRecognitionDialog::loadStyleSheet()
{
    // 加载人脸识别对话框样式表
    QFile file(":/FaceWidget/resources/styles/face_recognition_style.qss");
    if (file.open(QFile::ReadOnly))
    {
        QString styleSheet = QLatin1String(file.readAll());
        this->setStyleSheet(styleSheet);
        file.close();
        qDebug() << "人脸识别样式加载成功";
    }
    else
    {
        qDebug() << "人脸识别样式加载失败：" << file.errorString();
    }
}

void FaceRecognitionDialog::loadServerConfig()
{
    // 从本地加载上次保存的服务器配置
    QSettings settings("SmartHome", "FaceRecognition");
    QString ip = settings.value("face_server_ip", "").toString();
    QString port = settings.value("face_server_port", "").toString();

    if (!ip.isEmpty() && !port.isEmpty())
    {
        // 设置到输入框
        m_editServerIp->setText(ip);
        m_editServerPort->setText(port);

        // 自动应用配置
        QString url = QString("http://%1:%2").arg(ip).arg(port);
        m_device->setServerUrl(url);

        qDebug() << "自动加载服务器配置：" << url;
    }
    else
    {
        qDebug() << "未找到保存的服务器配置";
    }
}

void FaceRecognitionDialog::updateFaceTable()
{
    // 清空表格
    m_faceTable->setRowCount(0);

    // 获取人脸列表
    QList<FaceInfo> faceList = m_device->getFaceList();

    for (int i = 0; i < faceList.size(); i++)
    {
        const FaceInfo& info = faceList[i];

        m_faceTable->insertRow(i);
        m_faceTable->setItem(i, 0, new QTableWidgetItem(info.userName));
        m_faceTable->setItem(i, 1, new QTableWidgetItem(info.registeredTime));
    }

    qDebug() << "人脸列表已更新，共" << faceList.size() << "条";
}

