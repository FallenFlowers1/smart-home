#include "FFmpegManager.h"
#include <QDebug>
#include <QStandardPaths>
#include <QDir>

FFmpegManager::FFmpegManager(QObject* parent)
	:QObject(parent)
	, m_process(nullptr)
	, m_isStreaming(false)
{
	m_ffmpegPath = findFFmpegPath(); // FFmpeg 可执行文件路径

	if (m_ffmpegPath.isEmpty())
	{
		qDebug() << "未找到FFmpeg! 请确保FFmeg加入到环境变量";
	}
	else { qDebug() << "FFmpeg路径:" << m_ffmpegPath; }
}

FFmpegManager::~FFmpegManager()
{
	stopStream(); // 停止推流
}

QString FFmpegManager::findFFmpegPath()
{
	QString path = "D:/tools/ffmpeg/bin/ffmpeg.exe";
	// 检查文件是否存在
	if (QFile::exists(path)) {
		return path;  // 存在则返回该路径
	}
	else {
		return "未找到";  
	}
}

bool FFmpegManager::startStreamFromFile(const QString& inputFile, const QString& rtmpUrl)
{
	if (m_isStreaming)
	{
		qDebug() << "已经在推流";
		return false;
	}

	if (m_ffmpegPath.isEmpty())
	{
		emit errorOccurred("未找到 FFmpeg!");
		return false;
	}

	if (!QFile::exists(inputFile))
	{
		emit errorOccurred("输入文件不存在：" + inputFile);
		return false;
	}

	//创建QProcess
	m_process = new QProcess(this);

	//连接信号槽
	//1. 连接进程结束信号：当FFmpeg进程（m_process）执行结束时触发
	connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
		    this, &FFmpegManager::onProcessFinished);

	// 2. 连接进程错误信号：当FFmpeg进程启动失败或运行中发生错误时触发
	connect(m_process, &QProcess::errorOccurred,
		    this, &FFmpegManager::onProcessError);

	// 3. 连接标准输出可读信号：当FFmpeg进程有标准输出（stdout）数据时触发
	connect(m_process, &QProcess::readyReadStandardOutput, 
		    this, &FFmpegManager::onReadyReadStandardOutput);

	// 4. 连接标准错误可读信号：当FFmpeg进程有标准错误（stderr）输出时触发
	connect(m_process, &QProcess::readyReadStandardError, 
		    this, &FFmpegManager::onReadyReadStandardError);

	// 构建命令参数
	QStringList arguments;
	
	arguments << "-re"                  // 按原始帧率读取
		<< "-i" << inputFile      // 输入文件
		<< "-c" << "copy"         // 直接复制编码
		<< "-f" << "flv"          // 输出格式
		<< rtmpUrl;               // RTMP 地址
	
	qDebug() << "执行命令：" << m_ffmpegPath << arguments.join(" ");

	//启动进程
	m_process->start(m_ffmpegPath, arguments); //FFmpeg地址 + 传递的参数

	if (!m_process->waitForStarted(3000))
	{
		emit errorOccurred("启动 FFmpeg失败！");
		m_process->deleteLater();
		m_process = nullptr;
		return false;
	}

	m_isStreaming = true;
	emit streamStarted();
	qDebug() << "推流已经开始";
	return true;
}

bool FFmpegManager::startStreamFromCamera(const QString& cameraName, const QString& rtmpUrl)
{
	if (m_isStreaming)
	{
		qDebug() << "已经在推流";
		return false;
	}

	if (m_ffmpegPath.isEmpty())
	{
		emit errorOccurred("未找到 FFmpeg!");
		return false;
	}

	//创建QProcess
	m_process = new QProcess(this);

	//连接信号槽
	//1. 连接进程结束信号：当FFmpeg进程（m_process）执行结束时触发
	connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
		this, &FFmpegManager::onProcessFinished);

	// 2. 连接进程错误信号：当FFmpeg进程启动失败或运行中发生错误时触发
	connect(m_process, &QProcess::errorOccurred,
		this, &FFmpegManager::onProcessError);

	// 3. 连接标准输出可读信号：当FFmpeg进程有标准输出（stdout）数据时触发
	connect(m_process, &QProcess::readyReadStandardOutput,
		this, &FFmpegManager::onReadyReadStandardOutput);

	// 4. 连接标准错误可读信号：当FFmpeg进程有标准错误（stderr）输出时触发
	connect(m_process, &QProcess::readyReadStandardError,
		this, &FFmpegManager::onReadyReadStandardError);

	// 构建命令参数
	QStringList arguments;
	arguments << "-f" << "dshow"                    // DirectShow（Windows）
		<< "-i" << "video=" + cameraName      // 摄像头设备名称
		<< "-c:v" << "libx264"                // H.264 编码
		<< "-preset" << "ultrafast"           // 编码速度
		<< "-tune" << "zerolatency"           // 低延迟优化
		<< "-b:v" << "1000k"                  // 比特率 1Mbps
		<< "-f" << "flv"                      // 输出格式
		<< rtmpUrl;                           // RTMP 地址

	qDebug() << "执行命令：" << m_ffmpegPath << arguments.join(" ");

	// 启动进程
	m_process->start(m_ffmpegPath, arguments);

	if (!m_process->waitForStarted(3000))
	{
		emit errorOccurred("启动 FFmpeg失败！");
		m_process->deleteLater();
		m_process = nullptr;
		return false;
	}

	m_isStreaming = true;
	emit streamStarted();
	qDebug() << "推流已经开始";
	return true;
}

void FFmpegManager::stopStream()
{
	if (!m_isStreaming || !m_process)
	{
		return;
	}

	qDebug() << "正在停止推流...";

	//
    // 发送 'q' 命令给 FFmpeg去退出
	m_process->write("q\n");
	m_process->waitForBytesWritten(1000);

	//等待进程结束
	if (!m_process->waitForFinished(3000))
	{
		qDebug() << "FFmpeg 未响应，强制终止";
		m_process->kill();
		m_process->waitForFinished(1000);
	}

	m_process->deleteLater();
	m_process = nullptr;
	m_isStreaming = false;
	
	emit streamStopped();
	qDebug() << "推流已经结束";
}

// ===== 槽函数实现 =====
void FFmpegManager::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
	qDebug() << "FFmpeg 进程结束，结束码：" << exitCode;

	m_isStreaming = false;

	emit streamStopped();

	if (exitStatus == QProcess::CrashExit)
	{
		emit errorOccurred("FFmepg 异常退出！");
	}
}

void FFmpegManager::onProcessError(QProcess::ProcessError error)
{
	QString errorMsg;
	switch (error)
	{
	case QProcess::FailedToStart :
		errorMsg = "FFmpeg 启动失败，请检查路径是否正确";
		break;
	case  QProcess::Crashed:
		errorMsg = "FFmpeg 崩溃";
		break;
	default:
		errorMsg = "FFmpeg 发生错误：" + QString::number(error);
		break;
	}

	qDebug() << errorMsg;
	emit errorOccurred(errorMsg);
}

void FFmpegManager::onReadyReadStandardOutput()
{
	if (!m_process)
	{
		return;
	}

	QString output = QString::fromLocal8Bit(m_process->readAllStandardOutput());
	qDebug() << "FFmpeg输出" << output;
	emit outputReceived(output);
}

void FFmpegManager::onReadyReadStandardError()
{
	if (!m_process)
	{
		return;
	}

	QString output = QString::fromLocal8Bit(m_process->readAllStandardError());

	qDebug() << "FFmpeg" << output;
	
	emit outputReceived(output);
}

//在 CameraDialog 中集成推流功能