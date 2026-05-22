#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
简单的MQTT连接测试脚本
"""

import paho.mqtt.client as mqtt
import time

def on_connect(client, userdata, flags, rc):
    if rc == 0:
        print("✅ 连接成功！")
    else:
        print("❌ 连接失败，错误码: {}".format(rc))

def on_disconnect(client, userdata, rc):
    print("⚠️ 连接断开")

# 创建客户端
client = mqtt.Client(client_id="test_device_001")
client.on_connect = on_connect
client.on_disconnect = on_disconnect

print("正在尝试连接到 192.168.2.130:1883...")

try:
    client.connect("192.168.2.130", 1883, 60)
    client.loop_start()
    
    # 等待5秒
    time.sleep(5)
    
    client.loop_stop()
    client.disconnect()
    print("✅ 测试完成")
    
except Exception as e:
    print("❌ 连接失败: {}".format(e))
    import traceback
    traceback.print_exc()

