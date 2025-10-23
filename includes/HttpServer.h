#ifndef HTTPSERVER_H
#define HTTPSERVER_H

#include <event2/event.h>
#include <event2/http.h>
#include <event2/buffer.h>

class HttpServer {
public:
    HttpServer();
    ~HttpServer();

    void start(const char* ip, int port);
    //输入ip 和端口以启动http的真实形态！

private:
    static void generic_handler(struct evhttp_request *req, void *arg);
    //当libevent检测到有新的http请求时，触发执行回调函数
    //参数:1.一个执行这个结构体的指针，这个结构体的hilibevent传递给你的信息包裹，里面包括了http的全部请求
    //通用指针，用来代替this指针
    struct event_base *base_;
    struct evhttp *http_;
};

#endif // HTTPSERVER_H
