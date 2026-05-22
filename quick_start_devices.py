#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
智能家居模拟设备 - 快速启动脚本
一键启动一组预配置的常用设备，方便快速测试
"""

import paho.mqtt.client as mqtt
import json
import time
import random
import threading
from datetime import datetime
import signal
import sys

# 设备配置
MQTT_BROKER = "192.168.213.128"  # MQTT服务器地址
MQTT_PORT = 1883

class SimpleDevice:
    """简化版的模拟设备"""
    
    def __init__(self, device_id, device_name, device_type):
        self.device_id = device_id
        self.device_name = device_name
        self.device_type = device_type
        self.mac = self._generate_mac()
        self.power_on = False
        self.value1 = 0
        self.value2 = 0
        self.is_online = False
        
        self.client = mqtt.Client(client_id="device_{}".format(device_id))
        self.client.on_connect = self.on_connect
        self.client.on_message = self.on_message
        
    def _generate_mac(self):
        return ":".join(["{:02x}".format(random.randint(0, 255)) for _ in range(6)])
    
    def on_connect(self, client, userdata, flags, rc):
        if rc == 0:
            print("✅ [{}] {} 已连接".format(self.device_id, self.device_name))
            self.is_online = True
            client.subscribe("device/{}/set".format(self.device_id))
            
            # 发送设备发现广播
            payload = {
                "deviceid": self.device_id,
                "devicename": self.device_name,
                "device_type": self.device_type,
                "mac": self.mac,
                "status": "unbound"
            }
            client.publish("smarthome/discovery/announce", json.dumps(payload))
        else:
            print("❌ [{}] 连接失败".format(self.device_id))
    
    def on_message(self, client, userdata, msg):
        try:
            data = json.loads(msg.payload.decode('utf-8'))
            command = data.get("command", "")
            
            # ⭐ 任何命令都可以携带 value1/value2 参数
            if "value1" in data:
                try:
                    self.value1 = int(data["value1"]) if data["value1"] != "" else self.value1
                except (ValueError, TypeError):
                    pass
            
            if "value2" in data:
                try:
                    self.value2 = int(data["value2"]) if data["value2"] != "" else self.value2
                except (ValueError, TypeError):
                    pass
            
            # 处理具体命令
            if command == "turn_on":
                self.power_on = True
                print("💡 [{}] {} → 已开启 (参数: v1={}, v2={})".format(
                    self.device_id, self.device_name, self.value1, self.value2))
            elif command == "turn_off":
                self.power_on = False
                print("🌙 [{}] {} → 已关闭".format(self.device_id, self.device_name))
            elif command == "setvalue":
                print("⚙️  [{}] {} → 参数设置: v1={}, v2={}".format(
                    self.device_id, self.device_name, self.value1, self.value2))
            
            # 上报状态
            time.sleep(0.1)
            self.report_status()
            
        except Exception as e:
            print("❌ [{}] 处理命令失败: {}".format(self.device_id, e))
    
    def report_status(self):
        """上报设备状态"""
        payload = {
            "deviceid": self.device_id,
            "devicename": self.device_name,
            "type": self.device_type,
            "power": 1 if self.power_on else 0,
            "online": 1,
            "value1": self.value1,
            "value2": self.value2
        }
        self.client.publish("device/{}/status".format(self.device_id), json.dumps(payload))
    
    def start(self):
        """启动设备"""
        try:
            self.client.connect(MQTT_BROKER, MQTT_PORT, 60)
            self.client.loop_start()
            return True
        except Exception as e:
            print("❌ [{}] 启动失败: {}".format(self.device_id, e))
            return False
    
    def stop(self):
        """停止设备"""
        self.client.loop_stop()
        self.client.disconnect()


class TempHumSensor(SimpleDevice):
    """温湿度传感器（自动上报）"""
    
    def __init__(self, device_id, device_name):
        super().__init__(device_id, device_name, "TEMP_HUMIDITY")
        self.should_stop = False
        self.thread = None
    
    def start(self):
        if super().start():
            self.power_on = True
            self.thread = threading.Thread(target=self._auto_report)
            self.thread.daemon = True
            self.thread.start()
            return True
        return False
    
    def _auto_report(self):
        """每5秒自动上报温湿度"""
        time.sleep(2)  # 等待连接完成
        while not self.should_stop:
            if self.is_online:
                self.value1 = round(random.uniform(20.0, 28.0), 1)
                self.value2 = round(random.uniform(40.0, 70.0), 1)
                self.report_status()
                print("🌡️  [{}] 温度: {}°C, 湿度: {}%".format(self.device_id, self.value1, self.value2))
            time.sleep(5)
    
    def stop(self):
        self.should_stop = True
        super().stop()


# 全局设备列表
devices = []

def signal_handler(sig, frame):
    """处理 Ctrl+C 信号"""
    print("\n\n⚠️  正在关闭所有设备...")
    for device in devices:
        device.stop()
    print("👋 所有设备已关闭，再见！")
    sys.exit(0)


def main():
    """主函数"""
    print("\n" + "="*60)
    print("      🏠 智能家居模拟设备 - 快速启动")
    print("="*60)
    print("\nMQTT服务器: {}:{}".format(MQTT_BROKER, MQTT_PORT))
    print("\n将创建以下设备：")
    print("  • 卧室灯光 (light_001)")
    print("  • 客厅灯光 (light_002)")
    print("  • 卧室风扇 (fan_001)")
    print("  • 客厅摄像头 (camera_001)")
    print("  • 卧室空调 (ac_001)")
    print("  • 卧室温湿度传感器 (temp_hum_001) - 自动上报数据")
    print("\n" + "="*60)
    
    # 注册信号处理
    signal.signal(signal.SIGINT, signal_handler)
    
    input("\n按 Enter 开始启动设备...")
    
    # 创建设备
    print("\n正在启动设备...")
    print("-"*60)
    
    # 灯光设备
    devices.append(SimpleDevice("light_001", "卧室灯光", "LIGHT"))
    devices.append(SimpleDevice("light_002", "客厅灯光", "LIGHT"))
    
    # 风扇设备
    devices.append(SimpleDevice("fan_001", "卧室风扇", "FAN"))
    
    # 摄像头设备
    devices.append(SimpleDevice("camera_001", "客厅摄像头", "CAMERA"))
    
    # 空调设备
    devices.append(SimpleDevice("ac_001", "卧室空调", "AIR_CONDITIONER"))
    
    # 温湿度传感器
    devices.append(TempHumSensor("temp_hum_001", "卧室温湿度传感器"))
    
    # 启动所有设备
    for device in devices:
        device.start()
        time.sleep(0.5)  # 避免同时连接
    
    print("-"*60)
    print("\n✅ 已启动 {} 个设备！".format(len(devices)))
    print("\n提示：")
    print("  1. 在客户端中使用'扫描设备'功能可以看到这些设备")
    print("  2. 扫描后可以将设备添加到房间")
    print("  3. 添加后就可以控制设备了（开关、调节参数等）")
    print("  4. 温湿度传感器每5秒自动上报数据")
    print("  5. 按 Ctrl+C 退出程序")
    print("\n" + "="*60)
    
    # 显示设备列表
    print("\n当前运行的设备：")
    print("-"*60)
    for device in devices:
        print("  📱 {:<15} - {}".format(device.device_id, device.device_name))
    print("-"*60)
    
    print("\n设备正在运行中...\n")
    
    # 保持程序运行
    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        signal_handler(None, None)


if __name__ == "__main__":
    try:
        main()
    except Exception as e:
        print("\n❌ 错误: {}".format(e))
        for device in devices:
            device.stop()

