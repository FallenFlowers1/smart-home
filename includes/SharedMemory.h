#pragma once

#include <cstddef>
#include <cstdint>

constexpr size_t RING_BUFFER_SIZE = 4096;

class RingBuffer {
public:
    RingBuffer();

    size_t Write(const uint8_t* data, size_t len);//写，传参数（写入数据的指针，希望写入的数据长度）
    size_t Read(uint8_t* out, size_t len);//读（指向输出缓冲区的指针，希望输出的长度）
    size_t Available() const;//返回可读取的字节数
    size_t FreeSpace() const;//返回剩余可写入的字节数

private:
    uint8_t buffer_[RING_BUFFER_SIZE];//用数组来当作存储数据的环形缓冲区，大小为4096字节
    size_t rear_;//写指针
    size_t front_;//读指针
    size_t size_;//当前存储区以存储的字节数
};
//两个对象实列
struct SharedMemoryRegion {
    RingBuffer client_to_device;//客户到设备
    RingBuffer device_to_client;//设备到客户
};
//把两个对象进行了打包