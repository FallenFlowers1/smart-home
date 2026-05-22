# 智能家居服务器 (Smart Home Server)

基于 C++ 实现的高性能智能家居后端服务器，支持用户管理、设备控制、人脸识别、MQTT通信等功能。

## ✨ 主要特性

### 🏗️ 架构设计
- **高并发处理**：基于 `epoll` 的事件驱动模型
- **线程池**：高效的异步任务处理
- **多进程架构**：父进程处理客户端，子进程对接设备
- **模块化设计**：清晰的分层架构，易于维护和扩展

### 🔐 安全特性
- **AES-256-CBC 加密**：所有TCP通信使用军事级加密
- **Token认证**：基于雪花算法生成唯一Token
- **邮箱验证**：注册和密码重置使用验证码
- **配置文件保护**：敏感信息统一管理

### 📡 通信协议
- **TCP服务**：自定义二进制协议 + JSON数据
- **MQTT协议**：设备发现和控制
- **HTTP服务**：基于 `libevent` 的Web接口

### 🎯 核心功能
- ✅ 用户注册、登录、密码找回
- ✅ 设备扫描、绑定、控制
- ✅ 人脸识别（基于 SeetaFace2）
- ✅ 房间和设备管理
- ✅ 实时消息推送
- ✅ 图片 Base64 传输

## 📦 技术栈

| 技术 | 用途 |
|------|------|
| C++14 | 主要开发语言 |
| MySQL | 数据持久化 |
| OpenSSL | AES加密 |
| Mosquitto | MQTT通信 |
| libevent | HTTP服务 |
| SeetaFace2 | 人脸识别 |
| nlohmann/json | JSON解析 |
| libcurl | 邮件发送 |

## 🚀 快速开始

### 前置条件

确保系统已安装以下依赖：

```bash
# Ubuntu/Debian
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    libmysqlclient-dev \
    libssl-dev \
    libcurl4-openssl-dev \
    libevent-dev \
    libmosquitto-dev

# CentOS/RHEL
sudo yum install -y \
    gcc-c++ \
    cmake \
    mysql-devel \
    openssl-devel \
    libcurl-devel \
    libevent-devel \
    mosquitto-devel
```

### 编译项目

```bash
# 1. 克隆项目
git clone https://your-repo/smart-home-server.git
cd smart-home-server

# 2. 创建构建目录
mkdir -p build
cd build

# 3. 编译
cmake ..
make -j$(nproc)

# 4. 可执行文件
# ./server_main
```

### 配置服务器

```bash
# 1. 复制配置文件模板
cp config.example.json config.json

# 2. 编辑配置（重要！）
vim config.json
```

**必须修改的配置项**：
- `database.password` - 数据库密码
- `security.aes_key` - AES密钥（32字节，必须与客户端一致）
- `email.username` 和 `email.password` - 邮箱授权码

详细配置说明请参考：[配置文件说明.md](./配置文件说明.md)

### 初始化数据库

```bash
# 1. 登录MySQL
mysql -u root -p

# 2. 创建数据库
CREATE DATABASE smart_home CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;

# 3. 导入表结构（如果有SQL文件）
USE smart_home;
SOURCE database.sql;
```

### 启动服务器

```bash
# 开发模式（前台运行）
./server_main

# 生产模式（后台运行）
nohup ./server_main > server.log 2>&1 &
```

## 📖 项目结构

```
.
├── build/                  # 编译产物目录
├── includes/               # 头文件
│   ├── Application.h       # 应用主类
│   ├── AESCrypto.h        # AES加密
│   ├── Config.h           # 配置管理
│   ├── UserManager.h      # 用户管理
│   ├── DeviceManager.h    # 设备管理
│   ├── FaceManager.h      # 人脸识别
│   └── ...
├── src/                    # 源文件
│   ├── main.cpp           # 程序入口
│   ├── Application.cpp    # 应用实现
│   ├── AESCrypto.cpp      # 加密实现
│   ├── Config.cpp         # 配置实现
│   └── ...
├── models/                 # 人脸识别模型
├── SeetaFace2-master/     # 人脸识别库源码
├── config.json            # 配置文件（不提交）
├── config.example.json    # 配置模板
├── CMakeLists.txt         # 构建配置
└── README.md              # 本文件
```

## 🔒 安全性

### AES加密

本项目使用 **AES-256-CBC** 加密所有TCP通信：

- **密钥长度**：256位（32字节）
- **加密模式**：CBC（密码块链接）
- **初始化向量**：每次加密使用随机IV
- **填充方式**：PKCS#7

详细说明：[AES加密使用说明.md](./AES加密使用说明.md)

### 生成安全密钥

```bash
# 使用OpenSSL生成32字节随机密钥
openssl rand -base64 32 | cut -c1-32

# 示例输出：Pr0d!K3y#2023$SecureRandom32B
```

**⚠️ 重要提醒**：
- 客户端和服务器必须使用相同的密钥
- 不要将真实密钥提交到代码仓库
- 定期更换密钥提高安全性

## 📡 通信协议

### TCP数据包格式

```
+----------+----------+------------------+
| Flag(1B) | Len(4B)  | Encrypted Data   |
+----------+----------+------------------+
```

- **Flag**: 0xAA（标识数据包开始）
- **Length**: 加密后数据长度（大端序）
- **Data**: AES加密的JSON数据（包含16字节IV）

### JSON请求格式

```json
{
  "usage": "logging",
  "username": "user@example.com",
  "password": "password123"
}
```

### JSON响应格式

```json
{
  "code": 200,
  "message": "Success",
  "data": {
    "token": "1234567890",
    "userId": 1
  }
}
```

## 🧪 测试

### 测试AES加密

```bash
cd build
./test_aes_encryption
```

### 测试Mock数据库

```bash
cd build
./test_mock_database
```

## 📚 文档

| 文档 | 说明 |
|------|------|
| [开发文档.txt](./开发文档.txt) | 功能需求和开发计划 |
| [项目总结.md](./项目总结.md) | 项目架构和模块说明 |
| [项目架构说明.md](./项目架构说明.md) | 核心类和设计思想 |
| [配置文件说明.md](./配置文件说明.md) | 配置文件详细说明 |
| [AES加密使用说明.md](./AES加密使用说明.md) | AES加密实现和使用 |

## 🎨 设计模式

项目中应用的设计模式：

- **单例模式**：配置管理
- **工厂模式**：对象创建
- **策略模式**：数据库接口（支持Mock/Real切换）
- **观察者模式**：MQTT消息订阅
- **依赖注入**：模块解耦

## 🔧 故障排查

### 编译错误

```bash
# 找不到MySQL头文件
sudo apt-get install libmysqlclient-dev

# 找不到OpenSSL
sudo apt-get install libssl-dev

# CMake版本过低
# 需要 CMake 3.10+
```

### 运行错误

```bash
# 端口被占用
netstat -anp | grep 8888
kill -9 <PID>

# 数据库连接失败
# 检查 config.json 中的数据库配置

# 加密解密失败
# 确保客户端和服务器使用相同的 AES 密钥
```

## 🚧 开发路线图

### 第一阶段 ✅
- [x] TCP + epoll 高并发服务器
- [x] 线程池
- [x] MySQL数据库
- [x] JSON数据解析
- [x] 用户管理功能
- [x] AES加密传输
- [x] 面向对象设计

### 第二阶段 ✅
- [x] 多进程架构
- [x] 生产者消费者模型
- [x] libevent HTTP服务
- [x] Mosquitto MQTT通信
- [x] 设备信息管理
- [x] SeetaFace2 人脸识别
- [x] Token + 雪花算法

### 未来优化 🔮
- [ ] SQL预处理语句（防止注入）
- [ ] Redis缓存
- [ ] 日志系统（spdlog）
- [ ] 性能监控
- [ ] Docker部署
- [ ] 单元测试

## 🤝 贡献

欢迎提交 Issue 和 Pull Request！

## 📄 许可证

本项目仅用于学习和研究目的。

## 📞 联系方式

如有问题，请提交 Issue 或查阅项目文档。

---

**⭐ 如果这个项目对你有帮助，请给个星标！**

