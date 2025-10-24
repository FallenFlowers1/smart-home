#include "TCPServer.h"
#include "Application.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <errno.h>
#include <cstdio>
#include <iostream>

TCPServer::TCPServer(Application* app)
    : epfd_(-1), listenfd_(-1), app_(app) {}

TCPServer::~TCPServer() {
    if (listenfd_ != -1) {
        close(listenfd_);
    }
    if (epfd_ != -1) {
        close(epfd_);
    }
}

void TCPServer::set_non_blocking(int fd) {
    int ret = fcntl(fd, F_SETFL, O_NONBLOCK);
    if (ret < 0) {
        perror("Fail to set non-blocking");
    }
}

bool TCPServer::init(const char* ip, const char* port) {
    struct sockaddr_in server_addr;
    listenfd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd_ < 0) {
        perror("Fail to create socket");
        return false;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(atoi(port));
    server_addr.sin_addr.s_addr = inet_addr(ip);

    int ret = bind(listenfd_, (const struct sockaddr*)&server_addr, sizeof(server_addr));
    if (ret < 0) {
        perror("Fail to bind");
        close(listenfd_);
        listenfd_ = -1;
        return false;
    }

    epfd_ = epoll_create(1);
    if (epfd_ < 0) {
        perror("fail to epoll create");
        close(listenfd_);
        listenfd_ = -1;
        return false;
    }

    return true;
}

void TCPServer::start_listening(int backlog) {
    int ret = listen(listenfd_, backlog);
    if (ret < 0) {
        perror("Fail to listen");
        return;
    }

    struct epoll_event event;
    event.events = EPOLLIN;
    event.data.fd = listenfd_;
    ret = epoll_ctl(epfd_, EPOLL_CTL_ADD, listenfd_, &event);
    if (ret < 0) {
        perror("Fail to epoll_ctl ADD listenfd");
        return;
    }

    printf("Server started. Listening for connections...\n");

    while (true) { // In a real app, you'd have a way to stop this loop gracefully
        struct epoll_event events[10];
        int n = epoll_wait(epfd_, events, 10, -1); // Block indefinitely

        if (n < 0) {
            if (errno == EINTR) continue; // Interrupted by a signal, safe to continue
            perror("Fail to epoll wait");
            return;
        }

        for (int i = 0; i < n; i++) {
            if (events[i].data.fd == listenfd_) {
                handle_new_connection();
            } else {
                handle_client_data(events[i].data.fd);
            }
        }
    }
}

void TCPServer::handle_new_connection() {
    struct sockaddr_in client_addr;
    socklen_t addrlen = sizeof(client_addr);
    int clientfd = accept(listenfd_, (struct sockaddr*)&client_addr, &addrlen);
    if (clientfd < 0) {
        perror("Fail to accept");
        return;
    }

    set_non_blocking(clientfd);

    printf("New connection from client ip: %s, port: %d\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

    struct epoll_event event;
    event.events = EPOLLIN | EPOLLET | EPOLLRDHUP;
    event.data.fd = clientfd;
    int ret = epoll_ctl(epfd_, EPOLL_CTL_ADD, clientfd, &event);
    if (ret < 0) {
        perror("Fail to epoll_ctl ADD clientfd");
        close(clientfd);
        return;
    }

    // 为新连接创建解析器
    client_parsers_[clientfd] = ParsePacket();
}

void TCPServer::handle_client_data(int clientfd) {
    uint8_t buffer[1024];
    int bytes = recv(clientfd, buffer, sizeof(buffer), 0);

    if (bytes > 0) {
        std::vector<uint8_t> buf(buffer, buffer + bytes);
        
        ParsePacket& packet_parser = client_parsers_[clientfd];
        packet_parser.appendData(buf);
        std::vector<std::string> results = packet_parser.parsePacket();
        
        if (!results.empty()) {
            for (const auto& json_str : results) {
                // 将解析出的完整请求交给 Application 层处理
                app_->on_client_request(clientfd, json_str);
            }
        }
    } else if (bytes == 0) {
        // 客户端断开连接
        printf("Client %d disconnected.\n", clientfd);
        app_->on_client_disconnected(clientfd);
        epoll_ctl(epfd_, EPOLL_CTL_DEL, clientfd, NULL);
        close(clientfd);
        client_parsers_.erase(clientfd);
    } else {
        // 真正的错误
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("recv error");
            app_->on_client_disconnected(clientfd);
            epoll_ctl(epfd_, EPOLL_CTL_DEL, clientfd, NULL);
            close(clientfd);
            client_parsers_.erase(clientfd);
        }
    }
}
