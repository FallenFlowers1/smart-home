#ifndef HTTPSERVER_H
#define HTTPSERVER_H

#include <event2/event.h>
#include <event2/http.h>
#include <event2/buffer.h>
#include <string>

// 前向声明
class FaceManager;
class SqlManager;

class HttpServer {
public:
    HttpServer();
    ~HttpServer();

    void setManagers(FaceManager* face_mgr, SqlManager* sql_mgr);
    void start(const char* ip, int port);

private:
    static void generic_handler(struct evhttp_request *req, void *arg);
    void handle_request(struct evhttp_request *req);
    
    // 处理不同的API路由
    void handle_face_upload(struct evhttp_request *req, const std::string& body);
    void handle_face_recognize(struct evhttp_request *req, const std::string& body);
    void handle_face_list(struct evhttp_request *req, const std::string& body);
    void handle_face_delete(struct evhttp_request *req, const std::string& body);
    
    struct event_base *base_;
    struct evhttp *http_;
    
    FaceManager* face_manager_;
    SqlManager* sql_manager_;
};

#endif // HTTPSERVER_H
