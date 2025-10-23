#include "SharedMemory.h"
#include <cstring>
#include <algorithm>

RingBuffer::RingBuffer() : rear_(0), front_(0), size_(0) {
    // Constructor body can be empty as initialization is done in the initializer list
}

size_t RingBuffer::Write(const uint8_t* data, size_t len) {
    size_t free_space = RING_BUFFER_SIZE - size_; //剩余空闲空间,size_是已经用的字数
    if (len > free_space) {
        len = free_space;
    }
    if (len == 0) {
        return 0;
    }

    size_t first_part = std::min(len, RING_BUFFER_SIZE - rear_);
    //想要写入的数据长度与，尾部能写的数据长度，两种取最小值
    memcpy(buffer_ + rear_, data, first_part);
    //循环数组的后半可写部分填充
    if (len > first_part) {
        memcpy(buffer_, data + first_part, len - first_part);
    }//如果len还有剩余，把剩余部分填充进前面

    rear_ = (rear_ + len) % RING_BUFFER_SIZE;
    //取模，实现循环
    size_ += len;//更新已有数据量
    return len;//返回实际数据量
}

size_t RingBuffer::Read(uint8_t* out, size_t len) {
    if (len > size_) {
        len = size_;
    }//若要读数据超出，把数组剩余部分全部输出进读缓冲区
    if (len == 0) {
        return 0;
    }//数组内没数据，返回0

    size_t first_part = std::min(len, RING_BUFFER_SIZE - front_);
    //len：
    memcpy(out, buffer_ + front_, first_part);

    if (len > first_part) {
        memcpy(out + first_part, buffer_, len - first_part);
    }//前面已经把first_part放入进去了，这里也要更新，

    front_ = (front_ + len) % RING_BUFFER_SIZE;
    size_ -= len;
    return len;
}

size_t RingBuffer::Available() const {
    return size_;
}

size_t RingBuffer::FreeSpace() const {
    return RING_BUFFER_SIZE - size_;
}
