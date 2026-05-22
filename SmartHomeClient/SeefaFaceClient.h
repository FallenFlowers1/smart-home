#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>
#include <QImage>

class SeefaFaceClient : public QObject
{
	Q_OBJECT
public:
	explicit SeefaFaceClient(QObject* parent = nullptr);
	~SeefaFaceClient();

	void registerFace(const QString& userName, const QImage& faceImage); // 注册人脸
	void recognizeFace(const QImage& faceImage); // 识别人脸
	void getFaceList(); // 获取人脸列表
	void deleteFace(const QString& userName); // 删除人脸

	void setServerUrl(const QString& url);
	void setUserToken(const QString& token); // 设置用户token

public slots:
	void initialize(); // 在子线程中初始化

signals:
	// 通知FaceRecognitionDevice的槽函数
	void registerFinished(bool success, const QString& message); // 注册结果
	void recognizeFinished(bool success, const QString& userName); // 识别结果
	void getFaceListFinished(bool success, const QStringList& userNames); // 获取列表结果
	void deleteFaceFinished(bool success, const QString& message);  // 删除结果
	void networkError(const QString& error); // 网络错误 
private slots:
	void onRegisterReplyFinished();
	void onRecognizeReplyFinished();
	void onGetFaceListReplyFinished();
	void onDeleteFaceReplyFinished();
private:
	QNetworkAccessManager* m_networkManager; //网络管理器
	QString m_serverUrl; //服务器地址
	QString m_userToken; // 用户token
	QByteArray imageToBase64(const QImage& image);
};