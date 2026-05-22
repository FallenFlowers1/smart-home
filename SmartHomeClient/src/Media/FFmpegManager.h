#pragma once
#include <QObject>
#include <QProcess>

class FFmpegManager :
    public QObject
{
    Q_OBJECT
public:
    explicit FFmpegManager(QObject *parent = nullptr);
    ~FFmpegManager();

    //开始推流（从本地视频文件）
    bool startStreamFromFile(const QString& inputFile, const QString& rtmpUrl);

    // 开始推流（从摄像头）
    bool startStreamFromCamera(const QString& cameraName, const QString& rtmpUrl);

    // 停止推流
    void stopStream();

    // 检查是否正在推流
    //bool isStreaming() const { return m_isStreaming; }

signals:
    void streamStarted();           // 推流开始
    void streamStopped();           // 推流停止
    void errorOccurred(const QString& error);  // 发生错误
    void outputReceived(const QString& output); // 接收FFmpeg输出信息

   
private slots:
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus); //当 FFmpeg 进程结束会收到信号被调用
    void onProcessError(QProcess::ProcessError error);
    void onReadyReadStandardOutput();
    void onReadyReadStandardError();

private:
    QProcess* m_process;
    bool m_isStreaming;
    QString m_ffmpegPath;  // FFmpeg 可执行文件路径

    QString findFFmpegPath();  // 自动查找 FFmpeg 路径
};

