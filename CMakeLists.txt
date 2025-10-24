cmake_minimum_required(VERSION 3.10)
project(SmartHomeServer)

set(CMAKE_CXX_STANDARD 14)

add_executable(server_main
    src/main.cpp
    src/server.cpp
    src/PacketParse.cpp
    src/JsonHelper.cpp
    src/UserManager.cpp
    src/VerificationCode.cpp
    src/Email.cpp
    src/sql.cpp
    src/HttpServer.cpp
    src/MqttClient.cpp
)

target_include_directories(server_main PUBLIC
    "${PROJECT_SOURCE_DIR}/includes"
)

find_package(CURL REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(MYSQL REQUIRED mysqlclient)

# ÃÌº”libevent“¿¿µ
find_package(Libevent REQUIRED)

# ÃÌº” Mosquitto “¿¿µ
find_package(Mosquitto REQUIRED)

# ÃÌº”pthreads
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
target_link_libraries(server_main PRIVATE 
    Threads::Threads 
    Libevent::libevent 
    CURL::libcurl 
    ${MYSQL_LIBRARIES}
    ${Mosquitto_LIBRARIES}
)
target_include_directories(server_main PRIVATE
    ${MYSQL_INCLUDE_DIRS}
)

# ËÆæÁΩÆÁºñËØëÊ®°Âºè
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# Ê∑ªÂä†Ë∞ÉËØï‰ø°ÊÅØ
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wextra -fsanitize=address -fno-omit-frame-pointer")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")


