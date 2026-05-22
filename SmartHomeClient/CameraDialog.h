#pragma once
#include <QDialog>
#include <QPushButton>      // 按钮控件
#include <QComboBox>        // 下拉框控件
#include <QLineEdit>        // 文本输入框
#include <QCamera>          // 摄像头设备
#include <QMediaCaptureSession> // 捕获会话，连接摄像头和显示器
#include <QVideoWidget>     // 视频显示控件
#include <QMediaRecorder>   // 视频录制
#include <QMediaDevices>    // 媒体设备
#include <QUrl>             // 用于设置录制文件路径
#include "FFmpegManager.h"

namespace Ui {
	class CameraDialog;
}

class CameraDialog : public QDialog
{
	Q_OBJECT

public:
	explicit CameraDialog(QWidget* parent = nullptr);
	~CameraDialog();

private slots:
	void onStartCameraClicked(); // 启动摄像头
	void onStopCameraClicked();  // 关闭摄像头
	void onStartRecordClicked(); // 开始录制
	void onCameraChanged(int index); // 切换摄像头

	// 推流控制
	void onStartStreamClicked();
	void onStopStreamClicked();
	void onStreamStarted();
	void onStreamStopped();
	void onStreamError(const QString& error);

private:
	Ui::CameraDialog* ui;

	QCamera* m_camera; // 摄像头对象
	QMediaCaptureSession* m_captureSession; // 捕获会话
	QVideoWidget* m_videoWidget; // 视频显示控件
	QMediaRecorder* m_mediaRecorder; // 录像器
	FFmpegManager* m_ffmpegManager; //推流管理器

	void setupCamera(); // 初始化摄像头
	void loadAvailableCanmeras(); // 加载可用摄像头列表
	void loadStyleSheet(); // 加载样式表
};