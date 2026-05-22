#include "MqttClient.h"
#include "Application.h" // 包含 Application 的完整定义以调用其方法

// 修改构造函数以接收 Application 实例
MqttClient::MqttClient(const char* id, Application* app)
    : mosq_(nullptr), id_(id), app_instance_(app) {
    mosquitto_lib_init();
    // 将 this 指针 (MqttClient instance) 作为 userdata 传递给回调
    mosq_ = mosquitto_new(id_.c_str(), true, this);
    if (!mosq_) {
        std::cerr << "Error: Out of memory." << std::endl;
        return;
    }

    mosquitto_connect_callback_set(mosq_, on_connect_callback);
    mosquitto_message_callback_set(mosq_, on_message_callback);
    mosquitto_subscribe_callback_set(mosq_, on_subscribe_callback);
}

MqttClient::~MqttClient() {
    if (mosq_) {
        mosquitto_destroy(mosq_);
    }
    mosquitto_lib_cleanup();
}

// 简化 connect 接口，使用默认的 keepalive
bool MqttClient::connect(const char* host, int port) {
    int keepalive = 60;
    int rc = mosquitto_connect(mosq_, host, port, keepalive);
    if (rc != MOSQ_ERR_SUCCESS) {
        std::cerr << "Unable to connect: " << mosquitto_strerror(rc) << std::endl;
        return false;
    }
    return true;
}

//向MQTT代理订阅主题
bool MqttClient::subscribe(const char* topic, int qos) {
    int rc = mosquitto_subscribe(mosq_, NULL, topic, qos);
    if (rc != MOSQ_ERR_SUCCESS) {
        std::cerr << "Unable to subscribe: " << mosquitto_strerror(rc) << std::endl;
        return false;
    }
    return true;
}
//向MQTT发布主题
bool MqttClient::publish(const char* topic, const std::string& message, int qos) {
    int rc = mosquitto_publish(mosq_, NULL, topic, message.length(), message.c_str(), qos, false);
    if (rc != MOSQ_ERR_SUCCESS) {
        std::cerr << "Unable to publish: " << mosquitto_strerror(rc) << std::endl;
        return false;
    }
    return true;
}
//启动后台网络处理线程
void MqttClient::loop_start() {
    int rc = mosquitto_loop_start(mosq_);
    if (rc != MOSQ_ERR_SUCCESS) {
        std::cerr << "Error starting loop: " << mosquitto_strerror(rc) << std::endl;
    }
}
//停止后台网络线程
void MqttClient::loop_stop() {
    mosquitto_loop_stop(mosq_, true);
}
//回调函数，rc是连接结果码
void MqttClient::on_connect_callback(struct mosquitto* mosq, void* userdata, int rc) {
    (void)mosq; // 标记未使用的参数
    (void)userdata; // 标记未使用的参数
    if (rc == 0) {
        std::cout << "Connected to MQTT Broker!" << std::endl;
        // 连接成功后，可以由 Application 决定要订阅什么，而不是在这里硬编码
    } else {
        std::cerr << "Connect failed with code " << rc << std::endl;
    }
}
/*
在message结构体里的东西
topic: 一个 C 风格字符串，表示该消息发布在哪个主题上。
payload: 一个 void* 指针，指向消息的实际内容（负载）。这是一个原始的字节缓冲区。
payloadlen: 一个整数，表示 payload 的长度（以字节为单位）。
qos: 消息的服务质量等级。
retain: 一个布尔值，指示这是否是一条保留消息。
*/
void MqttClient::on_message_callback(struct mosquitto* mosq, void* userdata, const struct mosquitto_message* message) {
    (void)mosq; // 标记未使用的参数
    if (message->payloadlen) {
        // 将 userdata 转换为 MqttClient 实例
        MqttClient* client = static_cast<MqttClient*>(userdata);
        if (client && client->app_instance_) {
            // 将 topic 和 payload 转换为 std::string
            std::string topic_str(message->topic);
            std::string payload_str(static_cast<char*>(message->payload), message->payloadlen);

            // 调用 Application 实例的回调函数
            client->app_instance_->on_mqtt_message(topic_str, payload_str);
        }
    } else {
        std::cout << "Received empty message on topic " << message->topic << std::endl;
    }
}
//用来告诉你订阅成功了
void MqttClient::on_subscribe_callback(struct mosquitto* mosq, void* userdata, int mid, int qos_count, const int* granted_qos) {
    (void)mosq;     // 标记未使用的参数
    (void)userdata; // 标记未使用的参数
    std::cout << "Subscribed (mid: " << mid << ") with QoS " << granted_qos[0];
    for (int i = 1; i < qos_count; i++) {
        std::cout << ", " << granted_qos[i];
    }
    std::cout << std::endl;
}
