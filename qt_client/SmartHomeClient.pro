QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# 解决 OpenGL 链接问题
win32 {
    # Windows 平台不需要显式链接 OpenGL
    # 链接 OpenSSL 库（Windows）
    LIBS += -lssl -lcrypto
} else:unix {
    # Linux 平台需要 OpenGL 库
    QT += opengl
    LIBS += -lGL
    
    # 链接 OpenSSL 库（Linux）
    LIBS += -lssl -lcrypto
    
    # OpenSSL 包含路径（尝试常见位置）
    INCLUDEPATH += /usr/include/openssl
    INCLUDEPATH += /usr/local/include/openssl
    
    # 可以使用 pkg-config 自动查找 OpenSSL
    CONFIG += link_pkgconfig
    PKGCONFIG += openssl
}

# 禁用某些警告
DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    tcpclient.cpp \
    aescrypto.cpp

HEADERS += \
    mainwindow.h \
    tcpclient.h \
    aescrypto.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
