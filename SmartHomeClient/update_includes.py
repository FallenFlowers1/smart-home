#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
批量更新项目中所有 #include 路径
"""

import os
import re
from pathlib import Path

# 路径映射规则
INCLUDE_MAPPINGS = {
    # 网络模块
    '"NetworkManager.h"': '"Core/Network/NetworkManager.h"',
    
    # 认证界面
    '"LoginWidget.h"': '"UI/Auth/LoginWidget.h"',
    '"RegisterWidget.h"': '"UI/Auth/RegisterWidget.h"',
    '"ForgotPasswordWidget.h"': '"UI/Auth/ForgotPasswordWidget.h"',
    
    # 主界面
    '"MainWidget.h"': '"UI/Main/MainWidget.h"',
    
    # 对话框
    '"DeviceScanDialog.h"': '"UI/Dialogs/DeviceScanDialog.h"',
    '"CameraDialog.h"': '"UI/Dialogs/CameraDialog.h"',
    '"TempHumidityChartDialog.h"': '"UI/Dialogs/TempHumidityChartDialog.h"',
    
    # 设备基类
    '"Device.h"': '"Devices/Base/Device.h"',
    '"DevieceCard.h"': '"Devices/Base/DevieceCard.h"',
    
    # 指纹模块
    '"FingerprintDevice.h"': '"Devices/Fingerprint/FingerprintDevice.h"',
    '"FingerprintDialog.h"': '"Devices/Fingerprint/FingerprintDialog.h"',
    '"ModbusProtocol.h"': '"Devices/Fingerprint/ModbusProtocol.h"',
    
    # 人脸识别模块
    '"FaceRecognitionDevice.h"': '"Devices/FaceRecognition/FaceRecognitionDevice.h"',
    '"FaceRecognitionDialog.h"': '"Devices/FaceRecognition/FaceRecognitionDialog.h"',
    '"SeefaFaceClient.h"': '"Devices/FaceRecognition/SeefaFaceClient.h"',
    
    # 自定义控件
    '"TempHumidityGauge.h"': '"Widgets/TempHumidityGauge.h"',
    '"qcustomplot.h"': '"Widgets/qcustomplot.h"',
    
    # 多媒体
    '"FFmpegManager.h"': '"Media/FFmpegManager.h"',
}

def update_includes_in_file(file_path):
    """更新单个文件中的 include 路径"""
    try:
        with open(file_path, 'r', encoding='utf-8') as f:
            content = f.read()
        
        original_content = content
        changes_made = False
        
        # 逐行处理
        lines = content.split('\n')
        for i, line in enumerate(lines):
            if line.strip().startswith('#include'):
                for old_path, new_path in INCLUDE_MAPPINGS.items():
                    if old_path in line:
                        lines[i] = line.replace(old_path, new_path)
                        changes_made = True
                        print(f"  {file_path.name}: {old_path} -> {new_path}")
        
        if changes_made:
            new_content = '\n'.join(lines)
            with open(file_path, 'w', encoding='utf-8') as f:
                f.write(new_content)
            return True
        return False
        
    except Exception as e:
        print(f"错误处理文件 {file_path}: {e}")
        return False

def main():
    """主函数"""
    project_root = Path(__file__).parent
    src_dir = project_root / "src"
    
    print("=" * 60)
    print("开始更新 #include 路径...")
    print("=" * 60)
    
    # 查找所有 .h 和 .cpp 文件
    file_count = 0
    updated_count = 0
    
    for ext in ['*.h', '*.cpp']:
        for file_path in src_dir.rglob(ext):
            file_count += 1
            if update_includes_in_file(file_path):
                updated_count += 1
    
    print("=" * 60)
    print(f"完成！共检查 {file_count} 个文件，更新了 {updated_count} 个文件")
    print("=" * 60)

if __name__ == "__main__":
    main()

