# 更新 .vcxproj 文件中的路径
$vcxproj = "SmartHomeClient.vcxproj"
$content = Get-Content $vcxproj -Raw -Encoding UTF8

# 路径映射
$mappings = @{
    # 主程序
    '"main.cpp"' = '"src\main.cpp"'
    
    # 核心模块 - 网络
    '"NetworkManager.cpp"' = '"src\Core\Network\NetworkManager.cpp"'
    '"NetworkManager.h"' = '"src\Core\Network\NetworkManager.h"'
    
    # 界面模块 - 认证
    '"LoginWidget.cpp"' = '"src\UI\Auth\LoginWidget.cpp"'
    '"LoginWidget.h"' = '"src\UI\Auth\LoginWidget.h"'
    '"LoginWidget.ui"' = '"src\UI\Auth\LoginWidget.ui"'
    '"RegisterWidget.cpp"' = '"src\UI\Auth\RegisterWidget.cpp"'
    '"RegisterWidget.h"' = '"src\UI\Auth\RegisterWidget.h"'
    '"RegisterWidget.ui"' = '"src\UI\Auth\RegisterWidget.ui"'
    '"ForgotPasswordWidget.cpp"' = '"src\UI\Auth\ForgotPasswordWidget.cpp"'
    '"ForgotPasswordWidget.h"' = '"src\UI\Auth\ForgotPasswordWidget.h"'
    '"ForgotPasswordWidget.ui"' = '"src\UI\Auth\ForgotPasswordWidget.ui"'
    
    # 界面模块 - 主界面
    '"MainWidget.cpp"' = '"src\UI\Main\MainWidget.cpp"'
    '"MainWidget.h"' = '"src\UI\Main\MainWidget.h"'
    '"MainWidget.ui"' = '"src\UI\Main\MainWidget.ui"'
    
    # 界面模块 - 对话框
    '"DeviceScanDialog.cpp"' = '"src\UI\Dialogs\DeviceScanDialog.cpp"'
    '"DeviceScanDialog.h"' = '"src\UI\Dialogs\DeviceScanDialog.h"'
    '"CameraDialog.cpp"' = '"src\UI\Dialogs\CameraDialog.cpp"'
    '"CameraDialog.h"' = '"src\UI\Dialogs\CameraDialog.h"'
    '"CameraDialog.ui"' = '"src\UI\Dialogs\CameraDialog.ui"'
    '"TempHumidityChartDialog.cpp"' = '"src\UI\Dialogs\TempHumidityChartDialog.cpp"'
    '"TempHumidityChartDialog.h"' = '"src\UI\Dialogs\TempHumidityChartDialog.h"'
    
    # 设备模块 - 基类
    '"Device.cpp"' = '"src\Devices\Base\Device.cpp"'
    '"Device.h"' = '"src\Devices\Base\Device.h"'
    '"DevieceCard.cpp"' = '"src\Devices\Base\DevieceCard.cpp"'
    '"DevieceCard.h"' = '"src\Devices\Base\DevieceCard.h"'
    
    # 设备模块 - 指纹
    '"FingerprintDevice.cpp"' = '"src\Devices\Fingerprint\FingerprintDevice.cpp"'
    '"FingerprintDevice.h"' = '"src\Devices\Fingerprint\FingerprintDevice.h"'
    '"FingerprintDialog.cpp"' = '"src\Devices\Fingerprint\FingerprintDialog.cpp"'
    '"FingerprintDialog.h"' = '"src\Devices\Fingerprint\FingerprintDialog.h"'
    '"ModbusProtocol.cpp"' = '"src\Devices\Fingerprint\ModbusProtocol.cpp"'
    '"ModbusProtocol.h"' = '"src\Devices\Fingerprint\ModbusProtocol.h"'
    
    # 设备模块 - 人脸识别
    '"FaceRecognitionDevice.cpp"' = '"src\Devices\FaceRecognition\FaceRecognitionDevice.cpp"'
    '"FaceRecognitionDevice.h"' = '"src\Devices\FaceRecognition\FaceRecognitionDevice.h"'
    '"FaceRecognitionDialog.cpp"' = '"src\Devices\FaceRecognition\FaceRecognitionDialog.cpp"'
    '"FaceRecognitionDialog.h"' = '"src\Devices\FaceRecognition\FaceRecognitionDialog.h"'
    '"SeefaFaceClient.cpp"' = '"src\Devices\FaceRecognition\SeefaFaceClient.cpp"'
    '"SeefaFaceClient.h"' = '"src\Devices\FaceRecognition\SeefaFaceClient.h"'
    
    # 自定义控件
    '"TempHumidityGauge.cpp"' = '"src\Widgets\TempHumidityGauge.cpp"'
    '"TempHumidityGauge.h"' = '"src\Widgets\TempHumidityGauge.h"'
    '"qcustomplot.cpp"' = '"src\Widgets\qcustomplot.cpp"'
    '"qcustomplot.h"' = '"src\Widgets\qcustomplot.h"'
    
    # 多媒体
    '"FFmpegManager.cpp"' = '"src\Media\FFmpegManager.cpp"'
    '"FFmpegManager.h"' = '"src\Media\FFmpegManager.h"'
    
    # 资源文件
    '"resources.qrc"' = '"resources\resources.qrc"'
}

# 执行替换
foreach ($old in $mappings.Keys) {
    $new = $mappings[$old]
    $content = $content.Replace($old, $new)
}

# 保存文件
[System.IO.File]::WriteAllText("$PWD\$vcxproj", $content, [System.Text.Encoding]::UTF8)

Write-Host "✅ .vcxproj 文件已更新！" -ForegroundColor Green

