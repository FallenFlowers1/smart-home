# 智能家居系统 API 接口文档

> **项目名称**：SmartHomeClient  
> **服务器地址**：192.168.5.28:8888  
> **通信协议**：TCP Socket（部分功能使用HTTP）  
> **文档版本**：v1.0  
> **更新日期**：2025-11-03

---

## 目录

- [1. 概述](#1-概述)
- [2. 数据传输协议](#2-数据传输协议)
- [3. 用户认证类接口](#3-用户认证类接口)
- [4. 房间管理类接口](#4-房间管理类接口)
- [5. 设备管理类接口](#5-设备管理类接口)
- [6. 人脸识别类接口](#6-人脸识别类接口)
- [7. 服务器主动推送](#7-服务器主动推送)
- [8. 统一响应格式](#8-统一响应格式)
- [9. 错误码说明](#9-错误码说明)

---

## 1. 概述

本文档描述了智能家居系统客户端与服务器之间的所有通信接口，包括用户认证、房间管理、设备管理、人脸识别等功能模块。

### 1.1 接口统计

| 类别 | 接口数量 | 说明 |
|------|---------|------|
| 用户认证 | 10个 | 登录、注册、修改密码、退出登录等 |
| 房间管理 | 2个 | 添加房间、删除房间 |
| 设备管理 | 5个 | 添加设备、删除设备、扫描设备、设备控制 |
| 人脸识别 | 4个 | 上传人脸、识别人脸、查询列表、删除人脸 |
| 服务器推送 | 1个 | 设备状态实时更新 |
| **总计** | **22个** | - |

---

## 2. 数据传输协议

### 2.1 TCP Socket 协议（默认）

大部分接口使用TCP Socket通信，数据包格式如下：

```
┌──────────┬────────────────┬─────────────────┐
│  包头    │   数据长度     │   JSON数据      │
│ (1字节)  │   (4字节)      │   (N字节)       │
└──────────┴────────────────┴─────────────────┘
```

- **包头（客户端发送）**：`0xAA`
- **包头（服务器响应）**：`0xBB`
- **数据长度**：大端模式（Big-Endian），4字节，表示JSON数据的字节长度
- **JSON数据**：UTF-8编码的JSON字符串

**示例（十六进制）**：
```
AA 00 00 00 3C {"user":"logging","username":"test@163.com","password":"MTIzNDU2"}
```

### 2.2 HTTP 协议（人脸识别模块）

人脸识别相关接口使用HTTP协议：
- **基础URL**：`http://192.168.5.28:8888/api/user/`
- **请求方法**：POST
- **Content-Type**：`application/json`

---

## 3. 用户认证类接口

### 3.1 用户登录

**功能描述**：使用邮箱和密码登录系统

**请求参数**：
```json
{
  "type": "0xAA",
  "user": "logging",
  "username": "15572859422@163.com",
  "password": "MTIzNDU2"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| type | String | 是 | 固定值 "0xAA" |
| user | String | 是 | 固定值 "logging" |
| username | String | 是 | 用户邮箱 |
| password | String | 是 | Base64编码的密码 |

**响应示例**：
```json
{
  "code": 200,
  "message": "登录成功",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "rooms": [
    {
      "roomname": "卧室",
      "type": "bedroom",
      "devices": [
        {
          "deviceid": "bedroom_light_1",
          "devicename": "卧室灯光",
          "type": "LIGHT",
          "online": 1,
          "status": 1
        }
      ]
    }
  ]
}
```

---

### 3.2 Token自动登录

**功能描述**：使用保存的Token实现免密登录

**请求参数**：
```json
{
  "user": "tokenlogin",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9..."
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "tokenlogin" |
| token | String | 是 | 用户的身份令牌 |

**响应示例**：同登录接口

---

### 3.3 注册 - 获取验证码

**功能描述**：注册新账号时，发送验证码到邮箱

**请求参数**：
```json
{
  "user": "register",
  "username": "15572859422@163.com",
  "password": "123456"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "register" |
| username | String | 是 | 用户邮箱 |
| password | String | 是 | 明文密码（仅用于发送验证码） |

**响应示例**：
```json
{
  "code": 200,
  "message": "验证码已发送至您的邮箱"
}
```

---

### 3.4 注册 - 提交注册

**功能描述**：使用验证码完成账号注册

**请求参数**：
```json
{
  "user": "identify",
  "username": "15572859422@163.com",
  "password": "MTIzNDU2",
  "identify": "155011"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "identify" |
| username | String | 是 | 用户邮箱 |
| password | String | 是 | Base64编码的密码 |
| identify | String | 是 | 邮箱验证码 |

**响应示例**：
```json
{
  "code": 200,
  "message": "注册成功"
}
```

---

### 3.5 忘记密码 - 获取验证码

**功能描述**：忘记密码时，发送验证码到邮箱

**请求参数**：
```json
{
  "user": "forget",
  "username": "15572859422@163.com"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "forget" |
| username | String | 是 | 用户邮箱 |

**响应示例**：
```json
{
  "code": 200,
  "message": "验证码已发送至您的邮箱"
}
```

---

### 3.6 忘记密码 - 重置密码

**功能描述**：使用验证码重置密码

**请求参数**：
```json
{
  "user": "forgetchange",
  "username": "15572859422@163.com",
  "newpassword": "MTIzNDU2",
  "identify": "155011"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "forgetchange" |
| username | String | 是 | 用户邮箱 |
| newpassword | String | 是 | Base64编码的新密码（注意：字段名是 newpassword） |
| identify | String | 是 | 邮箱验证码 |

**响应示例**：
```json
{
  "code": 200,
  "message": "密码重置成功"
}
```

---

### 3.7 修改密码 - 获取验证码

**功能描述**：已登录用户修改密码时，发送验证码到邮箱

**请求参数**：
```json
{
  "user": "change",
  "username": "15572859422@163.com"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "change" |
| username | String | 是 | 用户邮箱 |

**响应示例**：
```json
{
  "code": 200,
  "message": "验证码已发送至您的邮箱"
}
```

---

### 3.8 修改密码 - 提交修改

**功能描述**：使用验证码修改密码

**请求参数**：
```json
{
  "user": "changeidentify",
  "username": "15572859422@163.com",
  "newpassword": "MTIzNDU2",
  "identify": "155011"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "changeidentify" |
| username | String | 是 | 用户邮箱 |
| newpassword | String | 是 | Base64编码的新密码（注意：字段名是 newpassword） |
| identify | String | 是 | 邮箱验证码 |

**响应示例**：
```json
{
  "code": 200,
  "message": "密码修改成功"
}
```

---

### 3.9 退出登录

**功能描述**：用户退出当前账号

**请求参数**：
```json
{
  "user": "logout",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9..."
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "logout" |
| token | String | 是 | 用户的身份令牌 |

**响应示例**：
```json
{
  "code": 200,
  "message": "退出登录成功"
}
```

---

### 3.10 注销账号

**功能描述**：永久删除用户账号及所有数据（不可恢复）

**请求参数**：
```json
{
  "user": "writeoff",
  "username": "15572859422@163.com",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "password": "MTIzNDU2"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "writeoff" |
| username | String | 是 | 用户邮箱 |
| token | String | 是 | 用户的身份令牌 |
| password | String | 是 | Base64编码的当前密码（用于身份验证） |

**响应示例**：
```json
{
  "code": 200,
  "message": "账号注销成功"
}
```

---

## 4. 房间管理类接口

### 4.1 添加房间

**功能描述**：在用户的智能家居系统中添加新房间

**请求参数**：
```json
{
  "room": "roomadd",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "roomname": "卧室",
  "type": "bedroom"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| room | String | 是 | 固定值 "roomadd" |
| token | String | 是 | 用户的身份令牌 |
| roomname | String | 是 | 房间名称 |
| type | String | 是 | 房间类型（bedroom/kitchen/bathroom/living等） |

**响应示例**：
```json
{
  "code": 200,
  "message": "房间添加成功"
}
```

---

### 4.2 删除房间

**功能描述**：删除指定房间及其下所有设备

**请求参数**：
```json
{
  "room": "roomdelete",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "roomname": "卧室"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| room | String | 是 | 固定值 "roomdelete" |
| token | String | 是 | 用户的身份令牌 |
| roomname | String | 是 | 要删除的房间名称 |

**响应示例**：
```json
{
  "code": 200,
  "message": "房间删除成功"
}
```

---

## 5. 设备管理类接口

### 5.1 添加设备（绑定设备）

**功能描述**：将设备添加到指定房间并绑定到用户账号

**请求参数**：
```json
{
  "device": "deviceadd",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "roomname": "卧室",
  "deviceid": "bedroom_light_1",
  "devicename": "卧室灯光",
  "type": "LIGHT"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| device | String | 是 | 固定值 "deviceadd" |
| token | String | 是 | 用户的身份令牌 |
| roomname | String | 是 | 房间名称 |
| deviceid | String | 是 | 设备唯一ID |
| devicename | String | 是 | 设备显示名称 |
| type | String | 是 | 设备类型（见下表） |

**设备类型（type）**：

| 类型值 | 说明 | 中文名称 |
|--------|------|---------|
| LIGHT | 智能灯泡 | 灯 |
| FAN | 智能风扇 | 风扇 |
| CAMERA | 摄像头 | 摄像头 |
| AIR_CONDITIONER | 空调 | 空调 |
| TEMP_HUMIDITY | 温湿度传感器 | 温湿度传感器 |

**响应示例**：
```json
{
  "code": 200,
  "message": "设备添加成功"
}
```

---

### 5.2 删除设备

**功能描述**：删除指定设备，解除绑定关系

**请求参数**：
```json
{
  "device": "devicedelete",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "deviceid": "bedroom_light_1"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| device | String | 是 | 固定值 "devicedelete" |
| token | String | 是 | 用户的身份令牌 |
| deviceid | String | 是 | 要删除的设备ID |

**响应示例**：
```json
{
  "code": 200,
  "message": "设备删除成功"
}
```

---

### 5.3 扫描设备

**功能描述**：扫描局域网中未绑定的智能设备

**请求参数**：
```json
{
  "device": "devicescan",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9..."
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| device | String | 是 | 固定值 "devicescan" |
| token | String | 是 | 用户的身份令牌 |

**响应示例**：
```json
{
  "code": 200,
  "message": "扫描完成",
  "data": [
    {
      "deviceid": "smart_light_001",
      "devicename": "智能灯泡",
      "type": "LIGHT",
      "online": 1,
      "status": 1
    },
    {
      "deviceid": "smart_fan_002",
      "devicename": "智能风扇",
      "type": "FAN",
      "online": 1,
      "status": 1
    }
  ]
}
```

---

### 5.4 设备开关控制

**功能描述**：控制设备的开关状态

**请求参数**：
```json
{
  "device": "devicecontrol",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "deviceid": "bedroom_light_1",
  "command": "turn_on",
  "value1": "0",
  "value2": "0"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| device | String | 是 | 固定值 "devicecontrol" |
| token | String | 是 | 用户的身份令牌 |
| deviceid | String | 是 | 设备ID |
| command | String | 是 | 控制命令：`turn_on`（开启）/ `turn_off`（关闭） |
| value1 | String | 是 | 预留字段，普通开关控制填 "0" |
| value2 | String | 是 | 预留字段，普通开关控制填 "0" |

**响应示例**：
```json
{
  "code": 200,
  "message": "设备开启成功",
  "deviceid": "bedroom_light_1"
}
```

---

### 5.5 风扇速度控制

**功能描述**：控制风扇的转速档位（0-3档）

**请求参数**：
```json
{
  "device": "devicecontrol",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "deviceid": "bedroom_fan_1",
  "command": "setvalue",
  "value1": 2,
  "value2": "0"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| device | String | 是 | 固定值 "devicecontrol" |
| token | String | 是 | 用户的身份令牌 |
| deviceid | String | 是 | 风扇设备ID |
| command | String | 是 | 固定值 "setvalue" |
| value1 | Integer | 是 | 风扇速度档位：0（关闭）、1（低速）、2（中速）、3（高速） |
| value2 | String | 是 | 预留字段，填 "0" |

**响应示例**：
```json
{
  "code": 200,
  "message": "风扇速度设置成功",
  "deviceid": "bedroom_fan_1"
}
```

---

## 6. 人脸识别类接口

> **注意**：人脸识别相关接口使用HTTP协议，而非TCP Socket

### 6.1 上传人脸

**功能描述**：上传用户人脸图片到人脸库

**请求方式**：POST  
**请求URL**：`http://192.168.5.28:8888/api/user/userfaceupload`  
**Content-Type**：`application/json`

**请求参数**：
```json
{
  "user": "userfaceupload",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "username": "张三",
  "image": "/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAgGBgcGBQgHBwcJCQgKDBQ..."
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "userfaceupload" |
| token | String | 是 | 用户的身份令牌 |
| username | String | 是 | 人脸标识名称（如姓名） |
| image | String | 是 | Base64编码的JPEG图片数据 |

**响应示例**：
```json
{
  "code": 200,
  "message": "人脸上传成功"
}
```

---

### 6.2 识别人脸

**功能描述**：识别人脸图片，返回匹配的用户名

**请求方式**：POST  
**请求URL**：`http://192.168.5.28:8888/api/user/userfacerecognize`  
**Content-Type**：`application/json`

**请求参数**：
```json
{
  "user": "userfacerecoginze",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "image": "/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAgGBgcGBQgHBwcJCQgKDBQ..."
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "userfacerecoginze" |
| token | String | 是 | 用户的身份令牌 |
| image | String | 是 | Base64编码的JPEG图片数据 |

**响应示例**：
```json
{
  "code": 200,
  "message": "识别成功",
  "username": "张三"
}
```

---

### 6.3 获取人脸列表

**功能描述**：查询当前用户的所有已注册人脸

**请求方式**：POST  
**请求URL**：`http://192.168.5.28:8888/api/user/getfacelist`  
**Content-Type**：`application/json`

**请求参数**：
```json
{
  "user": "getfacelist",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9..."
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| user | String | 是 | 固定值 "getfacelist" |
| token | String | 是 | 用户的身份令牌 |

**响应示例**：
```json
{
  "code": 200,
  "message": "查询成功",
  "data": ["张三", "李四", "王五"]
}
```

---

### 6.4 删除人脸

**功能描述**：从人脸库中删除指定用户的人脸数据

**请求方式**：POST  
**请求URL**：`http://192.168.5.28:8888/api/user/userfacedelete`  
**Content-Type**：`application/json`

**请求参数**：
```json
{
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "username": "张三"
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| token | String | 是 | 用户的身份令牌 |
| username | String | 是 | 要删除的人脸标识名称 |

**响应示例**：
```json
{
  "code": 200,
  "message": "人脸删除成功"
}
```

---

## 7. 服务器主动推送

### 7.1 设备状态更新推送

**功能描述**：服务器主动推送设备状态变化（如温湿度更新、设备上下线等）

**推送格式**：
```json
{
  "msg_type": "device_status",
  "deviceid": "bedroom_temp_hum_1",
  "devicename": "卧室温湿度传感器",
  "type": "temp_humidity",
  "value1": 22.5,
  "value2": 55.0,
  "power": 1,
  "online": 1
}
```

| 字段 | 类型 | 说明 |
|------|------|------|
| msg_type | String | 固定值 "device_status"，用于识别推送类型 |
| deviceid | String | 设备ID |
| devicename | String | 设备名称 |
| type | String | 设备类型 |
| value1 | Number | 温度值（°C）或其他传感器数据 |
| value2 | Number | 湿度值（%）或其他传感器数据 |
| power | Integer | 设备开关状态：1=开启，0=关闭 |
| online | Integer | 设备在线状态：1=在线，0=离线 |

**客户端处理**：
- 无需响应确认
- 根据 `msg_type` 字段判断推送类型
- 更新本地设备状态并刷新UI

---

## 8. 统一响应格式

所有接口的响应均遵循以下JSON格式：

### 8.1 成功响应

```json
{
  "code": 200,
  "message": "操作成功",
  "token": "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...",
  "rooms": [...],
  "data": [...],
  "deviceid": "bedroom_light_1"
}
```

| 字段 | 类型 | 说明 |
|------|------|------|
| code | Integer | 响应状态码，200表示成功 |
| message | String | 操作结果描述 |
| token | String | 新的身份令牌（登录成功时返回，可选） |
| rooms | Array | 房间和设备数据（登录时返回，可选） |
| data | Array | 其他数据（如扫描到的设备列表，可选） |
| deviceid | String | 相关设备ID（可选） |

### 8.2 失败响应

```json
{
  "code": 400,
  "message": "密码错误"
}
```

| 字段 | 类型 | 说明 |
|------|------|------|
| code | Integer | 错误码（非200） |
| message | String | 错误描述 |

---

## 9. 错误码说明

| 错误码 | 说明 | 常见原因 |
|--------|------|---------|
| 200 | 成功 | 请求处理成功 |
| 400 | 请求参数错误 | 缺少必填字段或字段格式错误 |
| 401 | 未授权 | Token无效或已过期 |
| 403 | 禁止访问 | 权限不足 |
| 404 | 资源不存在 | 设备ID或房间名不存在 |
| 409 | 冲突 | 资源已存在（如房间名重复） |
| 500 | 服务器内部错误 | 服务器异常 |

---

## 附录

### A. Base64编码说明

密码字段需要使用Base64编码，示例：

**原始密码**：`123456`  
**Base64编码后**：`MTIzNDU2`

**C++ Qt编码示例**：
```cpp
QString password = "123456";
QByteArray byteArray = password.toUtf8();
QString base64Password = byteArray.toBase64();
// 结果: "MTIzNDU2"
```

### B. 数据包十六进制示例

**发送登录请求**：
```
包头: AA
长度: 00 00 00 5C (92字节)
JSON: {"user":"logging","username":"test@163.com","password":"MTIzNDU2"}
```

**接收登录响应**：
```
包头: BB
长度: 00 00 01 23 (291字节)
JSON: {"code":200,"message":"登录成功","token":"eyJhbGc...","rooms":[...]}
```

---

## 更新日志

| 版本 | 日期 | 说明 |
|------|------|------|
| v1.0 | 2025-11-03 | 初始版本，包含所有22个接口文档 |

---

**文档结束**

