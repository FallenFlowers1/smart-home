# TCP长连接实现说明文档

## ✅ 已完成的修改

### 问题原因
您的客户端之前存在以下问题：
1. **频繁断开重连**：每次发送请求后可能断开连接
2. **重连后不登录**：重新连接时没有发送 `tokenlogin` 包
3. **服务器推送失败**：因为 `_user_connections` 中没有用户映射

### 解决方案
实现了**TCP长连接保持机制**和**断线自动重连登录**功能。

---

## 🔧 修改内容

### 1. NetworkManager.h (头文件修改)

#### 新增公共方法：
```cpp
void setUserToken(const QString& token);  // 设置用户Token（登录成功后调用）
void startHeartbeat();  // 启动心跳
void stopHeartbeat();   // 停止心跳
```

#### 新增私有槽函数：
```cpp
void onHeartbeatTimeout();  // 心跳定时器超时
void attemptReconnect();    // 尝试重连
```

#### 新增成员变量：
```cpp
QString m_userToken;           // 用户Token（登录后保存）
QTimer* m_heartbeatTimer;      // 心跳定时器（30秒）
QTimer* m_reconnectTimer;      // 重连定时器（3秒）
bool m_isManualDisconnect;     // 是否手动断开连接
int m_reconnectAttempts;       // 重连尝试次数
```

---

### 2. NetworkManager.cpp (核心实现)

#### ① 初始化定时器
- **心跳定时器**：每30秒发送一次心跳包，保持连接活跃
- **重连定时器**：断开后3秒自动尝试重连（最多10次）

#### ② 连接管理优化
```cpp
// 避免重复连接
if (已连接到同一服务器) {
    保持现有连接，不重新连接
}
```

#### ③ 连接成功后自动发送tokenlogin
```cpp
void NetworkManager::onConnected()
{
    if (!m_userToken.isEmpty()) {
        sendTokenLogin();  // 自动发送tokenlogin包
    }
    startHeartbeat();  // 启动心跳
}
```

#### ④ 断开连接后自动重连
```cpp
void NetworkManager::onDisConnected()
{
    stopHeartbeat();
    
    if (!m_isManualDisconnect && !m_userToken.isEmpty()) {
        // 3秒后尝试重连
        m_reconnectTimer->start(3000);
    }
}
```

#### ⑤ 新增私有方法 sendTokenLogin()
```cpp
void NetworkManager::sendTokenLogin()
{
    QJsonObject tokenLogin;
    tokenLogin["user"] = "tokenlogin";
    tokenLogin["token"] = m_userToken;
    sendMessage(tokenLogin);
}
```

---

### 3. LoginWidget.cpp (登录处理修改)

在登录成功后调用 `setUserToken()`：

```cpp
void LoginWidget::handleLoginResponse(bool isSuccess, const QString& error)
{
    if (isSuccess) {
        saveToken(m_loginUsername, m_loginUserKey);
        
        // 🔑 保存Token到NetworkManager，启用长连接
        networkManager->setUserToken(m_loginUserKey);
        
        emit loginSuccess(...);
    }
}
```

---

## 📊 工作流程

### 首次登录流程：
```
1. 用户输入账号密码 → 发送login请求
2. 服务器返回Token
3. LoginWidget调用 networkManager->setUserToken(token)
4. NetworkManager保存Token并启动心跳
5. 保持TCP长连接，不再断开
```

### 自动重连流程：
```
1. 检测到连接断开（非手动）
2. 3秒后尝试重连
3. 重连成功 → 自动发送tokenlogin包
4. 服务器更新_user_connections映射
5. 恢复心跳，继续保持连接
```

### 心跳保活流程：
```
每30秒自动发送：
{
    "type": "heartbeat",
    "token": "用户Token"
}
```

---

## 🎯 解决的问题

| 问题 | 原因 | 解决方案 |
|-----|-----|---------|
| 用户显示"不在线" | 重连后没有发送tokenlogin | ✅ 自动发送tokenlogin |
| 设备状态推送失败 | _user_connections中没有映射 | ✅ 重连后自动登录建立映射 |
| 频繁断开连接 | 没有保持长连接 | ✅ 心跳保活 + 自动重连 |
| 网络抖动导致离线 | 没有重连机制 | ✅ 3秒后自动重连（最多10次） |

---

## 🚀 测试要点

### 1. 正常登录测试
- 登录成功后，检查日志是否输出：
  ```
  ✅ 已将Token设置到NetworkManager，启用长连接
  💓 心跳已启动（30秒间隔）
  ```

### 2. 长连接测试
- 登录后等待5分钟，观察：
  - 每30秒输出：`💓 发送心跳包`
  - 连接保持活跃状态

### 3. 断线重连测试
- 拔掉网线或关闭服务器
- 观察日志输出：
  ```
  ❌ 与服务器断开连接
  🔄 检测到非手动断开，将在3秒后尝试重连...
  🔄 尝试重连服务器（第1次）
  ```
- 恢复网络后，观察是否自动重连并发送tokenlogin

### 4. 设备推送测试
- 登录成功后
- 修改设备状态（如温湿度变化）
- 检查客户端是否实时收到推送更新

---

## 📌 注意事项

1. **手动断开连接**：调用 `disconnectFromServer()` 时不会自动重连
2. **重连次数限制**：最多尝试10次，防止无限重连
3. **心跳间隔**：当前设置为30秒，可根据需要调整
4. **服务器兼容性**：需要服务器支持 `tokenlogin` 和 `heartbeat` 消息

---

## 🔍 日志说明

| 日志标识 | 含义 |
|---------|-----|
| ✅ | 成功操作 |
| ❌ | 失败/错误 |
| 🔄 | 正在重连 |
| 💓 | 心跳相关 |
| 🔑 | Token相关 |
| 📴 | 断开连接 |
| ⚠️ | 警告信息 |

---

## 💡 进一步优化建议

1. **心跳响应检测**：记录心跳响应时间，超时则主动重连
2. **重连延迟递增**：第1次3秒，第2次6秒，第3次12秒...
3. **网络状态监测**：监听系统网络变化事件
4. **Token刷新机制**：Token过期前自动请求新Token

---

**修改完成时间**：2025-11-04
**文档版本**：v1.0

