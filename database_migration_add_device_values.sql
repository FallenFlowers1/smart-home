-- =========================================
-- 智能家居服务器 - 数据库迁移脚本
-- 添加设备状态value1和value2字段
-- =========================================
-- 
-- 使用方法：
-- sudo mysql -u root -p smart_home < database_migration_add_device_values.sql
--
-- 或者在MySQL shell中：
-- mysql> USE smart_home;
-- mysql> SOURCE database_migration_add_device_values.sql;
--

USE smart_home;

-- 检查并添加 value1 字段（用于存储温度、亮度等数值）
SELECT '正在添加 value1 字段...' AS 'Info';
ALTER TABLE device 
ADD COLUMN IF NOT EXISTS value1 DOUBLE DEFAULT 0.0 COMMENT '设备参数1(温度/亮度/风速等)';

-- 检查并添加 value2 字段（用于存储湿度等数值）
SELECT '正在添加 value2 字段...' AS 'Info';
ALTER TABLE device 
ADD COLUMN IF NOT EXISTS value2 DOUBLE DEFAULT 0.0 COMMENT '设备参数2(湿度等)';

-- 显示更新后的表结构
SELECT '========================================' AS '';
SELECT '数据库迁移完成！' AS 'Status';
SELECT '========================================' AS '';

DESCRIBE device;

SELECT '========================================' AS '';
SELECT '已为 device 表添加以下字段：' AS 'Info';
SELECT '  - value1: 设备参数1（温度/亮度/风速等）' AS '';
SELECT '  - value2: 设备参数2（湿度等）' AS '';
SELECT '========================================' AS '';

