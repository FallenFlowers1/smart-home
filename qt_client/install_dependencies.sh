#!/bin/bash

# 智能家居Qt客户端依赖安装脚本

echo "==================================="
echo "智能家居Qt客户端 - 依赖安装"
echo "==================================="
echo ""

# 检测Linux发行版
if [ -f /etc/os-release ]; then
    . /etc/os-release
    OS=$ID
    VER=$VERSION_ID
else
    echo "无法检测Linux发行版"
    exit 1
fi

echo "检测到系统: $OS $VER"
echo ""

# 根据不同发行版安装依赖
case $OS in
    ubuntu|debian)
        echo "使用 apt-get 安装依赖..."
        sudo apt-get update
        sudo apt-get install -y \
            libssl-dev \
            libgl1-mesa-dev \
            qtbase5-dev \
            qtbase5-dev-tools \
            build-essential
        ;;
    
    centos|rhel|fedora)
        if [ "$OS" = "fedora" ]; then
            PKG_MANAGER="dnf"
        else
            PKG_MANAGER="yum"
        fi
        echo "使用 $PKG_MANAGER 安装依赖..."
        sudo $PKG_MANAGER install -y \
            openssl-devel \
            mesa-libGL-devel \
            qt5-qtbase-devel \
            gcc-c++ \
            make
        ;;
    
    arch|manjaro)
        echo "使用 pacman 安装依赖..."
        sudo pacman -S --noconfirm \
            openssl \
            mesa \
            qt5-base \
            base-devel
        ;;
    
    *)
        echo "不支持的Linux发行版: $OS"
        echo "请手动安装以下依赖:"
        echo "  - OpenSSL 开发库 (libssl-dev 或 openssl-devel)"
        echo "  - Qt5 开发库 (qtbase5-dev)"
        echo "  - OpenGL 开发库 (libgl1-mesa-dev)"
        exit 1
        ;;
esac

# 检查安装是否成功
echo ""
echo "==================================="
echo "检查依赖安装情况..."
echo "==================================="

# 检查 OpenSSL
if pkg-config --exists openssl; then
    SSL_VERSION=$(pkg-config --modversion openssl)
    echo "✓ OpenSSL: $SSL_VERSION"
else
    echo "✗ OpenSSL: 未安装或未找到"
fi

# 检查 Qt
if command -v qmake &> /dev/null; then
    QT_VERSION=$(qmake -v | grep "Using Qt version" | awk '{print $4}')
    echo "✓ Qt: $QT_VERSION"
else
    echo "✗ Qt: 未安装或未找到"
fi

echo ""
echo "==================================="
echo "依赖安装完成！"
echo "==================================="
echo ""
echo "现在可以编译项目了:"
echo "  cd qt_client"
echo "  qmake"
echo "  make"
echo "  ./SmartHomeClient"
echo ""

