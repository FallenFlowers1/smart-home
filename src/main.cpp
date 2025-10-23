#include "server.h"
#include "IPCManager.h"
#include "HttpServer.h" // 包含 HttpServer 头文件
#include <unistd.h>
#include <stdio.h>
#include <sys/wait.h>

int main()
{

		/*
调用 ipc_manager.Init(): 这个 Init() 函数是核心。它会：
使用 shm_open 创建或打开一个名为 /my_shm 的共享内存区域。
使用 ftruncate 设置这块内存的大小。
使用 mmap 将这块共享内存映射到当前进程的地址空间，shm_region_ 指针指向它。
使用 sem_open 创建或打开两个名为 /sem_c2d 和 /sem_d2c 的信号量，用于两个方向的通信同步。
创建两个 server 实例:
创建一个 server 实例，并告诉它 process_type_ 是 PARENT_CLIENT。
创建（很可能是通过 fork()）另一个 server 实例，并告诉它 process_type_ 是 CHILD_DEVICE。
最关键的一点：这两个 server 实例共享同一个 IPCManager 对象。因为共享内存和信号量是内核对象，通过相同的名字访问，它们自然就能通信。
	*/
	IPCManager ipc_manager;
	if (!ipc_manager.Init()) {
		fprintf(stderr, "Failed to initialize IPC Manager\n");
		return 1;
	}//创建ipc管理器及其初始化


	pid_t pid = fork();

	if (pid < 0) {
		perror("fork failed");
		ipc_manager.Shutdown(); // 清理资源
		return 1;
	}

	if (pid > 0) {
		// 父进程 - 客户端服务
		
		pid_t http_pid = fork(); // 为HTTP服务器创建新进程

		if (http_pid < 0) {
			perror("fork for http server failed");
			// Consider how to handle this error, maybe kill the first child
		} else if (http_pid == 0) {
			// 新的子进程 - HTTP 服务
			printf("Child process (HTTP service) started, PID: %d\n", getpid());
			HttpServer http_server;
			http_server.start("0.0.0.0", 8080); // 监听所有接口的8080端口
			return 0; // HTTP服务进程在此结束
		}

		// 原始父进程继续作为客户端服务
		printf("Parent process (client service) started, PID: %d\n", getpid());
		server s("192.168.5.130", "8888", PARENT_CLIENT, ipc_manager); 
		s.ListenCilentConnect(10);
	} else {
		// 子进程 - 设备服务
		printf("Child process (device service) started, PID: %d\n", getpid());
		server device_server("192.168.5.130", "9999", CHILD_DEVICE, ipc_manager);
		device_server.ListenCilentConnect(10);
		// 子进程结束后，也应该退出，而不是继续执行父进程的清理逻辑
		return 0; 
	}

	// 在程序退出前，只有父进程负责清理
	if (pid > 0) {
		// 等待所有子进程退出
		wait(NULL); 
		wait(NULL); // 等待第二个子进程
		// 清理IPC资源
		printf("Child processes terminated. Parent is shutting down IPC...\n");
		ipc_manager.Shutdown();
	}
	
	return 0;
}