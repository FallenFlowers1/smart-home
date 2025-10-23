#include "IPCManager.h"
#include "SharedMemory.h"
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>

// 定义静态常量
const char* IPCManager::SHM_NAME = "/my_shm"; // 共享内存的名字
const char* IPCManager::SEM_C2D_NAME = "/sem_c2d";//信号量1
const char* IPCManager::SEM_D2C_NAME = "/sem_d2c";// 信号量2

IPCManager::IPCManager() 
    : initialized_(false), shm_region_(nullptr), sem_c2d_(SEM_FAILED), sem_d2c_(SEM_FAILED) {}

IPCManager::~IPCManager() {
    // 在析构函数中调用Shutdown，确保即使忘记手动调用也能清理资源
    // 只有创建者（通常是父进程的主分支）才应该执行真正的unlink
    // 但简单的实现是，如果初始化了就尝试关闭
    if (initialized_) {
        sem_close(sem_c2d_);
        sem_close(sem_d2c_);
        munmap(shm_region_, sizeof(SharedMemoryRegion));
    }
}

bool IPCManager::Init() {
    // 1. 创建或打开共享内存
    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("shm_open failed");
        return false;
    }

    // 2. 设置共享内存大小
    if (ftruncate(shm_fd, sizeof(SharedMemoryRegion)) == -1) {
        perror("ftruncate failed");
        close(shm_fd);
        return false;
    }

    // 3. 映射共享内存
    shm_region_ = (SharedMemoryRegion*)mmap(0, sizeof(SharedMemoryRegion), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shm_region_ == MAP_FAILED) {
        perror("mmap failed");
        close(shm_fd);
        return false;
    }
    close(shm_fd); // 映射后即可关闭文件描述符

    // 4. 创建或打开信号量
    sem_c2d_ = sem_open(SEM_C2D_NAME, O_CREAT, 0666, 0);
    sem_d2c_ = sem_open(SEM_D2C_NAME, O_CREAT, 0666, 0);
    if (sem_c2d_ == SEM_FAILED || sem_d2c_ == SEM_FAILED) {
        perror("sem_open failed");
        munmap(shm_region_, sizeof(SharedMemoryRegion));
        shm_unlink(SHM_NAME);
        return false;
    }

    // 5. 初始化共享内存中的环形缓冲区
    // 只有创建进程（比如第一个运行的进程）需要做这件事
    // 简单的处理方式：每次Init都重新构造，覆盖旧的
    new (&shm_region_->client_to_device) RingBuffer();
    new (&shm_region_->device_to_client) RingBuffer();

    initialized_ = true;
    return true;
}

void IPCManager::Shutdown() {
    if (!initialized_) return;

    // 清理IPC资源
    // 析构函数已经处理了close和munmap，这里主要负责unlink
    sem_unlink(SEM_C2D_NAME);
    sem_unlink(SEM_D2C_NAME);
    shm_unlink(SHM_NAME);

    initialized_ = false;
}
//该函数构成了生产者
bool IPCManager::WriteToChild(const uint8_t* data, size_t len) {
    if (!initialized_ || len == 0) return false;//状态开启且写入长度不为0
    size_t written = shm_region_->client_to_device.Write(data, len);//将数据写入共享内存里的环形缓冲区
    if (written > 0) {
        sem_post(sem_c2d_);//同步核心，计数共享内存里已有货
        return true;
    }
    return false;
}
//该函数构成了消费者
//buffer是缓冲区，从缓冲区读
size_t IPCManager::ReadFromParent(uint8_t* buffer, size_t max_len) {
    if (!initialized_ || max_len == 0) return 0;
    return shm_region_->client_to_device.Read(buffer, max_len);
}

bool IPCManager::WriteToParent(const uint8_t* data, size_t len) {
    if (!initialized_ || len == 0) return false;
    size_t written = shm_region_->device_to_client.Write(data, len);
    if (written > 0) {
        sem_post(sem_d2c_);
        return true;
    }
    return false;
}

size_t IPCManager::ReadFromChild(uint8_t* buffer, size_t max_len) {
    if (!initialized_ || max_len == 0) return 0;
    return shm_region_->device_to_client.Read(buffer, max_len);
}

sem_t* IPCManager::GetParentSemaphore() {
    return sem_d2c_;
}

sem_t* IPCManager::GetChildSemaphore() {
    return sem_c2d_;
}
