#ifndef MQTTCLIENT_H
#define MQTTCLIENT_H

#include <mosquitto.h>
#include <string>
#include <iostream>
#include <vector>

// 前向声明，避免循环依赖
class Application;

class MqttClient {
public:
    // 修改构造函数以接收 Application 实例
    MqttClient(const char* id, Application* app);
    ~MqttClient();

    bool connect(const char* host, int port); // 简化 connect 接口
    //连接到MTQQ Broker，参数分别是 ip地址，端口
    bool subscribe(const char* topic, int qos = 0);
    //topic：想订阅的主题名称
    bool publish(const char* topic, const std::string& message, int qos = 0);
    //想发布消息的目标主题，发送消息的具体内容，qos：服务质量等级，默认为0
    void loop_start();
    //启用一个后台线程来处理所有MQTT通信
    void loop_stop();
    //停止由loop——start（）启动的后台线程

private:
    struct mosquitto* mosq_;//指向mosquitto内部数据的指针
    std::string id_;//存储客户端的id
    Application* app_instance_; // 保存 Application 实例的指针

    static void on_connect_callback(struct mosquitto* mosq, void* userdata, int rc);//回调，连接broken成功后，调用此函数
    static void on_message_callback(struct mosquitto* mosq, void* userdata, const struct mosquitto_message* message);
    //客户端收到一个已订阅主题的消息时，调用此函数
    static void on_subscribe_callback(struct mosquitto* mosq, void* userdata, int mid, int qos_count, const int* granted_qos);
};  //订阅请求被broken处理后，调用此函数

#endif // MQTTCLIENT_H
