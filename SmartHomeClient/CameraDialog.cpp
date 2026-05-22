#include "CameraDialog.h"
#include "ui_CameraDialog.h"
#include <QMessageBox>
#include <QCameraDevice>
#include <QMediaDevices>
#include <QStandardPaths>
#include <QDateTime>
#include <QVBoxLayout>
#include <QFile>
#include "FaceRecognitionDialog.h"

// ：Qt 多媒体框架的核心组件
// - QCamera：摄像头设备对象，负责控制摄像头的启动、停止
// - QVideoWidget：视频显示控件，用于在界面上显示摄像头画面
// - QMediaCaptureSession：媒体捕获会话，连接摄像头和显示/录制组件
// - QMediaRecorder：媒体录制器，负责将视频保存到文件

CameraDialog::CameraDialog(QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::CameraDialog)
    , m_camera(nullptr)
    , m_captureSession(nullptr)
    , m_videoWidget(nullptr)
    , m_mediaRecorder(nullptr)
    ,m_ffmpegManager(nullptr) 
{
    // 初始化 UI 界面
    ui->setupUi(this);
    
    // 加载样式表
    loadStyleSheet();
    
    // 设置按钮ObjectName（用于特定样式）
    ui->btnStartCamera->setObjectName("btnStartCamera");
    ui->btnStopCamera->setObjectName("btnStopCamera");
    ui->btnStartRecord->setObjectName("btnStartRecord");
    ui->btnStartStream->setObjectName("btnStartStream");
    ui->btnStopStream->setObjectName("btnStopStream");
    
    //信号槽机制连接按钮事件
    // Qt 使用信号槽来处理事件，connect 函数将按钮的点击信号连接到处理函数
    connect(ui->btnStartCamera, &QPushButton::clicked, this, &CameraDialog::onStartCameraClicked);
    connect(ui->btnStopCamera, &QPushButton::clicked, this, &CameraDialog::onStopCameraClicked);
    connect(ui->btnStartRecord, &QPushButton::clicked, this, &CameraDialog::onStartRecordClicked);
    // Qt 6 推荐使用 activated 信号代替 currentIndexChanged
    connect(ui->cmaeraSelector, &QComboBox::activated, this, &CameraDialog::onCameraChanged);
    
    //推流按钮连接
    connect(ui->btnStartStream, &QPushButton::clicked, this, &CameraDialog::onStartStreamClicked);
    connect(ui->btnStopStream, &QPushButton::clicked, this, &CameraDialog::onStopStreamClicked);
    
    //创建视频显示控件
    // QVideoWidget 是 Qt 提供的视频显示控件
    m_videoWidget = new QVideoWidget(this);
    
    // 将视频控件添加到界面容器中
    QVBoxLayout* layout = new QVBoxLayout(ui->videoContainer);
    layout->setContentsMargins(0, 0, 0, 0); 
    layout->addWidget(m_videoWidget);
    
    //创建推流管理器
    m_ffmpegManager = new FFmpegManager(this);
    connect(m_ffmpegManager, &FFmpegManager::streamStarted, this, &CameraDialog::onStreamStarted);
    connect(m_ffmpegManager, &FFmpegManager::streamStopped, this, &CameraDialog::onStreamStopped);
    connect(m_ffmpegManager, &FFmpegManager::errorOccurred, this, &CameraDialog::onStreamError);

    // 加载系统可用的摄像头列表
    loadAvailableCanmeras();
    
    qDebug() << " CameraDialog 初始化完成";
}

CameraDialog::~CameraDialog()
{
    
    //停止摄像头并释放所有资源
    if (m_camera) {
        m_camera->stop();
    }
    
    delete ui;
}

// ========== 功能函数实现 ==========

//  功能1：加载系统可用的摄像头列表
void CameraDialog::loadAvailableCanmeras()
{
    qDebug() << " 正在扫描摄像头...";
    
    //获取系统所有可用的摄像头设备
    // QMediaDevices::videoInputs() 返回一个 QList<QCameraDevice>
    // 包含了系统中所有可用的摄像头设备信息
    const QList<QCameraDevice> cameras = QMediaDevices::videoInputs();
    
    if (cameras.isEmpty()) {
        qWarning() << " 未检测到摄像头设备！";
        QMessageBox::warning(this, "警告", "未检测到摄像头设备，请检查摄像头是否正常连接。");
        return;
    }
    
    // 将摄像头信息添加到下拉列表中
    for (const QCameraDevice& cameraDevice : cameras) {
        qDebug() << " 发现摄像头：" << cameraDevice.description();
        ui->cmaeraSelector->addItem(cameraDevice.description(), 
                                     QVariant::fromValue(cameraDevice));
    }
    
    qDebug() << " 摄像头列表加载完成，共找到" << cameras.size() << "个设备";
}

//打开摄像头
void CameraDialog::onStartCameraClicked()
{
    qDebug() << " 用户点击了【打开摄像头】按钮";
    
    //检查是否已经选择了摄像头
    if (ui->cmaeraSelector->count() == 0) {
        QMessageBox::warning(this, "错误", "没有可用的摄像头设备！");
        return;
    }
    
    // Qt 多媒体工作流程
    // 1：创建摄像头对象
    setupCamera();
    
    // 2：启动摄像头
    if (m_camera) {
        m_camera->start();
        qDebug() << " 摄像头已启动";
        
        // 更新按钮状态
        ui->btnStartCamera->setEnabled(false);
        ui->btnStopCamera->setEnabled(true);
        ui->btnStartRecord->setEnabled(true);
        ui->cmaeraSelector->setEnabled(false); // 禁止切换摄像头
        
        QMessageBox::information(this, "成功", "摄像头已打开！");
    }
}

// 关闭摄像头
void CameraDialog::onStopCameraClicked()
{
    qDebug() << " 用户点击了【关闭摄像头】按钮";
    
    // 停止摄像头
    if (m_camera) {
        m_camera->stop();
        qDebug() << " 摄像头已停止";
    }
    
    // 如果正在录制，也要停止录制
    if (m_mediaRecorder && m_mediaRecorder->recorderState() == QMediaRecorder::RecordingState) {
        m_mediaRecorder->stop();
        qDebug() << " 录制已停止";
    }
    
    // 更新按钮状态
    ui->btnStartCamera->setEnabled(true);
    ui->btnStopCamera->setEnabled(false);
    ui->btnStartRecord->setEnabled(false);
    ui->cmaeraSelector->setEnabled(true);
    
    QMessageBox::information(this, "提示", "摄像头已关闭");
}

// 开始录制视频
void CameraDialog::onStartRecordClicked()
{
    qDebug() << " 用户点击了【开始录制】按钮";
    
    if (!m_mediaRecorder) {
        qWarning() << "录制器未初始化！";
        return;
    }
    
    // 录制状态切换
    if (m_mediaRecorder->recorderState() == QMediaRecorder::RecordingState) {
        // 正在录制，点击按钮停止录制
        m_mediaRecorder->stop();
        ui->btnStartRecord->setText("开始录制");
        qDebug() << "录制已停止";
        QMessageBox::information(this, "成功", "视频已保存！");
    } else {
        // 未录制，点击按钮开始录制
        
        // 设置输出文件路径
        // 使用时间戳命名文件，避免重复
        QString videoPath = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation); //获取系统默认的 “视频保存目录” 路径
        QString fileName = QString("%1/SmartHome_%2.mp4")
            .arg(videoPath)
            .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
        
        m_mediaRecorder->setOutputLocation(QUrl::fromLocalFile(fileName));//设置输出文件路径
        m_mediaRecorder->record();
        
        ui->btnStartRecord->setText("停止录制");
        qDebug() << "开始录制，保存路径：" << fileName;
        QMessageBox::information(this, "提示", "开始录制视频！\n保存位置：" + fileName);
    }
}

// 功能5：切换摄像头
void CameraDialog::onCameraChanged(int index)
{
    qDebug() << "用户切换摄像头，索引：" << index;
    
    // 如果摄像头正在运行，不允许切换
    if (m_camera && m_camera->isActive()) {
        QMessageBox::warning(this, "提示", "请先关闭摄像头再切换！");
        return;
    }
}

void CameraDialog::onStartStreamClicked()
{
    qDebug() << "用户点击开始推流";

    //获取RTMP地址（从界面输入框）
    QString rtmpUrl = ui->lineEditRTMP->text().trimmed();

    if (rtmpUrl.isEmpty()) {
        QMessageBox::warning(this, "错误", "请输入 RTMP 推流地址！\n\n例如：rtmp://127.0.0.1:18005/live/test");
        return;
    }

    // 检查摄像头是否存在
    if (!m_camera) 
    {
        QMessageBox::warning(this, "错误", "请先选择摄像头！");
        return;
    }

    // 获取当前选择的摄像头名称
    QString cameraName = ui->cmaeraSelector->currentText();

    // 让 FFmpeg 独占摄像头
    if (m_camera->isActive()) {
        qDebug() << "停止 Qt 摄像头预览，让 FFmpeg 独占设备...";
        m_camera->stop();
    }

    // 开始推流
    bool success = m_ffmpegManager->startStreamFromCamera(cameraName, rtmpUrl);

    if (!success) 
    {
        QMessageBox::critical(this, "错误", "启动推流失败！请检查：\n1. FFmpeg 是否正确安装\n2. RTMP 地址是否正确");
        // 推流失败，重新打开预览
        m_camera->start();
    }
}

void CameraDialog::onStopStreamClicked()
{
    qDebug() << "用户点击停止推流";
    m_ffmpegManager->stopStream();
    
    // 停止推流后，重新启动 Qt 摄像头预览
    if (m_camera && !m_camera->isActive()) {
        qDebug() << "重新启动 Qt 摄像头预览...";
        m_camera->start();
    }
}

void CameraDialog::onStreamStarted()
{
    qDebug() << " 推流已启动";

    ui->btnStartStream->setEnabled(false);
    ui->btnStopStream->setEnabled(true);
    ui->lineEditRTMP->setEnabled(false);

    QMessageBox::information(this, "成功", 
        "推流已启动！\n\n"
        " 本地预览已停止，FFmpeg 正在推流中...\n"
        " 现在可以使用 VLC 播放器拉流观看！");
}

void CameraDialog::onStreamStopped()
{
    qDebug() << " 推流已停止";

    ui->btnStartStream->setEnabled(true);
    ui->btnStopStream->setEnabled(false);
    ui->lineEditRTMP->setEnabled(true);
    
    QMessageBox::information(this, "提示", "推流已停止！\n\n 本地预览已恢复。");
}

void CameraDialog::onStreamError(const QString& error)
{
    qWarning() << " 推流错误：" << error;
    QMessageBox::critical(this, "推流错误", error);
}

// 加载样式表
void CameraDialog::loadStyleSheet()
{
    QFile file(":/CameraDialog/resources/styles/camera_style.qss");
    
    if (file.open(QFile::ReadOnly))
    {
        QString styleSheet = QLatin1String(file.readAll());
        this->setStyleSheet(styleSheet);
        file.close();
        qDebug() << "摄像头界面样式加载成功";
    }
    else
    {
        qDebug() << "摄像头界面样式加载失败：" << file.errorString();
    }
}

// 初始化摄像头和相关组件
void CameraDialog::setupCamera()
{
    qDebug() << "正在设置摄像头...";
    
    //获取用户选择的摄像头设备
    QCameraDevice selectedCamera = ui->cmaeraSelector->currentData().value<QCameraDevice>();
    qDebug() << " 选择的摄像头：" << selectedCamera.description();
    
    //创建 Qt 多媒体组件
    //创建摄像头对象
    m_camera = new QCamera(selectedCamera, this);
    
    //创建媒体捕获会话!
    m_captureSession = new QMediaCaptureSession(this);
    
    //创建录制器
    m_mediaRecorder = new QMediaRecorder(this);
    
    // 连接各个组件
    // 捕获会话是中枢，连接摄像头、显示器、录制器
    m_captureSession->setCamera(m_camera);           // 设置输入源（摄像头）
    m_captureSession->setVideoOutput(m_videoWidget); // 设置显示输出（视频显示控件）
    m_captureSession->setRecorder(m_mediaRecorder);  // 设置录制器（录像器）
    
    qDebug() << " 摄像头设置完成";
}
