#pragma once

#include "SharedMemory.h"
#include <semaphore.h>
#include <string>

// 前向声明，避免在头文件中包含完整的 server.h
struct SharedMemoryRegion;

class IPCManager {
public:
    IPCManager();
    ~IPCManager();

    // 初始化和关闭IPC资源
    bool Init();
    void Shutdown();

    // 为父进程（客户端服务）提供的高级接口
    bool WriteToChild(const uint8_t* data, size_t len);
    size_t ReadFromChild(uint8_t* buffer, size_t max_len);

    // 为子进程（设备服务）提供的高级接口
    bool WriteToParent(const uint8_t* data, size_t len);
    size_t ReadFromParent(uint8_t* buffer, size_t max_len);

    // 获取信号量，以便外部可以等待
    sem_t* GetParentSemaphore(); // 父进程等待的信号量 (d2c)
    sem_t* GetChildSemaphore();  // 子进程等待的信号量 (c2d)


private:
    // 私有化，外部不应直接访问
    bool initialized_;// 状态标志，记录IPCmanage是否完成了初始化
    SharedMemoryRegion* shm_region_;
    sem_t* sem_c2d_; // Client to Device
    sem_t* sem_d2c_; // Device to Client

    // 常量定义
    static const char* SHM_NAME;
    static const char* SEM_C2D_NAME;
    static const char* SEM_D2C_NAME;
};