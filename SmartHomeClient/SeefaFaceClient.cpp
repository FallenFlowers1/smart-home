#include "SeefaFaceClient.h"
#include <QBuffer>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QUrl>
#include <QDebug>
#include <QJsonArray.h>
#include <QJsonValue>
#include <QNetworkProxy>
#include <QThread>
SeefaFaceClient::SeefaFaceClient(QObject* parent)
	:QObject(parent)
	,m_networkManager(nullptr)
{
}

SeefaFaceClient::~SeefaFaceClient()
{
	// 清理网络管理器
	if (m_networkManager)
	{
		m_networkManager->deleteLater();
		m_networkManager = nullptr;
	}
}

void SeefaFaceClient::initialize()
{
	// 在子线程中创建网络管理器
	if (!m_networkManager)
	{
		m_networkManager = new QNetworkAccessManager(this);
		m_networkManager->setProxy(QNetworkProxy::NoProxy);
		qDebug() << "SeefaFaceClient 已在线程中初始化：" << QThread::currentThread();
	}
}

void SeefaFaceClient::setServerUrl(const QString& url)
{
	m_serverUrl = url;
}

void SeefaFaceClient::setUserToken(const QString& token)
{
	m_userToken = token;
	qDebug() << "设置用户Token：" << token;
}

// ====== 网络请求成功响应的槽函数 ======

//获取 QNetworkReply 对象 - 从信号发送者获取
//检查网络错误 - 判断是否有网络问题
//读取响应数据 - 获取服务器返回的JSON
//解析JSON - 提取 code 和 message
//发射信号 - 通知 FaceRecognitionDevice
//清理资源 - 删除 reply 对象
void SeefaFaceClient::onRegisterReplyFinished()
{
	QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
	if (!reply)
	{
		qDebug() << "错误：无法获取reply对象";
		return;
	}

	if (reply->error() != QNetworkReply::NoError)
	{
		QString errorMsg = "网络错误:" + reply->errorString();
		qDebug() << errorMsg;
		emit networkError(errorMsg);  // 发射网络错误信号
		emit registerFinished(false, errorMsg); // 通知注册失败
		reply->deleteLater();
		return;
	}

	//没有错误就接收数据
	QByteArray responseData = reply->readAll();
	qDebug() << "收到注册响应：" << responseData;

	//解析JSON
	QJsonDocument doc = QJsonDocument::fromJson(responseData);
	QJsonObject json = doc.object();

	int code = json["code"].toInt();
	QString message = json["message"].toString();
	if (code == 200)
	{
		qDebug() << "人脸注册成功：" << message;
		emit registerFinished(true, message);
	}
	else
	{
		qDebug() << "人脸注册失败：" << message;
		emit registerFinished(false, message);
	}

	//清理资源
	reply->deleteLater();
}

void SeefaFaceClient::onRecognizeReplyFinished()
{
	QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
	if (!reply)
	{
		qDebug() << "错误：无法获取reply对象";
		return;
	}

	if (reply->error() != QNetworkReply::NoError)
	{
		QString errorMsg = "网络错误:" + reply->errorString();
		qDebug() << errorMsg;
		emit networkError(errorMsg);  // 发射网络错误信号
		emit recognizeFinished(false, errorMsg); // 通知注册失败
		reply->deleteLater();
		return;
	}

	//没有错误就接收数据
	QByteArray responseData = reply->readAll();
	qDebug() << "收到识别响应：" << responseData;

	//解析JSON
	QJsonDocument doc = QJsonDocument::fromJson(responseData);
	QJsonObject json = doc.object();

	int code = json["code"].toInt();
	QString message = json["message"].toString();
	QString username = json["username"].toString();

	if (code == 200)
	{
		qDebug() << "人脸识别成功：" << username;
		emit recognizeFinished(true, username);
	}
	else
	{
		qDebug() << "人脸识别失败：" << message;
		emit recognizeFinished(false, message);
	}

	//清理资源
	reply->deleteLater();
}

void SeefaFaceClient::onGetFaceListReplyFinished()
{
	QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
	if (!reply)
	{
		qDebug() << "错误：无法获取reply对象";
		return;
	}

	if (reply->error() != QNetworkReply::NoError)
	{
		QString errorMsg = "网络错误:" + reply->errorString();
		qDebug() << errorMsg;
		emit networkError(errorMsg);  // 发射网络错误信号
		emit getFaceListFinished(false, QStringList());
		reply->deleteLater();
		return;
	}

	//没有错误就接收数据
	QByteArray responseData = reply->readAll();
	qDebug() << "收到识别响应：" << responseData;

	//解析JSON
	QJsonDocument doc = QJsonDocument::fromJson(responseData);
	QJsonObject json = doc.object();

	QJsonArray usersArray = json["data"].toArray();
	int code = json["code"].toInt();
	QString message = json["message"].toString();

	QStringList userNames;
	for (const QJsonValue &value : usersArray)
	{
		userNames.append(value.toString());
	}

	if (code == 200)
	{
		qDebug() << "获取人脸列表成功，共" << userNames.size() << "个";
		emit getFaceListFinished(true, userNames);
	}
	else
	{
		emit getFaceListFinished(false, QStringList());
	}

	//清理资源
	reply->deleteLater();
}

void SeefaFaceClient::onDeleteFaceReplyFinished()
{
	QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
	if (!reply)
	{
		qDebug() << "错误：无法获取reply对象";
		return;
	}

	if (reply->error() != QNetworkReply::NoError)
	{
		QString errorMsg = "网络错误:" + reply->errorString();
		qDebug() << errorMsg;
		emit networkError(errorMsg);  // 发射网络错误信号
		emit deleteFaceFinished(false, errorMsg);
		reply->deleteLater();
		return;
	}

	//没有错误就接收数据
	QByteArray responseData = reply->readAll();
	qDebug() << "收到识别响应：" << responseData;

	//解析JSON
	QJsonDocument doc = QJsonDocument::fromJson(responseData);
	QJsonObject json = doc.object();

	int code = json["code"].toInt();
	QString message = json["message"].toString();

	if (code == 200)
	{
		qDebug() << "人脸删除成功：";
		emit deleteFaceFinished(true, message);
	}
	else
	{
		qDebug() << "人脸删除失败：";
		emit deleteFaceFinished(false, message);
	}

	//清理资源
	reply->deleteLater();
}

/* 将 QImage 转换为字节数组，再将字节数组转换为 Base64 编码 */
QByteArray SeefaFaceClient::imageToBase64(const QImage& image)
{
	//图片压缩：如果图片太大，缩小到640x480
	QImage processedImage = image;
	if (image.width() > 640 || image.height() > 480)
	{
		qDebug() << "原始图片尺寸：" << image.size() << "，压缩到 640x480";
		processedImage = image.scaled(640, 480, Qt::KeepAspectRatio, Qt::SmoothTransformation);
		qDebug() << " 压缩后尺寸：" << processedImage.size();
	}

	QByteArray byteArray;
	QBuffer buffer(&byteArray); // 创建内存缓冲区
	buffer.open(QIODevice::WriteOnly); // 打开缓冲区
	processedImage.save(&buffer, "JPEG", 85); // 保存为JPEG格式，质量85
	QByteArray byte64 = byteArray.toBase64(); // 转为Base64编码
	return byte64;
}

void SeefaFaceClient::registerFace(const QString& userName, const QImage& faceImage)
{
	if (!m_networkManager) {
		qWarning() << "网络管理器未初始化！";
		emit registerFinished(false, "网络管理器未初始化");
		return;
	}

	qDebug() << "开始注册人脸，用户名：" << userName;
	qDebug() << "原始图片大小：" << faceImage.size();
	
	//图片转Base64
	QByteArray imageBase64 = imageToBase64(faceImage);
	
	//  调试输出：打印Base64编码信息
	qDebug() << "Base64编码长度：" << imageBase64.length() << "字节";
	qDebug() << "Base64前100个字符：" << imageBase64.left(100);
	qDebug() << "Base64后100个字符：" << imageBase64.right(100);
	
	//构建JSON对象
	QJsonObject json;
	json["user"] = "userfaceupload";
	json["token"] = m_userToken;
	json["username"] = userName;
	json["image"] = QString(imageBase64);

	//将JSON对象转换为字节数组
	QJsonDocument doc(json);
	QByteArray jsondata = doc.toJson(QJsonDocument::Compact);

	//  调试输出：打印JSON数据（不包含图片，太长了）
	qDebug() << "JSON数据长度：" << jsondata.length() << "字节";
	qDebug() << "JSON字段：user =" << json["user"].toString();
	qDebug() << "JSON字段：token =" << json["token"].toString();
	qDebug() << "JSON字段：username =" << json["username"].toString();
	qDebug() << "JSON字段：image长度 =" << json["image"].toString().length() << "字符";

	//构建完整的URL
	QUrl url(m_serverUrl + "/api/user/userfaceupload");
	qDebug() << " 请求URL：" << url.toString();

	//创建网络请求
	QNetworkRequest request(url);
	request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

	//发送POST请求
	QNetworkReply* reply = m_networkManager->post(request, jsondata);

	//连接信号槽：当reply完成时，调用onRegisterReplyFinished
	connect(reply, &QNetworkReply::finished, this, &SeefaFaceClient::onRegisterReplyFinished);
	qDebug() << " 人脸注册请求已发送";
}

void SeefaFaceClient::recognizeFace(const QImage& faceImage)
{
	if (!m_networkManager) {
		qWarning() << "网络管理器未初始化！";
		emit recognizeFinished(false, "网络管理器未初始化");
		return;
	}

	qDebug() << "开始识别人脸";
	qDebug() << "原始图片大小：" << faceImage.size();
	
	//图片转Base64
	QByteArray imageBase64 = imageToBase64(faceImage);
	
	// 调试输出：打印Base64编码信息
	qDebug() << "Base64编码长度：" << imageBase64.length() << "字节";
	qDebug() << "Base64前100个字符：" << imageBase64.left(100);

	//构建JSON对象
	QJsonObject json;
	json["user"] = "userfacerecoginze";
	json["token"] = m_userToken;

	json["image"] = QString(imageBase64);

	//将JSON对象转换为字节数组
	QJsonDocument doc(json);
	QByteArray jsondata = doc.toJson(QJsonDocument::Compact);

	//  调试输出：打印JSON数据
	qDebug() << "JSON数据长度：" << jsondata.length() << "字节";
	qDebug() << "JSON字段：user =" << json["user"].toString();
	qDebug() << "JSON字段：token =" << json["token"].toString();
	qDebug() << "JSON字段：image长度 =" << json["image"].toString().length() << "字符";

	//构建完整的URL
	QUrl url(m_serverUrl + "/api/user/userfacerecognize");
	qDebug() << "请求URL：" << url.toString();

	//创建网络请求
	QNetworkRequest request(url);
	request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

	//发送POST请求
	QNetworkReply* reply = m_networkManager->post(request, jsondata);

	//连接信号槽：当reply完成时，调用onRecognizeReplyFinished
	connect(reply, &QNetworkReply::finished, this, &SeefaFaceClient::onRecognizeReplyFinished);
	qDebug() << "人脸识别请求已发送";
}

void SeefaFaceClient::getFaceList()
{
	if (!m_networkManager) {
		qWarning() << "网络管理器未初始化！";
		emit getFaceListFinished(false, QStringList());
		return;
	}

	qDebug() << "开始获取人脸列表";

	//构建JSON对象
	QJsonObject json;
	json["user"] = "getfacelist";
	json["token"] = m_userToken;

	//将JSON对象转换为字节数组
	QJsonDocument doc(json);
	QByteArray jsondata = doc.toJson(QJsonDocument::Compact);

	//  调试输出
	qDebug() << "JSON字段：user =" << json["user"].toString();
	qDebug() << "JSON字段：token =" << json["token"].toString();

	//构建完整的URL
	QUrl url(m_serverUrl + "/api/user/getfacelist");
	qDebug() << " 请求URL：" << url.toString();

	//创建网络请求
	QNetworkRequest request(url);
	request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

	//发送POST请求
	QNetworkReply* reply = m_networkManager->post(request, jsondata);

	//连接信号槽：当reply完成时，调用onGetFaceListReplyFinished
	connect(reply, &QNetworkReply::finished, this, &SeefaFaceClient::onGetFaceListReplyFinished);
	qDebug() << " 获取人脸列表请求已发送";
}

void SeefaFaceClient::deleteFace(const QString& userName)
{
	if (!m_networkManager) {
		qWarning() << "网络管理器未初始化！";
		emit deleteFaceFinished(false, "网络管理器未初始化");
		return;
	}

	qDebug() << "开始删除人脸" << userName;

	//构建JSON对象
	QJsonObject json;
	json["token"] = m_userToken;
	json["username"] = userName;

	//将JSON对象转换为字节数组
	QJsonDocument doc(json);
	QByteArray jsondata = doc.toJson(QJsonDocument::Compact);

	//构建完整的URL
	QUrl url(m_serverUrl + "/api/user/userfacedelete");

	//创建网络请求
	QNetworkRequest request(url);
	request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

	//发送POST请求
	QNetworkReply* reply = m_networkManager->post(request, jsondata);

	//连接信号槽：当reply完成时，调用onDeleteFaceReplyFinished
	connect(reply, &QNetworkReply::finished, this, &SeefaFaceClient::onDeleteFaceReplyFinished);
	qDebug() << "删除人脸请求已发送";
}