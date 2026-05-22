-- =========================================
-- 智能家居服务器 - 数据库初始化脚本
-- =========================================
-- 
-- 使用方法：
-- sudo mysql -u root -p < database_setup.sql
--
-- 或者在MySQL shell中：
-- mysql> SOURCE database_setup.sql;
--

-- 1. 创建数据库
CREATE DATABASE IF NOT EXISTS smart_home CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;

-- 使用数据库
USE smart_home;

-- 2. 创建用户表
CREATE TABLE IF NOT EXISTS users (
    id INT PRIMARY KEY AUTO_INCREMENT,
    username VARCHAR(255) UNIQUE NOT NULL COMMENT '用户名/邮箱',
    password VARCHAR(255) NOT NULL COMMENT '密码（需要改为哈希存储）',
    token VARCHAR(255) COMMENT '登录Token',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    INDEX idx_username (username),
    INDEX idx_token (token)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='用户表';

-- 3. 创建房间表
CREATE TABLE IF NOT EXISTS rooms (
    id INT PRIMARY KEY AUTO_INCREMENT,
    userid INT NOT NULL COMMENT '用户ID',
    roomname VARCHAR(255) NOT NULL COMMENT '房间名称',
    type VARCHAR(50) DEFAULT 'general' COMMENT '房间类型',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    FOREIGN KEY (userid) REFERENCES users(id) ON DELETE CASCADE,
    UNIQUE KEY uk_user_room (userid, roomname),
    INDEX idx_userid (userid)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='房间表';

-- 4. 创建设备表
CREATE TABLE IF NOT EXISTS device (
    id INT PRIMARY KEY AUTO_INCREMENT,
    roomid INT NOT NULL COMMENT '所属房间ID',
    deviceid VARCHAR(255) UNIQUE NOT NULL COMMENT '设备唯一ID',
    devicename VARCHAR(255) NOT NULL COMMENT '设备名称',
    type VARCHAR(50) NOT NULL COMMENT '设备类型(light/switch/temp_humidity等)',
    status INT DEFAULT 0 COMMENT '设备状态值',
    online TINYINT DEFAULT 0 COMMENT '是否在线(0=离线,1=在线)',
    value1 DOUBLE DEFAULT 0.0 COMMENT '设备参数1(温度/亮度/风速等)',
    value2 DOUBLE DEFAULT 0.0 COMMENT '设备参数2(湿度等)',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    FOREIGN KEY (roomid) REFERENCES rooms(id) ON DELETE CASCADE,
    INDEX idx_deviceid (deviceid),
    INDEX idx_roomid (roomid),
    INDEX idx_type (type),
    INDEX idx_online (online)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='设备表';

-- 5. 创建人脸特征表
CREATE TABLE IF NOT EXISTS face_features (
    id INT PRIMARY KEY AUTO_INCREMENT,
    user_id VARCHAR(255) UNIQUE NOT NULL COMMENT '用户ID（字符串格式）',
    feature_data BLOB COMMENT '人脸特征向量（二进制存储）',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    INDEX idx_user_id (user_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='人脸特征表';

-- 6. 插入测试数据（可选）
-- 注意：这里的密码是明文"123456"，在生产环境中应该使用哈希密码
INSERT IGNORE INTO users (username, password) VALUES 
    ('test@example.com', '123456'),
    ('admin@example.com', 'admin123');

-- 获取第一个测试用户的ID
SET @test_user_id = (SELECT id FROM users WHERE username = 'test@example.com' LIMIT 1);

-- 为测试用户创建房间
INSERT IGNORE INTO rooms (userid, roomname, type) VALUES 
    (@test_user_id, '客厅', 'living_room'),
    (@test_user_id, '卧室', 'bedroom'),
    (@test_user_id, '厨房', 'kitchen');

-- 获取客厅房间ID
SET @living_room_id = (SELECT id FROM rooms WHERE userid = @test_user_id AND roomname = '客厅' LIMIT 1);

-- 为客厅添加测试设备
INSERT IGNORE INTO device (roomid, deviceid, devicename, type, status, online) VALUES 
    (@living_room_id, 'LIGHT_001', '客厅主灯', 'light', 0, 1),
    (@living_room_id, 'SWITCH_001', '客厅开关', 'switch', 0, 1),
    (@living_room_id, 'TEMP_001', '温湿度传感器', 'temp_humidity', 0, 1);

-- 7. 创建数据库用户（可选，推荐用于生产环境）
-- 注意：需要有管理员权限才能创建用户
-- CREATE USER IF NOT EXISTS 'smarthome_user'@'localhost' IDENTIFIED BY 'SmartHome@2024';
-- GRANT ALL PRIVILEGES ON smart_home.* TO 'smarthome_user'@'localhost';
-- FLUSH PRIVILEGES;

-- 8. 显示表信息
SHOW TABLES;

SELECT '========================================' AS '';
SELECT '数据库初始化完成！' AS 'Status';
SELECT '========================================' AS '';

SELECT TABLE_NAME AS '表名', 
       TABLE_ROWS AS '记录数', 
       ROUND(DATA_LENGTH/1024/1024, 2) AS '数据大小(MB)'
FROM information_schema.TABLES 
WHERE TABLE_SCHEMA = 'smart_home'
ORDER BY TABLE_NAME;

SELECT '========================================' AS '';
SELECT '测试数据已插入：' AS 'Info';
SELECT '  用户: test@example.com / 123456' AS '';
SELECT '  用户: admin@example.com / admin123' AS '';
SELECT '  房间: 客厅、卧室、厨房' AS '';
SELECT '  设备: 3个测试设备' AS '';
SELECT '========================================' AS '';
SELECT '⚠️  警告: 密码为明文存储，生产环境需改为哈希！' AS 'Warning';
SELECT '========================================' AS '';

