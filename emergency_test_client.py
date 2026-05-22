#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
应急测试客户端 - 无需任何依赖的DLL
用于立即测试服务器的AES加密功能
"""

from Crypto.Cipher import AES
import socket
import struct
import os

# ==================== 配置 ====================
SERVER_IP = "127.0.0.1"  # 修改为实际服务器IP
SERVER_PORT = 8888
AES_KEY = bytes.fromhex("a1b2c3d4e5f6789012345678abcdef01234567890abcdef1234567890abcdef")  # 64位十六进制密钥（32字节）
# =============================================

def send_encrypted(sock, json_str):
    """发送加密消息"""
    print(f"\n📤 发送: {json_str}")
    
    # 生成IV并加密
    iv = os.urandom(12)
    cipher = AES.new(AES_KEY, AES.MODE_GCM, nonce=iv)
    ciphertext, tag = cipher.encrypt_and_digest(json_str.encode())
    
    # 打包：Flag + Length + IV + Tag + 密文
    data = iv + tag + ciphertext
    packet = struct.pack('B', 0xAA) + struct.pack('>I', len(data)) + data
    
    sock.send(packet)
    print(f"✅ 已发送 {len(packet)} 字节")
    print(f"   密钥HEX: {AES_KEY.hex()}")

def receive_encrypted(sock):
    """接收加密消息"""
    print(f"\n📥 等待接收...")
    
    # 接收包头
    header = sock.recv(5)
    if len(header) < 5:
        return None
    
    flag, length = header[0], struct.unpack('>I', header[1:5])[0]
    print(f"   包头: 0x{flag:02X}, 长度: {length}")
    
    # 接收数据
    data = b''
    while len(data) < length:
        data += sock.recv(length - len(data))
    
    # 解密
    iv, tag, ciphertext = data[:12], data[12:28], data[28:]
    cipher = AES.new(AES_KEY, AES.MODE_GCM, nonce=iv)
    
    try:
        plaintext = cipher.decrypt_and_verify(ciphertext, tag)
        result = plaintext.decode()
        print(f"✅ 解密成功: {result}")
        return result
    except:
        print(f"❌ 解密失败")
        return None

# 主程序
if __name__ == "__main__":
    print("="*60)
    print("  应急测试客户端 - AES加密通信测试")
    print("="*60)
    
    try:
        # 连接服务器
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.connect((SERVER_IP, SERVER_PORT))
        print(f"\n✅ 已连接到 {SERVER_IP}:{SERVER_PORT}")
        
        # 测试消息
        send_encrypted(sock, '{"type":"test","message":"hello"}')
        response = receive_encrypted(sock)
        
        if response:
            print(f"\n🎉 测试成功！加密通信正常工作！")
        else:
            print(f"\n⚠️  收到回复但解密失败，请检查密钥是否一致")
        
    except Exception as e:
        print(f"\n❌ 错误: {e}")
    finally:
        sock.close()
    
    input("\n按Enter键退出...")

