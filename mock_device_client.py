#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
智能家居模拟设备客户端
用于模拟各种智能设备（灯、风扇、摄像头、空调、温湿度传感器等）
与服务器进行MQTT通信，测试设备相关功能
"""

import paho.mqtt.client as mqtt
import json
import time
import random
import threading
from datetime import datetime

class MockSmartDevice:
    """模拟智能设备基类"""
    
    def __init__(self, device_id, device_name, device_type, mqtt_broker="127.0.0.1", mqtt_port=1883):
        """
        初始化模拟设备
        
        Args:
            device_id: 设备唯一ID
            device_name: 设备显示名称
            device_type: 设备类型 (LIGHT/FAN/CAMERA/AIR_CONDITIONER/TEMP_HUMIDITY)
            mqtt_broker: MQTT服务器地址
            mqtt_port: MQTT服务器端口
        """
        self.device_id = device_id
        self.device_name = device_name
        self.device_type = device_type
        self.mqtt_broker = mqtt_broker
        self.mqtt_port = mqtt_port
        
        # 设备状态
        self.is_online = False
        self.is_bound = False
        self.power_on = False
        self.value1 = 0  # 例如：风扇速度、温度值
        self.value2 = 0  # 例如：湿度值
        
        # 生成模拟MAC地址
        self.mac = self._generate_mac()
        
        # MQTT客户端
        self.client = mqtt.Client(client_id="device_{}".format(device_id))
        self.client.on_connect = self.on_connect
        self.client.on_message = self.on_message
        self.client.on_disconnect = self.on_disconnect
        
        # 自动上报线程
        self.report_thread = None
        self.should_stop = False
        
    def _generate_mac(self):
        """生成随机MAC地址"""
        return ":".join(["{:02x}".format(random.randint(0, 255)) for _ in range(6)])
    
    def on_connect(self, client, userdata, flags, rc):
        """MQTT连接成功回调"""
        if rc == 0:
            print("[{}] ✅ MQTT连接成功".format(self.device_id))
            self.is_online = True
            
            # 订阅控制命令主题
            control_topic = "device/{}/set".format(self.device_id)
            client.subscribe(control_topic)
            print("[{}] 📡 订阅主题: {}".format(self.device_id, control_topic))
            
            # 发送设备发现广播
            self.announce_device()
        else:
            print("[{}] ❌ MQTT连接失败，错误码: {}".format(self.device_id, rc))
    
    def on_disconnect(self, client, userdata, rc):
        """MQTT断开连接回调"""
        print("[{}] ⚠️  MQTT连接断开".format(self.device_id))
        self.is_online = False
    
    def on_message(self, client, userdata, msg):
        """接收到MQTT消息回调"""
        try:
            payload = msg.payload.decode('utf-8')
            print("\n[{}] 📨 收到消息:".format(self.device_id))
            print("  主题: {}".format(msg.topic))
            print("  内容: {}".format(payload))
            
            # 解析JSON命令
            command_data = json.loads(payload)
            self.handle_command(command_data)
            
        except Exception as e:
            print("[{}] ❌ 处理消息失败: {}".format(self.device_id, e))
    
    def announce_device(self):
        """发送设备发现广播"""
        topic = "smarthome/discovery/announce"
        payload = {
            "deviceid": self.device_id,
            "devicename": self.device_name,
            "device_type": self.device_type,
            "mac": self.mac,
            "status": "bound" if self.is_bound else "unbound"
        }
        
        self.client.publish(topic, json.dumps(payload))
        print("[{}] 📢 发送设备发现广播: {}".format(self.device_id, payload))
    
    def handle_command(self, command_data):
        """处理控制命令"""
        command = command_data.get("command", "")
        
        if command == "turn_on":
            self.power_on = True
            print("[{}] 💡 设备已开启".format(self.device_id))
        elif command == "turn_off":
            self.power_on = False
            print("[{}] 🌙 设备已关闭".format(self.device_id))
        elif command == "setvalue":
            self.value1 = int(command_data.get("value1", 0))
            self.value2 = int(command_data.get("value2", 0))
            print("[{}] ⚙️  参数已设置: value1={}, value2={}".format(self.device_id, self.value1, self.value2))
        else:
            print("[{}] ❓ 未知命令: {}".format(self.device_id, command))
        
        # 上报设备状态
        time.sleep(0.2)  # 模拟设备响应延迟
        self.report_status()
    
    def report_status(self):
        """上报设备状态"""
        topic = "device/{}/status".format(self.device_id)
        payload = {
            "deviceid": self.device_id,
            "devicename": self.device_name,
            "type": self.device_type,
            "power": 1 if self.power_on else 0,
            "online": 1 if self.is_online else 0,
            "value1": self.value1,
            "value2": self.value2,
            "timestamp": datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        }
        
        self.client.publish(topic, json.dumps(payload))
        print("[{}] 📤 上报状态: power={}, value1={}, value2={}".format(self.device_id, payload['power'], self.value1, self.value2))
    
    def start(self):
        """启动设备"""
        try:
            print("\n[{}] 🚀 正在启动设备...".format(self.device_id))
            print("  设备名称: {}".format(self.device_name))
            print("  设备类型: {}".format(self.device_type))
            print("  MAC地址: {}".format(self.mac))
            print("  MQTT服务器: {}:{}".format(self.mqtt_broker, self.mqtt_port))
            
            self.client.connect(self.mqtt_broker, self.mqtt_port, 60)
            self.client.loop_start()
            
            return True
        except Exception as e:
            print("[{}] ❌ 启动失败: {}".format(self.device_id, e))
            return False
    
    def stop(self):
        """停止设备"""
        print("\n[{}] 🛑 正在停止设备...".format(self.device_id))
        self.should_stop = True
        
        if self.report_thread and self.report_thread.is_alive():
            self.report_thread.join()
        
        self.client.loop_stop()
        self.client.disconnect()
        print("[{}] ✅ 设备已停止".format(self.device_id))
    
    def bind_device(self):
        """标记设备为已绑定状态"""
        self.is_bound = True
        print("[{}] 🔗 设备已绑定".format(self.device_id))
        self.announce_device()


class TempHumiditySensor(MockSmartDevice):
    """温湿度传感器（带自动上报功能）"""
    
    def __init__(self, device_id, device_name, mqtt_broker="127.0.0.1", mqtt_port=1883):
        super().__init__(device_id, device_name, "TEMP_HUMIDITY", mqtt_broker, mqtt_port)
        self.report_interval = 5  # 5秒上报一次
        
    def start(self):
        """启动传感器并开始自动上报"""
        if super().start():
            # 启动自动上报线程
            self.report_thread = threading.Thread(target=self._auto_report)
            self.report_thread.daemon = True
            self.report_thread.start()
            return True
        return False
    
    def _auto_report(self):
        """自动上报温湿度数据"""
        print("[{}] 🔄 开始自动上报温湿度数据（间隔{}秒）".format(self.device_id, self.report_interval))
        
        while not self.should_stop:
            if self.is_online and self.power_on:
                # 模拟温湿度变化
                self.value1 = round(random.uniform(20.0, 28.0), 1)  # 温度 20-28°C
                self.value2 = round(random.uniform(40.0, 70.0), 1)  # 湿度 40-70%
                
                self.report_status()
            
            time.sleep(self.report_interval)


def print_menu():
    """打印操作菜单"""
    print("\n" + "="*60)
    print("           智能家居模拟设备管理系统")
    print("="*60)
    print("\n【设备操作】")
    print("  1. 创建灯设备 (LIGHT)")
    print("  2. 创建风扇设备 (FAN)")
    print("  3. 创建摄像头设备 (CAMERA)")
    print("  4. 创建空调设备 (AIR_CONDITIONER)")
    print("  5. 创建温湿度传感器 (TEMP_HUMIDITY)")
    print("\n【其他操作】")
    print("  6. 查看所有设备")
    print("  7. 手动触发设备上报")
    print("  8. 模拟设备绑定")
    print("  9. 停止某个设备")
    print("  0. 退出程序")
    print("="*60)


def main():
    """主函数"""
    print("\n" + "🏠 "*20)
    print("      欢迎使用智能家居模拟设备客户端")
    print("🏠 "*20)
    
    # 设备列表
    devices = {}
    device_counter = {"LIGHT": 1, "FAN": 1, "CAMERA": 1, "AIR_CONDITIONER": 1, "TEMP_HUMIDITY": 1}
    
    # MQTT配置（可以修改为你的服务器地址）
    mqtt_broker = input("\n请输入MQTT服务器地址 [默认: 127.0.0.1]: ").strip() or "127.0.0.1"
    mqtt_port_str = input("请输入MQTT服务器端口 [默认: 1883]: ").strip()
    mqtt_port = int(mqtt_port_str) if mqtt_port_str else 1883
    
    try:
        while True:
            print_menu()
            choice = input("\n请选择操作 [0-9]: ").strip()
            
            if choice == "1":  # 创建灯
                device_id = "light_{:03d}".format(device_counter['LIGHT'])
                device_name = "智能灯{}".format(device_counter['LIGHT'])
                device = MockSmartDevice(device_id, device_name, "LIGHT", mqtt_broker, mqtt_port)
                if device.start():
                    devices[device_id] = device
                    device_counter['LIGHT'] += 1
                    print("✅ 设备 {} 创建成功！".format(device_id))
                
            elif choice == "2":  # 创建风扇
                device_id = "fan_{:03d}".format(device_counter['FAN'])
                device_name = "智能风扇{}".format(device_counter['FAN'])
                device = MockSmartDevice(device_id, device_name, "FAN", mqtt_broker, mqtt_port)
                if device.start():
                    devices[device_id] = device
                    device_counter['FAN'] += 1
                    print("✅ 设备 {} 创建成功！".format(device_id))
                
            elif choice == "3":  # 创建摄像头
                device_id = "camera_{:03d}".format(device_counter['CAMERA'])
                device_name = "智能摄像头{}".format(device_counter['CAMERA'])
                device = MockSmartDevice(device_id, device_name, "CAMERA", mqtt_broker, mqtt_port)
                if device.start():
                    devices[device_id] = device
                    device_counter['CAMERA'] += 1
                    print("✅ 设备 {} 创建成功！".format(device_id))
                
            elif choice == "4":  # 创建空调
                device_id = "ac_{:03d}".format(device_counter['AIR_CONDITIONER'])
                device_name = "智能空调{}".format(device_counter['AIR_CONDITIONER'])
                device = MockSmartDevice(device_id, device_name, "AIR_CONDITIONER", mqtt_broker, mqtt_port)
                if device.start():
                    devices[device_id] = device
                    device_counter['AIR_CONDITIONER'] += 1
                    print("✅ 设备 {} 创建成功！".format(device_id))
                
            elif choice == "5":  # 创建温湿度传感器
                device_id = "temp_hum_{:03d}".format(device_counter['TEMP_HUMIDITY'])
                device_name = "温湿度传感器{}".format(device_counter['TEMP_HUMIDITY'])
                device = TempHumiditySensor(device_id, device_name, mqtt_broker, mqtt_port)
                if device.start():
                    device.power_on = True  # 传感器默认开启
                    devices[device_id] = device
                    device_counter['TEMP_HUMIDITY'] += 1
                    print("✅ 设备 {} 创建成功！（将自动上报温湿度数据）".format(device_id))
                
            elif choice == "6":  # 查看所有设备
                if not devices:
                    print("\n⚠️  当前没有运行的设备")
                else:
                    print("\n" + "="*80)
                    print("{:<20} {:<15} {:<18} {:<10} {:<8}".format('设备ID', '设备名称', '类型', '状态', '绑定'))
                    print("="*80)
                    for dev_id, dev in devices.items():
                        status = "🟢在线" if dev.is_online else "🔴离线"
                        bound = "✅已绑定" if dev.is_bound else "⚪未绑定"
                        print("{:<20} {:<15} {:<18} {:<10} {:<8}".format(dev_id, dev.device_name, dev.device_type, status, bound))
                    print("="*80)
                
            elif choice == "7":  # 手动触发上报
                if not devices:
                    print("\n⚠️  当前没有运行的设备")
                else:
                    device_id = input("请输入设备ID: ").strip()
                    if device_id in devices:
                        devices[device_id].report_status()
                        print("✅ 设备 {} 已上报状态".format(device_id))
                    else:
                        print("❌ 设备 {} 不存在".format(device_id))
                
            elif choice == "8":  # 模拟设备绑定
                if not devices:
                    print("\n⚠️  当前没有运行的设备")
                else:
                    device_id = input("请输入要绑定的设备ID: ").strip()
                    if device_id in devices:
                        devices[device_id].bind_device()
                        print("✅ 设备 {} 已标记为绑定状态".format(device_id))
                    else:
                        print("❌ 设备 {} 不存在".format(device_id))
                
            elif choice == "9":  # 停止设备
                if not devices:
                    print("\n⚠️  当前没有运行的设备")
                else:
                    device_id = input("请输入要停止的设备ID: ").strip()
                    if device_id in devices:
                        devices[device_id].stop()
                        del devices[device_id]
                        print("✅ 设备 {} 已停止".format(device_id))
                    else:
                        print("❌ 设备 {} 不存在".format(device_id))
                
            elif choice == "0":  # 退出
                print("\n正在关闭所有设备...")
                for device in devices.values():
                    device.stop()
                print("\n👋 感谢使用，再见！")
                break
                
            else:
                print("\n❌ 无效的选择，请重新输入")
            
            # 等待用户查看结果
            if choice in ["1", "2", "3", "4", "5"]:
                input("\n按 Enter 继续...")
                
    except KeyboardInterrupt:
        print("\n\n⚠️  检测到 Ctrl+C，正在关闭所有设备...")
        for device in devices.values():
            device.stop()
        print("\n👋 程序已退出")
    except Exception as e:
        print("\n❌ 程序错误: {}".format(e))
        for device in devices.values():
            device.stop()


if __name__ == "__main__":
    main()

