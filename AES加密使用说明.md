# AES加密使用说明

## 概述

本项目已经集成了 **AES-256-CBC** 加密功能，用于保护TCP通信的数据安全。

### 为什么需要加密？

- **明文传输风险**：用户名、密码、设备控制指令等敏感信息容易被窃听
- **数据篡改**：攻击者可能修改传输中的数据
- **重放攻击**：攻击者可能重放截获的数据包

### 加密方案

- **算法**：AES-256（高级加密标准，256位密钥）
- **模式**：CBC（密码块链接模式）
- **填充**：PKCS#7（自动处理数据对齐）
- **IV**：每次加密使用随机初始化向量（防止重放攻击）

## 快速开始

### 1. 安装依赖

确保系统已安装 OpenSSL 库：

```bash
# Ubuntu/Debian
sudo apt-get install libssl-dev

# CentOS/RHEL
sudo yum install openssl-devel

# macOS
brew install openssl
```

### 2. 编译项目

```bash
cd build
cmake ..
make
```

### 3. 运行测试

```bash
# 编译测试程序
g++ -std=c++14 test_aes_encryption.cpp src/AESCrypto.cpp src/PacketParse.cpp \
    -I./includes -lssl -lcrypto -o test_aes

# 运行测试
./test_aes
```

## 代码使用示例

### 基本加密/解密

```cpp
#include "AESCrypto.h"

// 创建加密器（32字节密钥）
string key = "MySecretKey123456789012345678901";
AESCrypto crypto(key);

// 加密
string plaintext = "Hello World";
vector<uint8_t> ciphertext = crypto.encrypt(plaintext);

// 解密
string decrypted = crypto.decrypt(ciphertext);
```

### 在网络传输中使用

```cpp
#include "PacketParse.h"

// 发送端
ParsePacket sender("MySecretKey123456789012345678901");
string json_data = "{\"user\":\"login\",\"password\":\"123\"}";
vector<uint8_t> packet = sender.makePacket(json_data);
send(socket, packet.data(), packet.size(), 0);

// 接收端
ParsePacket receiver("MySecretKey123456789012345678901");
receiver.appendData(received_data);
vector<string> messages = receiver.parsePacket();
```

### 控制加密开关

```cpp
ParsePacket parser(key);

// 启用加密（默认）
parser.setEncryptionEnabled(true);

// 禁用加密（测试用）
parser.setEncryptionEnabled(false);

// 查询状态
if (parser.isEncryptionEnabled()) {
    cout << "加密已启用" << endl;
}
```

## 数据包格式

### 加密前（明文传输）
```
+------+----------+----------------+
| Flag | Length   | JSON Data      |
| 1B   | 4B       | Variable       |
+------+----------+----------------+
```

### 加密后（密文传输）
```
+------+----------+-----+------------------+
| Flag | Length   | IV  | Encrypted Data   |
| 1B   | 4B       | 16B | Variable         |
+------+----------+-----+------------------+
```

- **Flag**: 0xAA（标识数据包开始）
- **Length**: 加密后数据的总长度（大端序）
- **IV**: 随机初始化向量（16字节）
- **Encrypted Data**: AES加密后的密文

## 密钥管理

### 当前实现（测试用）

```cpp
// src/PacketParse.cpp
static const std::string DEFAULT_AES_KEY = "MySecretKey123456789012345678901";
```

### 生产环境建议

1. **从配置文件读取**：
```cpp
// 从config.json读取密钥
Config config("config.json");
string key = config.get("aes_key");
ParsePacket parser(key);
```

2. **使用环境变量**：
```bash
export AES_KEY="your-32-byte-secret-key-here-ok"
```

```cpp
const char* key = getenv("AES_KEY");
if (key) {
    ParsePacket parser(key);
}
```

3. **使用密钥文件**：
```cpp
std::ifstream keyfile("/etc/smarthome/aes.key");
string key;
std::getline(keyfile, key);
ParsePacket parser(key);
```

### 生成安全的随机密钥

```cpp
string key = AESCrypto::generateRandomKey();
cout << "新密钥: " << key << endl;
// 保存到安全的地方
```

## 客户端配置

客户端（Android/iOS/Web）也需要使用相同的密钥：

### Android 示例

```java
// AESCrypto.java
public class AESCrypto {
    private static final String KEY = "MySecretKey123456789012345678901";
    private static final String ALGORITHM = "AES/CBC/PKCS5Padding";
    
    public static byte[] encrypt(String plaintext) {
        SecretKeySpec keySpec = new SecretKeySpec(KEY.getBytes(), "AES");
        Cipher cipher = Cipher.getInstance(ALGORITHM);
        
        // 生成随机IV
        byte[] iv = new byte[16];
        new SecureRandom().nextBytes(iv);
        IvParameterSpec ivSpec = new IvParameterSpec(iv);
        
        cipher.init(Cipher.ENCRYPT_MODE, keySpec, ivSpec);
        byte[] encrypted = cipher.doFinal(plaintext.getBytes());
        
        // 返回 IV + 密文
        byte[] result = new byte[iv.length + encrypted.length];
        System.arraycopy(iv, 0, result, 0, iv.length);
        System.arraycopy(encrypted, 0, result, iv.length, encrypted.length);
        return result;
    }
}
```

### JavaScript 示例（Node.js）

```javascript
const crypto = require('crypto');

const KEY = 'MySecretKey123456789012345678901';
const ALGORITHM = 'aes-256-cbc';

function encrypt(plaintext) {
    const iv = crypto.randomBytes(16);
    const cipher = crypto.createCipheriv(ALGORITHM, Buffer.from(KEY), iv);
    let encrypted = cipher.update(plaintext, 'utf8', 'hex');
    encrypted += cipher.final('hex');
    
    // 返回 IV + 密文
    return Buffer.concat([iv, Buffer.from(encrypted, 'hex')]);
}

function decrypt(ciphertext) {
    const iv = ciphertext.slice(0, 16);
    const encrypted = ciphertext.slice(16);
    const decipher = crypto.createDecipheriv(ALGORITHM, Buffer.from(KEY), iv);
    let decrypted = decipher.update(encrypted);
    decrypted = Buffer.concat([decrypted, decipher.final()]);
    return decrypted.toString('utf8');
}
```

## 性能影响

### 测试结果（参考）

| 数据大小 | 明文传输 | 加密传输 | 增加时间 |
|---------|---------|---------|---------|
| 100字节  | 0.001ms | 0.05ms  | +0.049ms |
| 1KB     | 0.01ms  | 0.08ms  | +0.07ms  |
| 10KB    | 0.1ms   | 0.3ms   | +0.2ms   |

**结论**：对于智能家居场景（小数据包），性能影响可以忽略不计。

## 安全建议

### ✅ 应该做的

1. **定期更换密钥**：建议每个月或每季度更换一次
2. **使用强密钥**：至少32字节随机字符
3. **保护密钥文件**：设置合适的文件权限（chmod 600）
4. **使用HTTPS传输密钥**：密钥交换时使用安全通道
5. **记录审计日志**：记录加密失败的情况

### ❌ 不应该做的

1. **不要硬编码密钥**：密钥不应该直接写在源代码中
2. **不要在网络上明文传输密钥**：使用密钥交换协议
3. **不要使用弱密钥**：避免使用"123456"这样的简单密钥
4. **不要重用IV**：每次加密都应该生成新的随机IV

## 故障排查

### 问题1：编译错误 `fatal error: openssl/aes.h`

**原因**：未安装OpenSSL开发库

**解决**：
```bash
sudo apt-get install libssl-dev
```

### 问题2：解密失败

**可能原因**：
1. 客户端和服务器使用的密钥不一致
2. 数据在传输中被损坏
3. 一端使用加密，另一端未启用加密

**检查**：
```cpp
if (decrypted.empty()) {
    cerr << "解密失败，请检查：" << endl;
    cerr << "1. 密钥是否一致？" << endl;
    cerr << "2. 数据是否完整？" << endl;
    cerr << "3. 是否都启用了加密？" << endl;
}
```

### 问题3：性能下降

**建议**：
1. 使用硬件加速（AES-NI指令集）
2. 减少小数据包的数量，批量发送
3. 只加密敏感数据，非敏感数据可以不加密

## 进阶功能

### 1. 密钥协商（Diffie-Hellman）

客户端和服务器动态协商密钥，而不是使用预共享密钥。

### 2. 消息认证码（HMAC）

在加密的基础上添加HMAC，防止数据被篡改。

### 3. 混合加密

对于大文件，使用RSA交换AES密钥，然后用AES加密数据。

## 参考资料

- [AES加密标准](https://en.wikipedia.org/wiki/Advanced_Encryption_Standard)
- [OpenSSL文档](https://www.openssl.org/docs/)
- [密码学最佳实践](https://owasp.org/www-project-cryptographic-best-practices/)

## 联系支持

如有问题，请查看项目文档或联系开发团队。

