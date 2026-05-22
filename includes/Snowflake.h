#ifndef SNOWFLAKE_H
#define SNOWFLAKE_H

#include <cstdint>
#include <chrono>
#include <stdexcept>
#include <mutex>

class Snowflake {
public:
    // 构造函数，传入工作节点ID
    Snowflake(int64_t workerId);

    // 生成下一个ID
    int64_t nextId();

private:
    // 起始时间戳 (这里设置为 2025-01-01 00:00:00 UTC)
    // 你可以用 `date +%s -d"2025-01-01 00:00:00"` 命令生成这个值
    const int64_t twepoch = 1735689600000L;

    // 各部分占用的位数
    const int64_t workerIdBits = 10L; // 工作节点ID占10位
    const int64_t sequenceBits = 12L; // 序列号占12位

    // 各部分的最大值 (使用正数位运算避免负值左移的未定义行为)
    const int64_t maxWorkerId = (1LL << workerIdBits) - 1; // 最大工作节点ID 1023

    // 各部分向左的位移
    const int64_t workerIdShift = sequenceBits; // 工作节点ID左移12位
    const int64_t timestampLeftShift = sequenceBits + workerIdBits; // 时间戳左移22位

    // 序列号的掩码，用于防止溢出 (使用正数位运算)
    const int64_t sequenceMask = (1LL << sequenceBits) - 1; // 4095

    // 成员变量
    int64_t workerId_;      // 工作节点ID
    int64_t sequence_ = 0L; // 序列号
    int64_t lastTimestamp_ = -1L; // 上次生成ID的时间戳
    std::mutex mutex_;      // 互斥锁，保证线程安全

    // 获取当前时间戳（毫秒）
    int64_t timeGen();
    // 阻塞到下一个毫秒
    void tilNextMillis(int64_t lastTimestamp);
};

#endif // SNOWFLAKE_H