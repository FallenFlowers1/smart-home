# 使用说明 - 针对 hyt 数据库

## 📋 命令详解

### 1. 启动MySQL服务

```bash
sudo systemctl start mysql
```

**命令拆解：**
- `sudo` = Super User DO（以管理员权限执行）
- `systemctl` = 系统控制工具（System Control）
- `start` = 启动
- `mysql` = MySQL服务名

**作用：** 启动MySQL数据库服务器，确保数据库可以使用

**其他相关命令：**
```bash
# 停止MySQL
sudo systemctl stop mysql

# 重启MySQL
sudo systemctl restart mysql

# 查看MySQL状态
sudo systemctl status mysql

# 设置开机自启动
sudo systemctl enable mysql
```

---

### 2. 执行SQL初始化脚本

```bash
sudo mysql -u root -p < database_setup_hyt.sql
```

**命令拆解：**
- `sudo` = 以管理员权限执行
- `mysql` = MySQL命令行客户端
- `-u root` = User（用户）为 root
  - `root` 是MySQL的超级管理员账号
- `-p` = Password（密码）
  - 会提示你输入MySQL的root密码
- `< database_setup_hyt.sql` = 输入重定向
  - `<` 符号表示"从文件读取"
  - 相当于把SQL文件的内容全部复制粘贴到MySQL中执行

**执行流程图：**
```
运行命令
    ↓
提示: Enter password: ▊
    ↓
输入MySQL root密码（看不见输入内容是正常的）
    ↓
MySQL读取 database_setup_hyt.sql 文件
    ↓
逐行执行SQL语句：
  - CREATE DATABASE hyt
  - CREATE TABLE users
  - CREATE TABLE rooms
  - CREATE TABLE device
  - CREATE TABLE face_features
  - INSERT测试数据
    ↓
显示执行结果
    ↓
完成！
```

---

## 🚀 完整执行步骤

### Step 1: 启动MySQL

```bash
sudo systemctl start mysql
```

**预期输出：** 
- 无输出表示成功
- 或者显示 `Job for mysql.service started`

**验证MySQL是否启动：**
```bash
sudo systemctl status mysql
```

应该看到：
```
● mysql.service - MySQL Community Server
   Loaded: loaded (...)
   Active: active (running) since ...
```

---

### Step 2: 初始化数据库

```bash
sudo mysql -u root -p < database_setup_hyt.sql
```

**交互过程：**
```bash
$ sudo mysql -u root -p < database_setup_hyt.sql
Enter password: ▊          # 输入你的MySQL root密码（密码不可见）
```

**预期输出：**
```
+----------------------+
| Tables_in_hyt        |
+----------------------+
| device               |
| face_features        |
| rooms                |
| users                |
+----------------------+

+----------------------------------------------+
|                                              |
+----------------------------------------------+
| Status                                       |
+----------------------------------------------+
| 数据库初始化完成！                             |
+----------------------------------------------+

+-----------------+-----------+------------------+
| 表名            | 记录数     | 数据大小(MB)      |
+-----------------+-----------+------------------+
| device          |         3 |             0.02 |
| face_features   |         0 |             0.00 |
| rooms           |         3 |             0.02 |
| users           |         2 |             0.02 |
+-----------------+-----------+------------------+

测试数据已插入：
  用户: test@example.com / 123456
  用户: admin@example.com / admin123
  房间: 客厅、卧室、厨房
  设备: 3个测试设备
```

---

## 📊 初始化完成后的数据库结构

### 数据库名称
- **hyt** ✅ 你的数据库名

### 创建的表

| 表名 | 用途 | 测试数据 |
|-----|------|---------|
| `users` | 用户表 | 2条记录 |
| `rooms` | 房间表 | 3条记录 |
| `device` | 设备表 | 3条记录 |
| `face_features` | 人脸特征表 | 0条记录 |

### 测试用户账号

| 用户名 | 密码 | 说明 |
|-------|------|------|
| test@example.com | 123456 | 测试用户 |
| admin@example.com | admin123 | 管理员用户 |

### 测试数据

**房间：**
- 客厅（living_room）
- 卧室（bedroom）
- 厨房（kitchen）

**设备（客厅）：**
- 客厅主灯（LIGHT_001）
- 客厅开关（SWITCH_001）
- 温湿度传感器（TEMP_001）

---

## 🔍 验证数据库

### 方式1: 命令行快速查看

```bash
mysql -u root -p -e "USE hyt; SHOW TABLES; SELECT COUNT(*) FROM users;"
```

### 方式2: 进入MySQL交互模式

```bash
# 登录MySQL
mysql -u root -p

# 在MySQL提示符下执行：
mysql> USE hyt;
mysql> SHOW TABLES;
mysql> SELECT * FROM users;
mysql> SELECT * FROM rooms;
mysql> SELECT * FROM device;
mysql> EXIT;
```

**预期输出：**
```
mysql> USE hyt;
Database changed

mysql> SHOW TABLES;
+-----------------+
| Tables_in_hyt   |
+-----------------+
| device          |
| face_features   |
| rooms           |
| users           |
+-----------------+
4 rows in set (0.00 sec)

mysql> SELECT * FROM users;
+----+---------------------+----------+-------+---------------------+
| id | username            | password | token | created_at          |
+----+---------------------+----------+-------+---------------------+
|  1 | test@example.com    | 123456   | NULL  | 2024-xx-xx xx:xx:xx |
|  2 | admin@example.com   | admin123 | NULL  | 2024-xx-xx xx:xx:xx |
+----+---------------------+----------+-------+---------------------+
2 rows in set (0.00 sec)
```

---

## 🔧 配置文件已更新

你的 `config.json` 已自动更新为：

```json
{
  "database": {
    "host": "127.0.0.1",
    "port": 3306,
    "user": "root",
    "password": "123456",      // ⚠️ 记得改成你实际的MySQL密码
    "database": "hyt",         // ✅ 已改为你的数据库名
    "pool_size": 10
  }
}
```

**重要：** 请将 `password` 改为你实际的MySQL root密码！

---

## 📝 SQL命令解释

### 重定向符号 `<` 的含义

```bash
command < file
```

- `<` 是**输入重定向符**
- 作用：将文件内容作为命令的输入
- 流向：文件 → 命令

**例子：**
```bash
# 等价于把SQL文件的内容复制粘贴到MySQL中执行
mysql -u root -p < database_setup_hyt.sql

# 相当于：
mysql -u root -p
mysql> SOURCE database_setup_hyt.sql;
```

### 其他常见重定向符

| 符号 | 名称 | 作用 | 例子 |
|-----|------|------|------|
| `<` | 输入重定向 | 从文件读取 | `mysql < file.sql` |
| `>` | 输出重定向 | 写入文件（覆盖） | `ls > list.txt` |
| `>>` | 追加重定向 | 追加到文件 | `echo "hi" >> log.txt` |
| `|` | 管道 | 连接两个命令 | `cat file \| grep "word"` |

---

## ⚠️ 常见问题

### Q1: Enter password后没反应

**现象：** 输入密码时看不见任何字符

**解答：** 这是正常的！Linux终端输入密码时不会显示任何内容（包括星号），这是安全设计。直接输入密码后按回车即可。

### Q2: Access denied for user 'root'

**错误信息：**
```
ERROR 1045 (28000): Access denied for user 'root'@'localhost'
```

**解决方法：**
1. 确认MySQL root密码是否正确
2. 或者尝试不用密码登录：
   ```bash
   sudo mysql < database_setup_hyt.sql
   ```

### Q3: Can't connect to local MySQL server

**错误信息：**
```
ERROR 2002 (HY000): Can't connect to local MySQL server
```

**解决方法：**
```bash
# 先启动MySQL服务
sudo systemctl start mysql

# 然后再执行SQL脚本
sudo mysql -u root -p < database_setup_hyt.sql
```

### Q4: 如果数据库已存在

SQL脚本使用了 `CREATE DATABASE IF NOT EXISTS`，所以：
- ✅ 如果数据库不存在，会创建
- ✅ 如果数据库已存在，不会报错，直接使用
- ✅ 表使用了 `CREATE TABLE IF NOT EXISTS`，同样安全

### Q5: 想重新初始化数据库

```bash
# 删除所有数据重新开始
mysql -u root -p -e "DROP DATABASE IF EXISTS hyt;"

# 然后重新执行初始化脚本
sudo mysql -u root -p < database_setup_hyt.sql
```

---

## ✅ 检查清单

初始化完成后，确认以下内容：

- [ ] MySQL服务已启动（`systemctl status mysql`）
- [ ] 数据库 `hyt` 已创建
- [ ] 4个表已创建（users, rooms, device, face_features）
- [ ] 测试数据已插入（2个用户，3个房间，3个设备）
- [ ] config.json 中 database 改为 "hyt"
- [ ] config.json 中 password 改为你的实际密码

---

## 🎯 下一步

数据库配置完成后，继续编译和测试：

```bash
cd build
cmake ..
make -j$(nproc)
./test_gcm_pool
```

如果测试通过，你会看到：
```
========== 测试8: 使用连接池执行查询 ==========
用户表记录数: 2
✅ 测试通过：成功执行查询！
```

---

**准备好了吗？** 现在你可以：

1. 运行 `sudo systemctl start mysql`
2. 运行 `sudo mysql -u root -p < database_setup_hyt.sql`
3. 输入密码
4. 查看输出，确认数据库初始化成功！

有任何问题随时问我！ 🚀

