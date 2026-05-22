#pragma once
#include <QObject>
#include <QList>
#include <QImage>
#include <QCamera>
#include <QMediaCaptureSession>
#include <QImageCapture>
#include <QVideoWidget>
#include <QThread>
#include "SeefaFaceClient.h"

// 人脸信息结构体
struct FaceInfo
{
    QString userName;        // 用户名
    QString registeredTime;  // 注册时间
};

class FaceRecognitionDevice :public QObject
{
    Q_OBJECT;
public:
    explicit FaceRecognitionDevice(QObject* parent = nullptr);
    ~FaceRecognitionDevice();

    // 设置服务器
    void setServerUrl(const QString& url);
    void setUserToken(const QString& token);

    // 摄像头控制
    void startCamera(int cameraIndex = 0);
    void stopCamera();
    void setVideoOutput(QVideoWidget* videoWidget);

    // 人脸操作
    void registerFace(const QString& userName);      // 注册当前画面中的人脸
    void recognizeFace();                             // 识别当前画面中的人脸
    void deleteFace(const QString& userName);         // 删除人脸
    void refreshFaceList();                           // 刷新人脸列表

    // 获取列表
    QList<FaceInfo> getFaceList() const { return m_faceList; }

signals:
    // 摄像头信号
    void cameraStarted();
    void cameraStopped();
    void cameraError(const QString& error);

    // 通知FaceRecognitionDialog的槽函数
    // 人脸操作信号
    void registerFinished(bool success, const QString& message);
    void recognizeFinished(bool success, const QString& userName);
    void deleteFinished(bool success, const QString& message);
    void faceListUpdated();
    // 错误信号
    void deviceError(const QString& error);

private slots:
    // 摄像头槽函数
    void onImageCaptured(int id, const QImage& image);
    void onCameraError(QCamera::Error error);

    // SeefaFaceClient 信号响应
    void onRegisterFinished(bool success, const QString& message);
    void onRecognizeFinished(bool success, const QString& userName);
    void onGetFaceListFinished(bool success, const QStringList& userNames);
    void onDeleteFaceFinished(bool success, const QString& message);
    void onNetworkError(const QString& error);

private:
    // 网络客户端和子线程
    SeefaFaceClient* m_client;
    QThread* m_clientThread;  // 网络客户端工作线程

    // 摄像头对象
    QCamera* m_camera;
    QMediaCaptureSession* m_captureSession;
    QImageCapture* m_imageCapture;
    QVideoWidget* m_videoWidget;  // 视频输出控件

    // 数据管理
    QList<FaceInfo> m_faceList;

    // 操作状态
    enum OperationType {
        OP_NONE,
        OP_REGISTER,
        OP_RECOGNIZE
    };

    OperationType m_currentOperation;
    QString m_pendingUserName;  // 注册时暂存用户名
};