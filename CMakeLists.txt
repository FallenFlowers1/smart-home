cmake_minimum_required(VERSION 3.10)
project(SmartHomeServer)

set(CMAKE_CXX_STANDARD 14)

add_executable(server_main
    src/main.cpp
    src/Application.cpp
    src/Config.cpp
    src/PacketParse.cpp
    src/AESCrypto.cpp
    src/ConnectionPool.cpp
    src/JsonHelper.cpp
    src/UserManager.cpp
    src/DeviceManager.cpp
    src/FaceManager.cpp
    src/VerificationCode.cpp
    src/Email.cpp
    src/sql.cpp
    src/HttpServer.cpp
    src/MqttClient.cpp
    src/TCPServer.cpp
    src/SharedMemory.cpp
    src/IPCManager.cpp
    src/Snowflake.cpp
    src/base64.cpp
    src/thread-pool.c
    src/linkqueue.c
)

target_include_directories(server_main PUBLIC
    "${PROJECT_SOURCE_DIR}/includes"
)

find_package(CURL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MYSQL REQUIRED mysqlclient)

# 查找libevent库（使用pkg-config）
pkg_check_modules(LIBEVENT REQUIRED libevent)

# 查找Mosquitto库（使用pkg-config）
pkg_check_modules(MOSQUITTO REQUIRED libmosquitto)

# 查找OpenSSL库（用于AES加密）
find_package(OpenSSL REQUIRED)

# 查找OpenCV库（用于图像处理）
find_package(OpenCV REQUIRED)

# 查找SeetaFace库（手动指定）
set(SEETAFACE_INCLUDE_DIR /usr/local/include)
set(SEETAFACE_LIBRARIES 
    SeetaFaceDetector
    SeetaFaceLandmarker
    SeetaFaceRecognizer
    SeetaNet
)

# ����pthreads
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
target_link_libraries(server_main PRIVATE 
    Threads::Threads 
    ${LIBEVENT_LIBRARIES}
    CURL::libcurl 
    ${MYSQL_LIBRARIES}
    ${MOSQUITTO_LIBRARIES}
    OpenSSL::SSL
    OpenSSL::Crypto
    ${OpenCV_LIBS}
    ${SEETAFACE_LIBRARIES}
)
target_include_directories(server_main PRIVATE
    ${MYSQL_INCLUDE_DIRS}
    ${LIBEVENT_INCLUDE_DIRS}
    ${MOSQUITTO_INCLUDE_DIRS}
    ${OpenCV_INCLUDE_DIRS}
    ${SEETAFACE_INCLUDE_DIR}
)

# 设置编译模式
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# 添加调试信息（禁用LeakSanitizer避免误报）
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wextra")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# ============ 测试程序 ============

# AES加密测试程序
add_executable(test_aes_encryption
    test_aes_encryption.cpp
    src/AESCrypto.cpp
    src/PacketParse.cpp
    src/Config.cpp
    src/base64.cpp
)

target_include_directories(test_aes_encryption PUBLIC
    "${PROJECT_SOURCE_DIR}/includes"
)

target_link_libraries(test_aes_encryption PRIVATE
    OpenSSL::SSL
    OpenSSL::Crypto
)

# 数据库连接池和AES-GCM测试程序
add_executable(test_gcm_pool
    test_gcm_and_pool.cpp
    src/AESCrypto.cpp
    src/ConnectionPool.cpp
)

target_include_directories(test_gcm_pool PUBLIC
    "${PROJECT_SOURCE_DIR}/includes"
)

target_link_libraries(test_gcm_pool PRIVATE
    OpenSSL::SSL
    OpenSSL::Crypto
    ${MYSQL_LIBRARIES}
    Threads::Threads
)


