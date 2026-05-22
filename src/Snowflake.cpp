#include "Snowflake.h"
#include <thread> // 用于 std::this_thread::yield()

Snowflake::Snowflake(int64_t workerId) : workerId_(workerId) {
    if (workerId > maxWorkerId || workerId < 0) {
        throw std::runtime_error("Worker ID can't be greater than " + std::to_string(maxWorkerId) + " or less than 0");
    }
}

// 获取当前时间的毫秒数
int64_t Snowflake::timeGen() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
}

// 阻塞直到下一个毫秒
void Snowflake::tilNextMillis(int64_t lastTimestamp) {
    int64_t timestamp = timeGen();
    while (timestamp <= lastTimestamp) {
        // 可以使用 yield 来让出CPU，避免忙等待
        std::this_thread::yield();
        timestamp = timeGen();
    }
}

// 生成ID的核心函数
int64_t Snowflake::nextId() {
    // 使用 lock_guard 在析构时自动解锁，保证线程安全
    std::lock_guard<std::mutex> lock(mutex_);

    int64_t timestamp = timeGen();

    // 如果当前时间小于上一次生成ID的时间戳，说明系统时钟被回拨，抛出异常
    if (timestamp < lastTimestamp_) {
        throw std::runtime_error("Clock moved backwards. Refusing to generate id for " + std::to_string(lastTimestamp_ - timestamp) + " milliseconds");
    }

    // 如果是同一毫秒内生成的，则进行序列号自增
    if (lastTimestamp_ == timestamp) {
        sequence_ = (sequence_ + 1) & sequenceMask;
        // 如果序列号溢出（达到4096）
        if (sequence_ == 0) {
            // 阻塞到下一个毫秒，获取新的时间戳
            tilNextMillis(lastTimestamp_);
            timestamp = timeGen(); // 更新时间戳
        }
    }
    // 如果是新的毫秒，序列号重置为0
    else {
        sequence_ = 0L;
    }

    // 更新最后生成ID的时间戳
    lastTimestamp_ = timestamp;

    // 通过位运算将各部分组合成一个64位的ID
    return ((timestamp - twepoch) << timestampLeftShift) |
           (workerId_ << workerIdShift) |
           sequence_;
}