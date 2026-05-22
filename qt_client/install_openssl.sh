#!/bin/bash
# 一键安装 OpenSSL 开发库

echo "正在安装 OpenSSL 开发库..."

# 尝试检测系统类型并安装
if command -v apt-get &> /dev/null; then
    echo "检测到 Ubuntu/Debian 系统"
    sudo apt-get update
    sudo apt-get install -y libssl-dev pkg-config
elif command -v yum &> /dev/null; then
    echo "检测到 CentOS/RHEL 系统"
    sudo yum install -y openssl-devel pkgconfig
elif command -v dnf &> /dev/null; then
    echo "检测到 Fedora 系统"
    sudo dnf install -y openssl-devel pkgconfig
elif command -v pacman &> /dev/null; then
    echo "检测到 Arch Linux 系统"
    sudo pacman -S --noconfirm openssl pkgconf
else
    echo "无法自动检测系统类型"
    echo "请手动运行以下命令之一："
    echo ""
    echo "Ubuntu/Debian:  sudo apt-get install libssl-dev"
    echo "CentOS/RHEL:    sudo yum install openssl-devel"
    echo "Fedora:         sudo dnf install openssl-devel"
    echo "Arch Linux:     sudo pacman -S openssl"
    exit 1
fi

echo ""
echo "✅ OpenSSL 安装完成！"
echo ""
echo "现在运行以下命令编译项目："
echo "  cd /mnt/hgfs/share-client/qt_client"
echo "  qmake"
echo "  make"

