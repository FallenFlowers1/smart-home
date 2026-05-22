#include "HttpServer.h"
#include "FaceManager.h"
#include "sql.h"
#include "json.hpp"
#include <iostream>
#include <cstring>

using json = nlohmann::json;

HttpServer::HttpServer() : base_(nullptr), http_(nullptr), face_manager_(nullptr), sql_manager_(nullptr) {
}

HttpServer::~HttpServer() {
    if (http_) {
        evhttp_free(http_);
    }
    if (base_) {
        event_base_free(base_);
    }
}

void HttpServer::setManagers(FaceManager* face_mgr, SqlManager* sql_mgr) {
    face_manager_ = face_mgr;
    sql_manager_ = sql_mgr;
}

void HttpServer::start(const char* ip, int port) {
    base_ = event_base_new();
    if (!base_) {
        std::cerr << "创建event_base失败，退出" << std::endl;
        return;
    }

    http_ = evhttp_new(base_);
    if (!http_) {
        std::cerr << "创建evhttp失败，退出" << std::endl;
        return;
    }

    // 设置通用的请求处理回调函数
    evhttp_set_gencb(http_, generic_handler, this);

    // 绑定套接字
    if (evhttp_bind_socket(http_, ip, port) != 0) {
        std::cerr << "绑定端口 " << port << " 失败，退出" << std::endl;
        return;
    }

    std::cout << "HTTP服务器正在监听 " << ip << ":" << port << std::endl;

    // 启动事件循环
    event_base_dispatch(base_);
}

// 静态成员函数，用于处理来自libevent的HTTP请求
void HttpServer::generic_handler(struct evhttp_request *req, void *arg) {
    HttpServer* server = static_cast<HttpServer*>(arg);
    server->handle_request(req);
}

void HttpServer::handle_request(struct evhttp_request *req) {
    const char *uri = evhttp_request_get_uri(req);
    std::cout << "收到HTTP请求: " << uri << std::endl;

    // 获取请求方法
    evhttp_cmd_type method = evhttp_request_get_command(req);
    
    // 只接受POST请求
    if (method != EVHTTP_REQ_POST) {
        struct evbuffer *buf = evbuffer_new();
        evbuffer_add_printf(buf, "{\"code\":400,\"message\":\"Only POST method is supported\"}");
        evhttp_send_reply(req, 400, "Bad Request", buf);
        evbuffer_free(buf);
        return;
    }

    // 读取请求体
    struct evbuffer *input_buf = evhttp_request_get_input_buffer(req);
    size_t len = evbuffer_get_length(input_buf);
    std::string body;
    if (len > 0) {
        char *data = new char[len + 1];
        evbuffer_copyout(input_buf, data, len);
        data[len] = '\0';
        body = std::string(data, len);
        delete[] data;
    }

    std::string uri_str(uri);
    
    // 路由到不同的处理函数
    if (uri_str == "/api/user/userfaceupload") {
        handle_face_upload(req, body);
    } else if (uri_str == "/api/user/userfacerecognize") {
        handle_face_recognize(req, body);
    } else if (uri_str == "/api/user/getfacelist") {
        handle_face_list(req, body);
    } else if (uri_str == "/api/user/userfacedelete") {
        handle_face_delete(req, body);
    } else {
        struct evbuffer *buf = evbuffer_new();
        evbuffer_add_printf(buf, "{\"code\":404,\"message\":\"API endpoint not found\"}");
        evhttp_send_reply(req, 404, "Not Found", buf);
        evbuffer_free(buf);
    }
}

void HttpServer::handle_face_upload(struct evhttp_request *req, const std::string& body) {
    std::cout << "[HTTP] 人脸上传请求" << std::endl;
    
    try {
        json j = json::parse(body);
        std::string token = j.at("token").get<std::string>();
        std::string username = j.at("username").get<std::string>();
        std::string image = j.at("image").get<std::string>();
        
        // 验证token
        int userId = -1;
        if (!sql_manager_->getUserIdByToken(token, userId)) {
            json response;
            response["code"] = 401;
            response["message"] = "Invalid or expired token";
            
            struct evbuffer *buf = evbuffer_new();
            evbuffer_add_printf(buf, "%s", response.dump().c_str());
            evhttp_send_reply(req, 200, "OK", buf);
            evbuffer_free(buf);
            return;
        }
        
        // 调用FaceManager
        ServiceResult result = face_manager_->addFace(image, username);
        
        json response;
        response["code"] = toHttpCode(result.code);
        response["message"] = result.message;
        
        struct evbuffer *buf = evbuffer_new();
        evbuffer_add_printf(buf, "%s", response.dump().c_str());
        evhttp_send_reply(req, 200, "OK", buf);
        evbuffer_free(buf);
        
    } catch (const std::exception& e) {
        std::cerr << "处理人脸上传出错: " << e.what() << std::endl;
        json response;
        response["code"] = 400;
        response["message"] = "Bad request: Invalid JSON or missing fields";
        
        struct evbuffer *buf = evbuffer_new();
        evbuffer_add_printf(buf, "%s", response.dump().c_str());
        evhttp_send_reply(req, 200, "OK", buf);
        evbuffer_free(buf);
    }
}

void HttpServer::handle_face_recognize(struct evhttp_request *req, const std::string& body) {
    std::cout << "[HTTP] 人脸识别请求" << std::endl;
    
    try {
        json j = json::parse(body);
        std::string token = j.at("token").get<std::string>();
        std::string image = j.at("image").get<std::string>();
        
        // 验证token
        int userId = -1;
        if (!sql_manager_->getUserIdByToken(token, userId)) {
            json response;
            response["code"] = 401;
            response["message"] = "Invalid or expired token";
            
            struct evbuffer *buf = evbuffer_new();
            evbuffer_add_printf(buf, "%s", response.dump().c_str());
            evhttp_send_reply(req, 200, "OK", buf);
            evbuffer_free(buf);
            return;
        }
        
        // 调用FaceManager
        ServiceResult result = face_manager_->searchFace(image);
        
        json response;
        response["code"] = toHttpCode(result.code);
        response["message"] = result.message;
        
        // 如果识别成功，添加username字段
        if (result.code == ServiceCode::Success && !result.data.is_null()) {
            if (result.data.contains("user_id")) {
                response["username"] = result.data["user_id"];
            }
        }
        
        struct evbuffer *buf = evbuffer_new();
        evbuffer_add_printf(buf, "%s", response.dump().c_str());
        evhttp_send_reply(req, 200, "OK", buf);
        evbuffer_free(buf);
        
    } catch (const std::exception& e) {
        std::cerr << "处理人脸识别出错: " << e.what() << std::endl;
        json response;
        response["code"] = 400;
        response["message"] = "Bad request: Invalid JSON or missing fields";
        
        struct evbuffer *buf = evbuffer_new();
        evbuffer_add_printf(buf, "%s", response.dump().c_str());
        evhttp_send_reply(req, 200, "OK", buf);
        evbuffer_free(buf);
    }
}

void HttpServer::handle_face_list(struct evhttp_request *req, const std::string& body) {
    std::cout << "[HTTP] 获取人脸列表请求" << std::endl;
    
    try {
        json j = json::parse(body);
        std::string token = j.at("token").get<std::string>();
        
        // 验证token
        int userId = -1;
        if (!sql_manager_->getUserIdByToken(token, userId)) {
            json response;
            response["code"] = 401;
            response["message"] = "Invalid or expired token";
            
            struct evbuffer *buf = evbuffer_new();
            evbuffer_add_printf(buf, "%s", response.dump().c_str());
            evhttp_send_reply(req, 200, "OK", buf);
            evbuffer_free(buf);
            return;
        }
        
        // 从数据库获取所有人脸ID列表
        std::map<std::string, std::vector<float>> all_features;
        sql_manager_->getAllFaceFeatures(all_features);
        
        json face_list = json::array();
        for (const auto& pair : all_features) {
            face_list.push_back(pair.first);
        }
        
        json response;
        response["code"] = 200;
        response["message"] = "Query successful";
        response["data"] = face_list;
        
        struct evbuffer *buf = evbuffer_new();
        evbuffer_add_printf(buf, "%s", response.dump().c_str());
        evhttp_send_reply(req, 200, "OK", buf);
        evbuffer_free(buf);
        
    } catch (const std::exception& e) {
        std::cerr << "处理人脸列表出错: " << e.what() << std::endl;
        json response;
        response["code"] = 400;
        response["message"] = "Bad request: Invalid JSON or missing fields";
        
        struct evbuffer *buf = evbuffer_new();
        evbuffer_add_printf(buf, "%s", response.dump().c_str());
        evhttp_send_reply(req, 200, "OK", buf);
        evbuffer_free(buf);
    }
}

void HttpServer::handle_face_delete(struct evhttp_request *req, const std::string& body) {
    std::cout << "[HTTP] 删除人脸请求" << std::endl;
    
    try {
        json j = json::parse(body);
        std::string token = j.at("token").get<std::string>();
        std::string username = j.at("username").get<std::string>();
        
        // 验证token
        int userId = -1;
        if (!sql_manager_->getUserIdByToken(token, userId)) {
            json response;
            response["code"] = 401;
            response["message"] = "Invalid or expired token";
            
            struct evbuffer *buf = evbuffer_new();
            evbuffer_add_printf(buf, "%s", response.dump().c_str());
            evhttp_send_reply(req, 200, "OK", buf);
            evbuffer_free(buf);
            return;
        }
        
        // 调用FaceManager
        ServiceResult result = face_manager_->deleteFace(username);
        
        json response;
        response["code"] = toHttpCode(result.code);
        response["message"] = result.message;
        
        struct evbuffer *buf = evbuffer_new();
        evbuffer_add_printf(buf, "%s", response.dump().c_str());
        evhttp_send_reply(req, 200, "OK", buf);
        evbuffer_free(buf);
        
    } catch (const std::exception& e) {
        std::cerr << "处理删除人脸出错: " << e.what() << std::endl;
        json response;
        response["code"] = 400;
        response["message"] = "Bad request: Invalid JSON or missing fields";
        
        struct evbuffer *buf = evbuffer_new();
        evbuffer_add_printf(buf, "%s", response.dump().c_str());
        evhttp_send_reply(req, 200, "OK", buf);
        evbuffer_free(buf);
    }
}
