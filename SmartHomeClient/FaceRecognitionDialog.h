#pragma once
#include <QDialog>
#include <QPushButton>
#include <QTableWidget>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QVideoWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include "FaceRecognitionDevice.h"

class FaceRecognitionDialog : public QDialog
{
    Q_OBJECT

public:
    explicit FaceRecognitionDialog(QWidget* parent = nullptr);
    ~FaceRecognitionDialog();
    
    void setUserToken(const QString& token);  // 设置用户token

private slots:
    // UI按钮槽函数
    void onStartCameraClicked();
    void onStopCameraClicked();
    void onRegisterButtonClicked();
    void onRecognizeButtonClicked();
    void onDeleteButtonClicked();
    void onRefreshListButtonClicked();

    // FaceRecognitionDevice 信号响应
    void onCameraStarted();
    void onCameraStopped();
    void onRegisterFinished(bool success, const QString& message);
    void onRecognizeFinished(bool success, const QString& userName);
    void onDeleteFinished(bool success, const QString& message);
    void onFaceListUpdated();
    void onDeviceError(const QString& error);
    void onSaveConfigClicked();
private:
    // UI组件
    QVideoWidget* m_videoWidget;           // 视频预览
    QTableWidget* m_faceTable;             // 人脸列表

    QPushButton* m_btnStartCamera;         // 启动摄像头
    QPushButton* m_btnStopCamera;          // 停止摄像头
    QPushButton* m_btnRegister;            // 注册
    QPushButton* m_btnRecognize;           // 识别
    QPushButton* m_btnDelete;              // 删除
    QPushButton* m_btnRefresh;             // 刷新列表

    QLineEdit* m_editServerIp;             // 服务器IP
    QLineEdit* m_editServerPort;           // 服务器端口
    QPushButton* m_btnSaveConfig;          // 保存配置

    // 设备对象
    FaceRecognitionDevice* m_device;

    // UI初始化方法
    void setupUI();
    void setupConnections();
    void updateFaceTable();
    void loadStyleSheet();    // 加载样式表
    void loadServerConfig();  // 加载服务器配置
};
