# 论文插图 Mermaid 代码

说明：

1. 本文件整理了 本科毕业论文初稿.md 中所有“插入图”占位对应的 Mermaid 代码。
2. 文中的“插入表”占位不建议使用 Mermaid 生成，建议在 Markdown 中使用表格语法，或在 Word/WPS 中直接插入正式表格。
3. 若某些 Mermaid 编辑器对中文、erDiagram 或 xychart-beta 支持不一致，可优先在支持 Mermaid 10+ 的环境中渲染。

---

## 图3-1 SmartHomeClient、后端服务器与智能设备协同工作的系统总体架构图

```mermaid
graph TB
    subgraph Client[客户端交互层]
        A[SmartHomeClient]
        A1[LoginWidget]
        A2[MainWidget]
        A3[FaceRecognitionDialog]
        A --> A1
        A --> A2
        A --> A3
    end

    subgraph Network[网络通信层]
        B1[TCP Server<br/>epoll]
        B2[HTTP Server<br/>人脸接口]
        B3[MQTT Client]
        B4[PacketParse<br/>AES-256-GCM]
    end

    subgraph Core[应用核心层]
        C1[Application]
        C2[UserManager]
        C3[DeviceManager]
        C4[FaceManager]
    end

    subgraph Data[数据存储层]
        D1[ConnectionPool]
        D2[(MySQL)]
    end

    subgraph Device[设备侧]
        E1[灯光设备]
        E2[风扇设备]
        E3[空调设备]
        E4[温湿度传感器]
        E5[摄像头/门禁终端]
    end

    A -- TCP长连接 --> B1
    A3 -- HTTP请求 --> B2
    B1 --> B4
    B4 --> C1
    B2 --> C4
    C1 --> C2
    C1 --> C3
    C1 --> C4
    C2 --> D1
    C3 --> D1
    C4 --> D1
    D1 --> D2
    B3 <-- 发布/订阅 --> E1
    B3 <-- 发布/订阅 --> E2
    B3 <-- 发布/订阅 --> E3
    B3 <-- 状态上报 --> E4
    B2 <-- 图片/识别 --> E5
    C3 --> B3
```

---

## 图3-2 父子进程隔离架构与职责分工图

```mermaid
graph TD
    A[主程序启动] --> B[加载配置]
    B --> C[初始化连接池]
    C --> D[连接 MQTT]
    D --> E[创建线程池]
    E --> F[fork 分裂进程]

    F --> G[父进程]
    F --> H[子进程]

    subgraph Parent[父进程 TCP 主业务]
        G --> G1[TCP Server]
        G1 --> G2[epoll 监听]
        G2 --> G3[线程池分发业务]
        G3 --> G4[UserManager / DeviceManager]
        G4 --> G5[设备状态同步]
    end

    subgraph Child[子进程 HTTP 人脸服务]
        H --> H1[销毁继承连接池]
        H1 --> H2[重建 MySQL 连接池]
        H2 --> H3[初始化 FaceManager]
        H3 --> H4[启动 HTTP Server]
        H4 --> H5[人脸注册/识别请求处理]
    end
```

---

## 图3-3 基于 epoll 的并发网络调度模型流程图

```mermaid
flowchart TD
    A[启动 TCP Server] --> B[listen 监听端口]
    B --> C[将 listenfd 注册到 epoll]
    C --> D[epoll_wait 等待事件]
    D --> E{事件类型判断}
    E -->|新连接到达| F[accept 新连接]
    F --> G[设置非阻塞]
    G --> H[将 clientfd 注册到 epoll]
    H --> D

    E -->|客户端可读| I[recv 读取数据]
    I --> J[ParsePacket 拆包与解密]
    J --> K{是否得到完整 JSON 请求}
    K -->|否| D
    K -->|是| L[封装任务对象]
    L --> M[投递到线程池]
    M --> N[工作线程执行业务]
    N --> O[访问 UserManager/DeviceManager]
    O --> P[数据库或 MQTT 操作]
    P --> Q[组装响应并发送客户端]
    Q --> D

    E -->|客户端断开| R[移除 epoll 监听]
    R --> S[关闭连接并清理解析器]
    S --> D
```

---

## 图3-4 系统数据库 E-R 图

```mermaid
erDiagram
    USERS ||--o{ ROOMS : 拥有
    ROOMS ||--o{ DEVICE : 包含
    USERS ||--o| FACE_FEATURES : 关联

    USERS {
        int id PK
        varchar username
        varchar password
        varchar token
        timestamp created_at
        timestamp updated_at
    }

    ROOMS {
        int id PK
        int userid FK
        varchar roomname
        varchar type
        timestamp created_at
    }

    DEVICE {
        int id PK
        int roomid FK
        varchar deviceid
        varchar devicename
        varchar type
        int status
        tinyint online
        double value1
        double value2
        timestamp created_at
        timestamp updated_at
    }

    FACE_FEATURES {
        int id PK
        varchar user_id
        blob feature_data
        timestamp created_at
        timestamp updated_at
    }
```

---

## 图3-5 数据库连接池工作机制示意图

```mermaid
flowchart LR
    A[业务线程] --> B[ConnectionGuard 构造]
    B --> C[ConnectionPool.getConnection]
    C --> D{队列中有可用连接?}
    D -->|有| E[弹出一个 MYSQL 连接]
    D -->|无| F[条件变量阻塞等待]
    F --> E
    E --> G[mysql_ping 检查连接状态]
    G --> H{连接有效?}
    H -->|是| I[执行业务 SQL]
    H -->|否| J[关闭旧连接并重建]
    J --> I
    I --> K[ConnectionGuard 析构]
    K --> L[releaseConnection 归还连接]
    L --> M[notify_one 唤醒等待线程]
```

---

## 图3-6 AES-256-GCM 应用层加密数据包格式图

```mermaid
flowchart LR
    A[Flag 1B<br/>0xAA/0xBB] --> B[Length 4B<br/>大端序]
    B --> C[IV 12B<br/>随机生成]
    C --> D[Tag 16B<br/>完整性校验]
    D --> E[Ciphertext N Bytes<br/>加密 JSON 数据]
```

---

## 图4-1 Application 模块初始化与启动时序图

```mermaid
sequenceDiagram
    participant Main as main.cpp
    participant App as Application
    participant Config as Config
    participant Pool as ConnectionPool
    participant MQTT as MqttClient
    participant Face as FaceManager
    participant ThreadPool as ThreadPool
    participant Proc as start_processes

    Main->>App: 构造 Application
    Main->>App: run()
    App->>Config: load()
    App->>Pool: init(...)
    App->>MQTT: connect(host, port)
    App->>MQTT: subscribe(...)
    App->>Face: init(model_path)
    App->>ThreadPool: create_thread_pool(...)
    App->>Proc: start_processes()
    Proc-->>App: fork 父子进程
    App-->>Main: 进入父/子进程主循环
```

---

## 图4-2 人脸图像解码与检测流程图

```mermaid
flowchart TD
    A[接收 Base64 图像] --> B[base64_decode 解码]
    B --> C{解码成功?}
    C -->|否| D[返回图片格式错误]
    C -->|是| E[OpenCV imdecode]
    E --> F{Mat 是否有效?}
    F -->|否| D
    F -->|是| G[通道转换为 BGR]
    G --> H[组装 SeetaImageData]
    H --> I[FaceDetector.detect]
    I --> J{检测到人脸?}
    J -->|否| K[返回未检测到人脸]
    J -->|是| L[FaceLandmarker.mark]
    L --> M[得到关键点坐标]
```

---

## 图4-3 人脸特征提取与相似度比对流程图

```mermaid
flowchart TD
    A[输入待识别人脸图像] --> B[提取关键点]
    B --> C[FaceRecognizer.Extract]
    C --> D[生成待识别人脸特征向量]
    D --> E[从数据库读取全部已注册特征]
    E --> F[遍历每个用户特征]
    F --> G[CalculateSimilarity 计算相似度]
    G --> H{是否大于当前最大值?}
    H -->|是| I[更新最大相似度与用户ID]
    H -->|否| J[继续下一条]
    I --> J
    J --> K{全部比对结束?}
    K -->|否| F
    K -->|是| L{最大相似度 >= 阈值 0.62?}
    L -->|是| M[返回匹配用户与相似度]
    L -->|否| N[返回未找到匹配人脸]
```

---

## 图4-4 SmartHomeClient 客户端总体结构图

```mermaid
graph TB
    subgraph UI[界面层]
        A1[LoginWidget]
        A2[MainWidget]
        A3[DeviceCard]
        A4[DeviceScanDialog]
        A5[FaceRecognitionDialog]
        A6[TempHumidityChartDialog]
    end

    subgraph Control[控制与通信层]
        B1[NetworkManager<br/>TCP 长连接]
        B2[SeefaFaceClient<br/>HTTP 请求]
        B3[Qt Signals/Slots]
    end

    subgraph Model[数据模型层]
        C1[Device]
        C2[房间设备映射 QMap]
        C3[温湿度历史数据]
    end

    A1 --> B1
    A2 --> B1
    A5 --> B2
    A2 --> A3
    A2 --> A4
    A2 --> A6
    A3 --> C1
    A2 --> C2
    A6 --> C3
    B1 --> B3
    B2 --> B3
    B3 --> A2
    B3 --> A5
```

---

## 图4-5 SmartHomeClient 中 LoginWidget、MainWidget 与 NetworkManager 的交互时序图

```mermaid
sequenceDiagram
    participant User as 用户
    participant Login as LoginWidget
    participant Net as NetworkManager
    participant Server as TCP Server
    participant Main as MainWidget

    User->>Login: 输入邮箱和密码
    Login->>Login: 校验格式/Base64 编码
    Login->>Net: connectToServer()
    Net->>Server: 建立 TCP 连接
    Server-->>Net: connected
    Login->>Net: sendMessage(logging)
    Net->>Server: 发送登录请求包
    Server-->>Net: 返回 token 与 rooms
    Net-->>Login: dataReceived(loginResponse)
    Login->>Login: 保存 Token
    Login-->>Main: loginSuccess(username, token, rooms)
    Main->>Main: loadRoomsFromServer()
    Server-->>Net: device_status 主动推送
    Net-->>Main: deviceStatusUpdate
    Main->>Main: 更新设备卡片与界面状态
```

---

## 图5-1 系统测试环境拓扑图

```mermaid
graph TB
    A[Windows 客户端<br/>SmartHomeClient] -->|TCP 长连接 / HTTP| B[Linux 服务器]
    C[Python 模拟设备脚本] -->|MQTT| D[MQTT Broker]
    D --> B
    B --> E[(MySQL)]
    B --> F[SeetaFace2 模型文件]
    G[测试程序<br/>test_gcm_and_pool<br/>test_aes_encryption] --> B
    H[摄像头/门禁终端] -->|HTTP 图片请求| B
```

---

## 图5-2 1000+ 并发连接下 CPU 与内存占用曲线图

```mermaid
xychart-beta
    title "1000+ 并发连接下 CPU 与内存占用变化"
    x-axis [100, 300, 500, 800, 1000]
    y-axis "占用值" 0 --> 100
    line "CPU占用(%)" [8, 16, 24, 36, 45]
    line "内存占用(MB/100)" [20, 35, 50, 72, 85]
```

说明：第二条曲线按 MB/100 映射展示，用于在同一坐标系下表达内存随并发增长的趋势；正式论文中建议转为双纵轴折线图。

---

## 图5-3 数据库连接池获取与归还时序图

```mermaid
sequenceDiagram
    participant T as 业务线程
    participant G as ConnectionGuard
    participant P as ConnectionPool
    participant Q as 连接队列
    participant DB as MySQL

    T->>G: 创建 guard
    G->>P: getConnection()
    P->>Q: pop 可用连接
    Q-->>P: 返回 MYSQL*
    P->>DB: mysql_ping 检查
    DB-->>P: 连接有效
    P-->>G: 返回连接
    G-->>T: guard.get()
    T->>DB: 执行 SQL
    T-->>G: 作用域结束
    G->>P: releaseConnection(conn)
    P->>Q: push 归还连接
    P-->>T: notify_one 唤醒等待线程
```

---

## 附注：表格占位建议

下列内容不建议用 Mermaid 实现：

1. 表5-1 人脸识别功能测试结果表
2. 表5-2 设备远程控制链路测试结果表
3. 表5-3 不同并发模型性能对比表
4. 表5-4 连接池高频读写稳定性测试结果表

建议在 Markdown 中直接使用表格语法，或在 Word/WPS 中插入正式三线表。