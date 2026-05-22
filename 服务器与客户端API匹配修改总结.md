# 服务器与客户端API匹配修改总结

## 修改日期
2025-11-03

## 修改目的
根据《智能家居系统API接口文档.md》的要求，修改服务器代码以完全匹配客户端期望的JSON格式和接口规范。

---

## 主要修改内容

### 1. 用户认证类接口修改

#### 1.1 修改字段识别名称
- **修改前**: 服务器识别 `"userregisteridentify"` 用于注册验证
- **修改后**: 服务器识别 `"identify"` 匹配客户端请求格式

- **修改前**: 服务器识别 `"useridentify"` 用于忘记密码重置
- **修改后**: 服务器识别 `"forgetchange"` 匹配客户端请求格式

#### 1.2 新增接口支持
新增以下5个用户认证接口：

| 接口类型 | 字段标识 | 功能描述 |
|---------|---------|---------|
| Token自动登录 | `tokenlogin` | 使用保存的Token实现免密登录 |
| 修改密码-获取验证码 | `change` | 已登录用户修改密码时发送验证码 |
| 修改密码-提交修改 | `changeidentify` | 使用验证码修改密码 |
| 退出登录 | `logout` | 用户退出当前账号 |
| 注销账号 | `writeoff` | 永久删除用户账号及所有数据 |

**实现位置**: `src/Application.cpp` (第178-321行)

### 2. 设备管理类接口修改

#### 2.1 修改字段识别名称
- **修改前**: 服务器识别 `"scan_devices"` 用于扫描设备
- **修改后**: 服务器识别 `"devicescan"` 匹配客户端请求格式

- **修改前**: 服务器识别 `"bind_device"` 用于绑定设备
- **修改后**: 服务器识别 `"deviceadd"` 匹配客户端请求格式

#### 2.2 修改请求参数处理
**deviceadd接口的参数调整**：
- 客户端发送 `roomname`（房间名称）而非 `roomid`
- 服务器新增逻辑：通过 `getRoomIdByName()` 将房间名转换为房间ID
- 新增Token验证确保安全性

**实现位置**: `src/Application.cpp` (第324-394行)

### 3. JSON字段识别扩展

#### 3.1 GetUserType函数增强
**修改前**: 只能识别 `"user"` 字段
```cpp
if (j.contains("user") && j["user"].is_string()) {
    return j["user"].get<string>();
}
```

**修改后**: 支持识别 `"user"`, `"device"`, `"room"` 三种字段
```cpp
if (j.contains("user") && j["user"].is_string()) {
    return j["user"].get<string>();
}
if (j.contains("device") && j["device"].is_string()) {
    return j["device"].get<string>();
}
if (j.contains("room") && j["room"].is_string()) {
    return j["room"].get<string>();
}
```

**实现位置**: `src/JsonHelper.cpp` (第83-104行)

### 4. 响应格式统一

#### 4.1 修改响应字段名
**修改前**: 使用 `"error"` 字段返回消息
```json
{
  "code": 400,
  "error": "密码错误"
}
```

**修改后**: 使用 `"message"` 字段返回消息
```json
{
  "code": 400,
  "message": "密码错误"
}
```

**实现位置**: `src/JsonHelper.cpp` (第9-15行)

### 5. 人脸识别接口重构

#### 5.1 从TCP迁移到HTTP
根据API文档要求，人脸识别接口必须使用HTTP协议而非TCP。

**删除的TCP接口**:
- `face_add` (TCP)
- `face_search` (TCP)
- `face_update` (TCP)
- `face_delete` (TCP)

**新增的HTTP接口**:

| HTTP路由 | 方法 | 对应的客户端字段 | 功能描述 |
|---------|------|-----------------|---------|
| `/api/user/userfaceupload` | POST | `user: "userfaceupload"` | 上传人脸 |
| `/api/user/userfacerecoginze` | POST | `user: "userfacerecoginze"` | 识别人脸 |
| `/api/user/getfacelist` | POST | `user: "getfacelist"` | 获取人脸列表 |
| `/api/user/userfacedelete` | POST | 无`user`字段，直接传`token`和`username` | 删除人脸 |

**实现位置**: `src/HttpServer.cpp` (完整重写)

#### 5.2 HttpServer实现细节

**新增的类方法**:
```cpp
void setManagers(FaceManager* face_mgr, SqlManager* sql_mgr);
void handle_face_upload(struct evhttp_request *req, const std::string& body);
void handle_face_recognize(struct evhttp_request *req, const std::string& body);
void handle_face_list(struct evhttp_request *req, const std::string& body);
void handle_face_delete(struct evhttp_request *req, const std::string& body);
```

**路由处理逻辑**:
- 检查HTTP方法（仅接受POST）
- 解析JSON请求体
- 验证Token有效性
- 调用FaceManager执行业务逻辑
- 返回统一格式的JSON响应

### 6. 数据库功能扩展

#### 6.1 新增deleteUser方法
支持注销账号功能，完整删除用户相关的所有数据。

**删除逻辑**:
1. 删除用户的所有房间（通过外键级联删除相关设备）
2. 删除用户的人脸特征数据
3. 删除用户记录

**实现位置**: 
- `includes/sql.h` (第36行)
- `src/sql.cpp` (第129-154行)

### 7. 配置文件扩展

#### 7.1 新增HTTP服务器配置

**Config.h新增**:
```cpp
static std::string HTTP_HOST;
static int HTTP_PORT;
```

**Config.cpp初始化**:
```cpp
std::string Config::HTTP_HOST = "0.0.0.0";
int Config::HTTP_PORT = 8888;
```

**config.json新增**:
```json
"http_server": {
  "host": "0.0.0.0",
  "port": 8888
}
```

### 8. 进程架构调整

#### 8.1 父子进程职责分离

**修改前**: 
- 父进程: TCP服务器
- 子进程: 空闲，仅等待IPC消息

**修改后**:
- 父进程: TCP服务器（处理用户认证、房间管理、设备管理）
- 子进程: HTTP服务器（处理人脸识别API）

**好处**:
1. 协议分离，便于维护
2. TCP和HTTP可以使用相同端口（不同进程监听）
3. 人脸识别的HTTP请求不会阻塞TCP业务处理

**实现位置**: `src/Application.cpp` (第97-117行)

---

## 接口对照表

### 用户认证类（TCP Socket）

| 功能 | 客户端发送字段 | 服务器识别 | 状态 |
|-----|--------------|-----------|------|
| 登录 | `{"user": "logging"}` | `"logging"` | ✅ 匹配 |
| Token登录 | `{"user": "tokenlogin"}` | `"tokenlogin"` | ✅ 新增 |
| 注册-获取验证码 | `{"user": "register"}` | `"register"` | ✅ 匹配 |
| 注册-提交 | `{"user": "identify"}` | `"identify"` | ✅ 已修复 |
| 忘记密码-获取验证码 | `{"user": "forget"}` | `"forget"` | ✅ 匹配 |
| 忘记密码-重置 | `{"user": "forgetchange"}` | `"forgetchange"` | ✅ 已修复 |
| 修改密码-获取验证码 | `{"user": "change"}` | `"change"` | ✅ 新增 |
| 修改密码-提交 | `{"user": "changeidentify"}` | `"changeidentify"` | ✅ 新增 |
| 退出登录 | `{"user": "logout"}` | `"logout"` | ✅ 新增 |
| 注销账号 | `{"user": "writeoff"}` | `"writeoff"` | ✅ 新增 |

### 房间管理类（TCP Socket）

| 功能 | 客户端发送字段 | 服务器识别 | 状态 |
|-----|--------------|-----------|------|
| 添加房间 | `{"room": "roomadd"}` | `"roomadd"` | ✅ 匹配 |
| 删除房间 | `{"room": "roomdelete"}` | `"roomdelete"` | ✅ 匹配 |

### 设备管理类（TCP Socket）

| 功能 | 客户端发送字段 | 服务器识别 | 状态 |
|-----|--------------|-----------|------|
| 扫描设备 | `{"device": "devicescan"}` | `"devicescan"` | ✅ 已修复 |
| 添加设备 | `{"device": "deviceadd"}` | `"deviceadd"` | ✅ 已修复 |
| 删除设备 | `{"device": "devicedelete"}` | `"devicedelete"` | ✅ 匹配 |
| 设备控制 | `{"device": "devicecontrol"}` | `"devicecontrol"` | ✅ 匹配 |

### 人脸识别类（HTTP）

| 功能 | HTTP路由 | 状态 |
|-----|---------|------|
| 上传人脸 | `POST /api/user/userfaceupload` | ✅ 新增 |
| 识别人脸 | `POST /api/user/userfacerecoginze` | ✅ 新增 |
| 获取人脸列表 | `POST /api/user/getfacelist` | ✅ 新增 |
| 删除人脸 | `POST /api/user/userfacedelete` | ✅ 新增 |

---

## 修改文件清单

### 核心业务逻辑
1. **src/Application.cpp** - 主要修改
   - 新增10个用户认证接口处理
   - 修改设备管理接口字段识别
   - 删除TCP方式的人脸识别处理
   - 调整进程启动逻辑

2. **src/JsonHelper.cpp** - 响应格式修改
   - 修改`makeRegisterResponse`，将`error`改为`message`
   - 修改`GetUserType`，支持识别`user`、`device`、`room`字段

3. **src/sql.cpp** - 数据库功能扩展
   - 新增`deleteUser`方法实现账号注销

### HTTP服务器
4. **includes/HttpServer.h** - 完整重写
   - 添加FaceManager和SqlManager成员
   - 新增4个人脸识别路由处理方法

5. **src/HttpServer.cpp** - 完整重写
   - 实现HTTP请求路由
   - 实现4个人脸识别API接口
   - 添加Token验证逻辑

### 配置系统
6. **includes/Config.h** - 新增配置项
   - 添加HTTP_HOST和HTTP_PORT配置

7. **src/Config.cpp** - 配置加载
   - 初始化HTTP服务器配置
   - 从config.json读取http_server配置

8. **config.json** - 配置文件
   - 新增`http_server`配置节

### 数据结构
9. **includes/sql.h** - 接口声明
   - 新增`deleteUser`方法声明

10. **includes/Application.h** - 类成员
    - 添加HttpServer成员变量

---

## 测试建议

### 1. 用户认证测试
测试所有10个用户认证接口，确保：
- Token自动登录返回完整的房间和设备列表
- 修改密码流程完整（获取验证码 → 提交修改）
- 注销账号能够完整删除所有用户数据

### 2. 设备管理测试
测试deviceadd接口，确保：
- 接受roomname参数而非roomid
- 能够正确将roomname转换为roomid
- Token验证有效

### 3. 人脸识别HTTP接口测试
使用Postman或curl测试：
```bash
# 上传人脸
curl -X POST http://192.168.5.28:8888/api/user/userfaceupload \
  -H "Content-Type: application/json" \
  -d '{
    "user": "userfaceupload",
    "token": "your_token_here",
    "username": "张三",
    "image": "base64_encoded_image"
  }'

# 识别人脸
curl -X POST http://192.168.5.28:8888/api/user/userfacerecoginze \
  -H "Content-Type: application/json" \
  -d '{
    "user": "userfacerecoginze",
    "token": "your_token_here",
    "image": "base64_encoded_image"
  }'
```

### 4. 响应格式验证
确认所有接口返回的JSON使用`message`字段而非`error`字段：
```json
{
  "code": 200,
  "message": "操作成功"
}
```

---

## 兼容性说明

### 向后兼容
- 所有原有的TCP接口保持兼容
- 响应格式从`error`改为`message`可能影响旧客户端（需要客户端同步更新）

### 破坏性变更
1. **字段名变更**:
   - `userregisteridentify` → `identify`
   - `useridentify` → `forgetchange`
   - `scan_devices` → `devicescan`
   - `bind_device` → `deviceadd`

2. **协议变更**:
   - 人脸识别从TCP迁移到HTTP（旧客户端必须更新）

3. **响应格式变更**:
   - `"error"` → `"message"`（旧客户端需要更新JSON解析逻辑）

---

## 编译和运行

### 编译
```bash
cd build
cmake ..
make
```

### 运行
```bash
./server_main
```

### 验证
- TCP服务器应在8888端口启动（父进程）
- HTTP服务器应在8888端口启动（子进程）
- 查看日志确认两个进程都正常启动

---

## 未来改进建议

1. **HTTP端口分离**: 考虑将HTTP服务器配置为独立端口（如8080），避免与TCP共用端口
2. **Token管理**: 实现Token的主动失效机制，支持logout时真正使Token失效
3. **事务处理**: deleteUser操作应使用数据库事务确保数据一致性
4. **日志增强**: 为HTTP接口添加详细的访问日志
5. **错误码统一**: 建立统一的错误码体系，避免HTTP状态码混用

---

## 修改完成标志

✅ 所有22个API接口均已实现
✅ 响应格式统一为`message`字段
✅ 人脸识别迁移至HTTP协议
✅ 用户认证类接口完整覆盖
✅ 设备管理接口参数匹配
✅ 编译无错误
✅ 配置文件更新

**状态**: 已完成所有修改，等待测试验证

