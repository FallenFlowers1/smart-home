#!/usr/bin/env python3
"""
AES-256 密钥生成工具

生成安全的随机密钥用于客户端和服务器通信
"""

import os
import sys

def generate_encryption_key():
    """生成32字节（256位）的随机密钥"""
    key_bytes = os.urandom(32)
    key_hex = key_bytes.hex()
    return key_hex

if __name__ == "__main__":
    print("=" * 60)
    print("AES-256-GCM 加密密钥生成工具")
    print("=" * 60)
    print()
    
    key = generate_encryption_key()
    
    print("✅ 已生成256位（32字节）安全随机密钥：")
    print()
    print(key)
    print()
    print("密钥长度：", len(key), "个字符（代表32字节）")
    print()
    print("=" * 60)
    print("使用说明：")
    print("1. 复制上面的密钥")
    print("2. 打开 config.ini 文件")
    print("3. 将密钥粘贴到 EncryptionKey= 后面")
    print("4. 确保服务器使用相同的密钥！")
    print("=" * 60)
    print()
    print("⚠️  安全提示：")
    print("- 密钥必须保密，不要泄露")
    print("- 不要将密钥提交到版本控制系统")
    print("- 定期更换密钥（建议每月一次）")
    print("=" * 60)

