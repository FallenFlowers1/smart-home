# 智能家居测试客户端

## 编译问题解决方案

### Linux 系统 - 找不到 -lGL 错误

如果遇到 `error: 找不到 -lGL` 错误，请安装OpenGL开发库：

**Ubuntu/Debian:**
```bash
sudo apt-get update
sudo apt-get install libgl1-mesa-dev
sudo apt-get install qt5-default  # Qt 5
# 或者
sudo apt-get install qtbase5-dev qtbase5-dev-tools  # Qt 5
```

**CentOS/RHEL:**
```bash
sudo yum install mesa-libGL-devel
sudo yum install qt5-qtbase-devel
```

**Fedora:**
```bash
sudo dnf install mesa-libGL-devel
sudo dnf install qt5-qtbase-devel
```

**Arch Linux:**
```bash
sudo pacman -S mesa qt5-base
```

### Windows 系统

Windows平台不需要OpenGL库，项目配置已自动处理。

### 编译步骤

**Linux/Mac:**
```bash
cd qt_client
qmake
make
./SmartHomeClient
```

**Windows (MinGW):**
```cmd
cd qt_client
qmake
mingw32-make
release\SmartHomeClient.exe
```

**Windows (MSVC):**
```cmd
cd qt_client
qmake
nmake
release\SmartHomeClient.exe
```

## 功能说明

- ✅ TCP Socket通信（遵循服务器协议）
- ✅ 用户认证（登录、注册）
- ✅ 房间管理（添加、删除房间）
- ✅ 设备管理（添加、删除、扫描设备）
- ✅ 设备控制（开关、设置参数）
- ✅ 实时通信日志

## 使用说明

### 1. 连接服务器
- 输入服务器IP和端口（默认: 192.168.5.28:8888）
- 点击"连接服务器"

### 2. 用户登录
- 输入用户名（邮箱）和密码
- 点击"登录"
- Token会自动保存

### 3. 测试功能
- **房间管理**: 添加/删除房间
- **设备管理**: 添加/删除/扫描设备
- **设备控制**: 控制设备开关和参数

## 故障排除

### 编译错误

1. **找不到 Qt**
   - 确保Qt已正确安装
   - 将Qt的bin目录添加到PATH环境变量

2. **找不到 OpenGL (Linux)**
   - 安装mesa-libGL-devel开发包（见上方）

3. **找不到 qmake**
   - 添加Qt路径到PATH: `export PATH=/path/to/qt/bin:$PATH`

### 运行错误

1. **连接失败**
   - 检查服务器是否运行
   - 检查IP地址和端口是否正确
   - 检查防火墙设置

2. **登录失败**
   - 确认账号已注册
   - 检查密码是否正确

详细使用说明请参考服务器文档：`智能家居系统API接口文档.md`
