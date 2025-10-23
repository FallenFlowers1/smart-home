#include "HttpServer.h"
#include <iostream>

HttpServer::HttpServer() : base_(nullptr), http_(nullptr) {
}

HttpServer::~HttpServer() {
    if (http_) {
        evhttp_free(http_);
    }
    if (base_) {
        event_base_free(base_);
    }
}

void HttpServer::start(const char* ip, int port) {
    base_ = event_base_new();
    if (!base_) {
        std::cerr << "Couldn't create an event_base: exiting" << std::endl;
        return;
    }

    http_ = evhttp_new(base_);
    if (!http_) {
        std::cerr << "couldn't create evhttp. Exiting." << std::endl;
        return;
    }

    // 设置通用的请求处理回调函数
    evhttp_set_gencb(http_, generic_handler, this);

    // 绑定套接字
    if (evhttp_bind_socket(http_, ip, port) != 0) {
        std::cerr << "couldn't bind to port " << port << ". Exiting." << std::endl;
        return;
    }

    std::cout << "HttpServer listening on " << ip << ":" << port << std::endl;

    // 启动事件循环
    event_base_dispatch(base_);
}

// 静态成员函数，用于处理所有传入的HTTP请求
void HttpServer::generic_handler(struct evhttp_request *req, void *arg) {
    const char *uri = evhttp_request_get_uri(req);
    std::cout << "Received a request for " << uri << std::endl;

    // 创建响应缓冲区
    struct evbuffer *buf = evbuffer_new();
    if (!buf) {
        std::cerr << "failed to create response buffer" << std::endl;
        return;
    }

    // 添加响应内容
    evbuffer_add_printf(buf, "Hello, World!");
    
    // 发送HTTP响应
    evhttp_send_reply(req, HTTP_OK, "OK", buf);
    
    // 释放缓冲区
    evbuffer_free(buf);
}
