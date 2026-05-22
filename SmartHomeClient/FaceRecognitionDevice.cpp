#include "FaceRecognitionDevice.h"
#include <QDebug>
#include <QDateTime>
#include <QMediaDevices>
#include <QCameraDevice>

FaceRecognitionDevice::FaceRecognitionDevice(QObject* parent)
    : QObject(parent)
    , m_client(nullptr)
    , m_clientThread(nullptr)
    , m_camera(nullptr)
    , m_captureSession(nullptr)
    , m_imageCapture(nullptr)
    , m_videoWidget(nullptr)
    , m_currentOperation(OP_NONE)
{
    // 创建子线程
    m_clientThread = new QThread(this);
    
    // 创建网络客户端对象

    m_client = new SeefaFaceClient();
    
    // 将客户端移到子线程
    m_client->moveToThread(m_clientThread);
    
    // 连接 SeefaFaceClient 的信号（跨线程连接会自动使用 Qt::QueuedConnection）
    connect(m_client, &SeefaFaceClient::registerFinished, this, &FaceRecognitionDevice::onRegisterFinished);
    connect(m_client, &SeefaFaceClient::recognizeFinished, this, &FaceRecognitionDevice::onRecognizeFinished);
    connect(m_client, &SeefaFaceClient::getFaceListFinished, this, &FaceRecognitionDevice::onGetFaceListFinished);
    connect(m_client, &SeefaFaceClient::deleteFaceFinished, this, &FaceRecognitionDevice::onDeleteFaceFinished);
    connect(m_client, &SeefaFaceClient::networkError, this, &FaceRecognitionDevice::onNetworkError);
    
    // 线程结束时清理客户端对象
    connect(m_clientThread, &QThread::finished, m_client, &QObject::deleteLater);
    
    // 启动线程
    m_clientThread->start();
    
    // 在子线程中初始化客户端（使用 Qt::QueuedConnection 确保在子线程中执行）
    QMetaObject::invokeMethod(m_client, "initialize", Qt::QueuedConnection);
    
    qDebug() << "人脸识别客户端已移至子线程";
}

FaceRecognitionDevice::~FaceRecognitionDevice()
{
    stopCamera();
    
    // 停止并清理子线程
    if (m_clientThread)
    {
        qDebug() << "正在停止人脸识别客户端线程...";
        m_clientThread->quit();  // 请求线程退出
        m_clientThread->wait();  // 等待线程结束
        qDebug() << "人脸识别客户端线程已停止";
    }
}

void FaceRecognitionDevice::setServerUrl(const QString& url)
{
    m_client->setServerUrl(url);
    qDebug() << "设置人脸识别服务器：" << url;
}

void FaceRecognitionDevice::setUserToken(const QString& token)
{
    m_client->setUserToken(token);
    qDebug() << "设置用户Token：" << token;
}

void FaceRecognitionDevice::startCamera(int cameraIndex)
{
    qDebug() << "启动摄像头，索引：" << cameraIndex;

    // 如果已经启动，先停止
    if (m_camera) {
        stopCamera();
    }

    // 获取可用摄像头列表
    const QList<QCameraDevice> cameras = QMediaDevices::videoInputs();

    if (cameras.isEmpty()) 
    {
        emit cameraError("未检测到摄像头设备");
        return;
    }

    // 选择摄像头
    QCameraDevice selectedCamera;
    if (cameraIndex >= 0 && cameraIndex < cameras.size()) {
        selectedCamera = cameras[cameraIndex];
    }
    else {
        selectedCamera = QMediaDevices::defaultVideoInput();
    }

    qDebug() << "选择的摄像头：" << selectedCamera.description();

    // 创建摄像头对象
    m_camera = new QCamera(selectedCamera, this);

    // 创建捕获会话
    m_captureSession = new QMediaCaptureSession(this);

    // 创建图像捕获器（用于拍照）
    m_imageCapture = new QImageCapture(this);

    // 连接各个组件
    m_captureSession->setCamera(m_camera);
    m_captureSession->setImageCapture(m_imageCapture);
    

    if (m_videoWidget) {
        m_captureSession->setVideoOutput(m_videoWidget);
        qDebug() << "视频输出已设置到捕获会话";
    }

    // 连接信号
    connect(m_camera, &QCamera::errorOccurred, this, &FaceRecognitionDevice::onCameraError);
    connect(m_imageCapture, &QImageCapture::imageCaptured, this, &FaceRecognitionDevice::onImageCaptured);

    // 启动摄像头
    m_camera->start();

    qDebug() << "摄像头已启动";
    emit cameraStarted();
}

void FaceRecognitionDevice::stopCamera()
{
    qDebug() << "停止摄像头";

    if (m_camera) 
    {
        m_camera->stop();
        m_camera->deleteLater();
        m_camera = nullptr;
    }

    if (m_captureSession) 
    {
        m_captureSession->deleteLater();
        m_captureSession = nullptr;
    }

    if (m_imageCapture) 
    {
        m_imageCapture->deleteLater();
        m_imageCapture = nullptr;
    }

    emit cameraStopped();
}


void FaceRecognitionDevice::setVideoOutput(QVideoWidget* videoWidget)
{
    m_videoWidget = videoWidget;
    qDebug() << "保存视频输出控件指针";
    
    // 如果捕获会话已经创建，立即设置
    if (m_captureSession && m_videoWidget) {
        m_captureSession->setVideoOutput(m_videoWidget);
        qDebug() << "视频输出已设置到捕获会话";
    }
}

void FaceRecognitionDevice::registerFace(const QString& userName)
{
    if (userName.isEmpty())
    {
        emit deviceError("用户名不能为空");
        return;
    }

    //检查摄像头是否已启动
    if (!m_imageCapture)
    {
        emit deviceError("请先启动摄像头");
        return;
    }

    qDebug() << "准备注册人脸：" << userName;

    // 保存用户名和操作类型
    m_pendingUserName = userName;
    m_currentOperation = OP_REGISTER;

    // 触发拍照 会产生信号到该类的槽函数onImageCaptured
    m_imageCapture->capture();
    
}

void FaceRecognitionDevice::recognizeFace()
{
    //检查摄像头是否已启动
    if (!m_imageCapture)
    {
        emit deviceError("请先启动摄像头");
        return;
    }

    qDebug() << "准备识别人脸：" ;
    m_currentOperation = OP_RECOGNIZE;

    // 触发拍照
    m_imageCapture->capture();
}

void FaceRecognitionDevice::deleteFace(const QString& userName)
{
    qDebug() << "删除人脸：" << userName;
    m_client->deleteFace(userName);
}

void FaceRecognitionDevice::refreshFaceList()
{
    qDebug() << "刷新人脸列表";
    m_client->getFaceList();
}

// ========== 槽函数 ==========

void FaceRecognitionDevice::onImageCaptured(int id, const QImage& image)
{
    qDebug() << "拍照完成，图片大小：" << image.size();

    // 根据当前操作类型调用不同的API
    if (m_currentOperation == OP_REGISTER) 
    {
        // 注册人脸
        qDebug() << "发送注册请求：" << m_pendingUserName;
        m_client->registerFace(m_pendingUserName, image);
    }
    else if (m_currentOperation == OP_RECOGNIZE)
    {
        // 识别人脸
        qDebug() << "发送识别请求";
        m_client->recognizeFace(image);
    }
    else 
    {
        qDebug() << "未知操作类型";
    }
}

void FaceRecognitionDevice::onCameraError(QCamera::Error error)
{
    QString errorMsg;
    switch (error) 
    {
    case QCamera::NoError:
        return;
    case QCamera::CameraError:
        errorMsg = "摄像头错误";
        break;
    default:
        errorMsg = QString("未知错误：%1").arg(error);
    }

    qDebug() << "摄像头错误：" << errorMsg;
    emit cameraError(errorMsg);
}

void FaceRecognitionDevice::onRegisterFinished(bool success, const QString& message)
{
    // 重置操作状态
    m_currentOperation = OP_NONE;
    m_pendingUserName.clear();

    if (success)
    {
        qDebug() << "注册人脸成功：" << message;

        refreshFaceList();
        emit registerFinished(true, message);
    }
    else
    {
        qDebug() << "注册人脸失败：" << message;
        emit registerFinished(false, message);
    }
}

void FaceRecognitionDevice::onRecognizeFinished(bool success, const QString& userName)
{
    // 重置操作状态
    m_currentOperation = OP_NONE;
    if (success)
    {
        qDebug() << "人脸识别成功：" << userName;

        emit recognizeFinished(success, userName);
    }
    else
    {
        qDebug() << "人脸识别失败：" << userName;
        emit recognizeFinished(success, userName);
    }
}

void FaceRecognitionDevice::onGetFaceListFinished(bool success, const QStringList& userNames)
{
    if (success)  //如果成功，更新 m_faceList
    {
        qDebug() << "获取人脸列表成功，共" << userNames.size() << "个";

        m_faceList.clear();

        for (const QString& userName : userNames)
        {
            FaceInfo info; //为每个用户创建FaceInfo
            info.userName = userName;
            info.registeredTime = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
            m_faceList.append(info);
        }
        emit faceListUpdated();
    }
    else
    {
        qDebug() << "获取人脸列表失败";
        emit deviceError("获取人脸列表失败");
    }
}

void FaceRecognitionDevice::onDeleteFaceFinished(bool success, const QString& message)
{
    if (success)
    {
        qDebug() << "删除人脸成功：" << message;

        refreshFaceList(); //调用Seetafaceclient的后去人脸列表函数
        emit deleteFinished(true, message); //通知UI
    }
    else
    {
        emit deleteFinished(false, message);
    }
}

void FaceRecognitionDevice::onNetworkError(const QString& error)
{
    emit deviceError(error);
}

