# Linux环境配置指南 - 测试新功能

> 在测试数据库连接池和AES-GCM之前，需要安装以下依赖库

---

## 📋 依赖库清单

你的项目需要以下库：

| 库名 | 用途 | 是否必需 |
|-----|------|---------|
| **OpenSSL** | AES-GCM加密 | ✅ 必需 |
| **MySQL客户端** | 数据库连接池 | ✅ 必需 |
| **libcurl** | 邮件发送 | ✅ 必需 |
| **libevent** | HTTP服务器 | ✅ 必需 |
| **libmosquitto** | MQTT客户端 | ✅ 必需 |
| **pthread** | 线程支持 | ✅ 必需（通常已安装） |
| **nlohmann-json** | JSON解析 | ✅ 必需 |
| **CMake** | 构建工具 | ✅ 必需 |
| **g++** | C++编译器 | ✅ 必需 |

---

## 🐧 Ubuntu/Debian 系统

### 方式1：一键安装（推荐）

```bash
# 更新软件包列表
sudo apt update

# 一次性安装所有依赖
sudo apt install -y \
    build-essential \
    cmake \
    libssl-dev \
    libmysqlclient-dev \
    libcurl4-openssl-dev \
    libevent-dev \
    libmosquitto-dev \
    nlohmann-json3-dev \
    pkg-config
```

### 方式2：逐个安装

```bash
# 基础编译工具
sudo apt install build-essential cmake

# OpenSSL开发库（AES加密）
sudo apt install libssl-dev

# MySQL客户端开发库（数据库连接池）
sudo apt install libmysqlclient-dev

# libcurl开发库（邮件发送）
sudo apt install libcurl4-openssl-dev

# libevent开发库（HTTP服务器）
sudo apt install libevent-dev

# Mosquitto客户端库（MQTT）
sudo apt install libmosquitto-dev

# JSON库
sudo apt install nlohmann-json3-dev

# pkg-config工具
sudo apt install pkg-config
```

### 验证安装

```bash
# 检查OpenSSL
pkg-config --modversion openssl
# 应该输出: 1.1.1 或更高版本

# 检查MySQL客户端
mysql_config --version
# 应该输出: 5.7 或 8.0

# 检查libcurl
curl-config --version
# 应该输出版本号

# 检查CMake
cmake --version
# 应该输出: 3.10 或更高版本
```

---

## 🎩 CentOS/RHEL 系统

### 方式1：一键安装（推荐）

```bash
# 启用EPEL仓库（如果还没有）
sudo yum install -y epel-release

# 一次性安装所有依赖
sudo yum install -y \
    gcc gcc-c++ make cmake \
    openssl-devel \
    mysql-devel \
    libcurl-devel \
    libevent-devel \
    mosquitto-devel \
    json-devel \
    pkg-config
```

### 方式2：逐个安装

```bash
# 基础编译工具
sudo yum install gcc gcc-c++ make cmake

# OpenSSL开发库
sudo yum install openssl-devel

# MySQL客户端开发库
sudo yum install mysql-devel

# libcurl开发库
sudo yum install libcurl-devel

# libevent开发库
sudo yum install libevent-devel

# Mosquitto客户端库
sudo yum install mosquitto-devel

# JSON库
sudo yum install json-devel

# pkg-config工具
sudo yum install pkg-config
```

---

## 🦎 Fedora 系统

```bash
# 一次性安装所有依赖
sudo dnf install -y \
    gcc gcc-c++ make cmake \
    openssl-devel \
    mysql-devel \
    libcurl-devel \
    libevent-devel \
    mosquitto-devel \
    json-devel \
    pkg-config
```

---

## 🐉 Arch Linux 系统

```bash
# 一次性安装所有依赖
sudo pacman -S --needed \
    base-devel cmake \
    openssl \
    mariadb-libs \
    curl \
    libevent \
    mosquitto \
    nlohmann-json \
    pkg-config
```

---

## ✅ 验证依赖安装

运行以下脚本快速检查所有依赖：

```bash
#!/bin/bash
echo "检查依赖库安装情况..."
echo "========================"

check_command() {
    if command -v $1 &> /dev/null; then
        echo "✅ $1 已安装"
        return 0
    else
        echo "❌ $1 未安装"
        return 1
    fi
}

check_library() {
    if pkg-config --exists $1 2>/dev/null; then
        version=$(pkg-config --modversion $1)
        echo "✅ $1 已安装 (版本: $version)"
        return 0
    else
        echo "❌ $1 未安装"
        return 1
    fi
}

# 检查编译工具
check_command gcc
check_command g++
check_command cmake
check_command make

# 检查库
check_library openssl
check_library libcurl
check_library libevent
check_library libmosquitto

# 检查MySQL
if mysql_config --version &> /dev/null; then
    version=$(mysql_config --version)
    echo "✅ MySQL客户端库已安装 (版本: $version)"
else
    echo "❌ MySQL客户端库未安装"
fi

# 检查nlohmann-json（可能不支持pkg-config）
if [ -f /usr/include/nlohmann/json.hpp ] || [ -f /usr/local/include/nlohmann/json.hpp ]; then
    echo "✅ nlohmann-json 已安装"
else
    echo "⚠️  nlohmann-json 可能未安装（某些系统使用json-devel）"
fi

echo "========================"
echo "检查完成！"
```

保存为 `check_deps.sh`，然后运行：

```bash
chmod +x check_deps.sh
./check_deps.sh
```

---

## 🔧 配置MySQL数据库

### 1. 安装MySQL服务器（如果还没有）

**Ubuntu/Debian:**
```bash
sudo apt install mysql-server
```

**CentOS/RHEL:**
```bash
sudo yum install mysql-server
# 或者
sudo yum install mariadb-server
```

### 2. 启动MySQL服务

```bash
# Ubuntu/Debian
sudo systemctl start mysql
sudo systemctl enable mysql

# CentOS/RHEL
sudo systemctl start mysqld  # 或 mariadb
sudo systemctl enable mysqld
```

### 3. 创建数据库和用户

```bash
# 登录MySQL
sudo mysql -u root -p

# 在MySQL shell中执行：
CREATE DATABASE smart_home CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;

CREATE USER 'smarthome_user'@'localhost' IDENTIFIED BY 'your_password';

GRANT ALL PRIVILEGES ON smart_home.* TO 'smarthome_user'@'localhost';

FLUSH PRIVILEGES;

EXIT;
```

### 4. 创建必要的表

```sql
-- 用户表
CREATE TABLE users (
    id INT PRIMARY KEY AUTO_INCREMENT,
    username VARCHAR(255) UNIQUE NOT NULL,
    password VARCHAR(255) NOT NULL,
    token VARCHAR(255),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 房间表
CREATE TABLE rooms (
    id INT PRIMARY KEY AUTO_INCREMENT,
    userid INT NOT NULL,
    roomname VARCHAR(255) NOT NULL,
    type VARCHAR(50) DEFAULT 'general',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (userid) REFERENCES users(id) ON DELETE CASCADE,
    UNIQUE KEY uk_user_room (userid, roomname)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 设备表
CREATE TABLE device (
    id INT PRIMARY KEY AUTO_INCREMENT,
    roomid INT NOT NULL,
    deviceid VARCHAR(255) UNIQUE NOT NULL,
    devicename VARCHAR(255) NOT NULL,
    type VARCHAR(50) NOT NULL,
    status INT DEFAULT 0,
    online TINYINT DEFAULT 0,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (roomid) REFERENCES rooms(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 人脸特征表
CREATE TABLE face_features (
    id INT PRIMARY KEY AUTO_INCREMENT,
    user_id VARCHAR(255) UNIQUE NOT NULL,
    feature_data BLOB,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
```

### 5. 更新config.json

```json
{
  "database": {
    "host": "127.0.0.1",
    "port": 3306,
    "user": "smarthome_user",
    "password": "your_password",
    "database": "smart_home",
    "pool_size": 10
  }
}
```

---

## 🚀 编译和测试

### 1. 创建构建目录

```bash
cd /path/to/your/project
mkdir -p build
cd build
```

### 2. 运行CMake配置

```bash
cmake ..
```

**预期输出：**
```
-- The C compiler identification is GNU ...
-- The CXX compiler identification is GNU ...
-- Found OpenSSL: /usr/lib/... (found version "1.1.1")
-- Found MySQL: /usr/include/mysql
-- Found CURL: /usr/lib/...
-- Found Libevent: /usr/lib/...
-- Found Mosquitto: /usr/lib/...
-- Configuring done
-- Generating done
```

### 3. 编译项目

```bash
make -j$(nproc)
```

这会编译：
- ✅ `server_main` - 主服务器程序
- ✅ `test_aes_encryption` - AES加密测试
- ✅ `test_gcm_pool` - 连接池和GCM测试

### 4. 运行测试程序

```bash
# 测试连接池和AES-GCM
./test_gcm_pool
```

**预期输出：**
```
==========================================
  AES-GCM 和数据库连接池测试程序
==========================================

========== 测试1: AES-GCM 基本加密解密 ==========
原始明文: Hello, AES-GCM!
密文长度: 43 字节
密文格式: IV(12) + Tag(16) + 数据(15)
解密明文: Hello, AES-GCM!
✅ 测试通过：加密解密成功！

========== 测试2: AES-GCM 防篡改验证 ==========
篡改密文中的一个字节...
GCM tag verification failed! Data may be tampered or corrupted!
✅ 测试通过：成功检测到数据被篡改！

...
```

---

## ⚠️ 常见问题排查

### Q1: CMake找不到OpenSSL

**错误信息：**
```
Could not find OpenSSL
```

**解决方法：**
```bash
# Ubuntu/Debian
sudo apt install libssl-dev

# 检查是否安装成功
pkg-config --modversion openssl
```

### Q2: 找不到MySQL头文件

**错误信息：**
```
mysql.h: No such file or directory
```

**解决方法：**
```bash
# Ubuntu/Debian
sudo apt install libmysqlclient-dev

# CentOS/RHEL
sudo yum install mysql-devel

# 检查
mysql_config --include
```

### Q3: 找不到nlohmann/json.hpp

**错误信息：**
```
fatal error: nlohmann/json.hpp: No such file or directory
```

**解决方法1（推荐）：** 安装系统包
```bash
# Ubuntu 18.04+
sudo apt install nlohmann-json3-dev

# CentOS/RHEL
sudo yum install json-devel
```

**解决方法2：** 手动下载头文件
```bash
# 创建目录
sudo mkdir -p /usr/local/include/nlohmann

# 下载单头文件
sudo wget https://github.com/nlohmann/json/releases/download/v3.11.2/json.hpp \
    -O /usr/local/include/nlohmann/json.hpp
```

### Q4: 链接时找不到库

**错误信息：**
```
/usr/bin/ld: cannot find -lmysqlclient
```

**解决方法：**
```bash
# 查找库文件位置
ldconfig -p | grep mysql

# 如果找不到，重新安装开发包
sudo apt install libmysqlclient-dev  # Ubuntu
sudo yum install mysql-devel          # CentOS
```

### Q5: 测试程序运行时找不到共享库

**错误信息：**
```
error while loading shared libraries: libmysqlclient.so.21
```

**解决方法：**
```bash
# 更新动态链接库缓存
sudo ldconfig

# 或者设置LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/usr/lib/mysql:$LD_LIBRARY_PATH
```

---

## 📊 快速检查清单

在编译前，确保以下所有项都打勾：

- [ ] 已安装 `gcc` 和 `g++` (版本 ≥ 5.0)
- [ ] 已安装 `cmake` (版本 ≥ 3.10)
- [ ] 已安装 `libssl-dev` (OpenSSL开发库)
- [ ] 已安装 `libmysqlclient-dev` (MySQL开发库)
- [ ] 已安装 `libcurl-dev` (libcurl开发库)
- [ ] 已安装 `libevent-dev` (libevent开发库)
- [ ] 已安装 `libmosquitto-dev` (Mosquitto开发库)
- [ ] 已安装 `nlohmann-json3-dev` (JSON库)
- [ ] MySQL服务已启动
- [ ] 已创建数据库和表
- [ ] config.json配置正确

---

## 🎯 推荐的完整流程

```bash
# 1. 安装所有依赖（Ubuntu/Debian）
sudo apt update
sudo apt install -y build-essential cmake libssl-dev libmysqlclient-dev \
    libcurl4-openssl-dev libevent-dev libmosquitto-dev nlohmann-json3-dev pkg-config

# 2. 配置MySQL
sudo systemctl start mysql
sudo mysql -u root -p < database_setup.sql

# 3. 编译项目
cd /path/to/project
mkdir -p build && cd build
cmake ..
make -j$(nproc)

# 4. 运行测试
./test_gcm_pool

# 5. 如果测试通过，运行主程序
./server_main
```

---

## 📞 需要帮助？

如果遇到其他问题：
1. 检查依赖是否全部安装：运行 `check_deps.sh`
2. 查看CMake配置输出，找到失败的库
3. 检查MySQL是否正常运行：`sudo systemctl status mysql`
4. 查看详细错误信息：`make VERBOSE=1`

---

**准备好了吗？** 按照上面的步骤安装依赖，然后就可以开始测试了！ 🚀

**更新时间**: 2024年  
**适用系统**: Ubuntu 18.04+, Debian 10+, CentOS 7+, Fedora 30+

