#!/bin/bash
# 依赖库检查脚本 - 在编译前运行此脚本验证环境

echo "=========================================="
echo "  智能家居服务器 - 依赖库检查"
echo "=========================================="
echo ""

MISSING_COUNT=0
WARNING_COUNT=0

# 颜色定义
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

check_command() {
    if command -v $1 &> /dev/null; then
        version=$($1 --version 2>&1 | head -n 1)
        echo -e "${GREEN}✅${NC} $1 已安装 ${version}"
        return 0
    else
        echo -e "${RED}❌${NC} $1 未安装"
        ((MISSING_COUNT++))
        return 1
    fi
}

check_library() {
    if pkg-config --exists $1 2>/dev/null; then
        version=$(pkg-config --modversion $1)
        echo -e "${GREEN}✅${NC} $1 已安装 (版本: $version)"
        return 0
    else
        echo -e "${RED}❌${NC} $1 未安装"
        ((MISSING_COUNT++))
        return 1
    fi
}

check_header() {
    if [ -f "$1" ]; then
        echo -e "${GREEN}✅${NC} $2 已安装 (找到: $1)"
        return 0
    else
        echo -e "${RED}❌${NC} $2 未安装 (未找到: $1)"
        ((MISSING_COUNT++))
        return 1
    fi
}

echo "1. 检查基础编译工具"
echo "-------------------"
check_command gcc
check_command g++
check_command make
check_command cmake

echo ""
echo "2. 检查必需库"
echo "-------------------"

# OpenSSL
if check_library openssl; then
    :
fi

# libcurl
if check_library libcurl; then
    :
fi

# libevent
if check_library libevent; then
    :
fi

# libmosquitto
if check_library libmosquitto; then
    :
elif [ -f /usr/include/mosquitto.h ]; then
    echo -e "${GREEN}✅${NC} libmosquitto 已安装 (通过头文件检测)"
fi

echo ""
echo "3. 检查MySQL客户端库"
echo "-------------------"
if mysql_config --version &> /dev/null; then
    version=$(mysql_config --version)
    echo -e "${GREEN}✅${NC} MySQL客户端库已安装 (版本: $version)"
    
    # 检查头文件路径
    include_dir=$(mysql_config --include)
    echo -e "   Include路径: $include_dir"
    
    # 检查库路径
    libs=$(mysql_config --libs)
    echo -e "   库路径: $libs"
else
    echo -e "${RED}❌${NC} MySQL客户端库未安装"
    ((MISSING_COUNT++))
fi

echo ""
echo "4. 检查JSON库"
echo "-------------------"
if [ -f /usr/include/nlohmann/json.hpp ]; then
    echo -e "${GREEN}✅${NC} nlohmann-json 已安装 (/usr/include/nlohmann/json.hpp)"
elif [ -f /usr/local/include/nlohmann/json.hpp ]; then
    echo -e "${GREEN}✅${NC} nlohmann-json 已安装 (/usr/local/include/nlohmann/json.hpp)"
elif pkg-config --exists nlohmann_json 2>/dev/null; then
    version=$(pkg-config --modversion nlohmann_json)
    echo -e "${GREEN}✅${NC} nlohmann-json 已安装 (版本: $version)"
else
    echo -e "${YELLOW}⚠️${NC}  nlohmann-json 可能未安装"
    echo -e "   提示: 某些系统将其命名为 json-devel"
    ((WARNING_COUNT++))
fi

echo ""
echo "5. 检查服务状态"
echo "-------------------"
if systemctl is-active --quiet mysql 2>/dev/null; then
    echo -e "${GREEN}✅${NC} MySQL服务正在运行"
elif systemctl is-active --quiet mysqld 2>/dev/null; then
    echo -e "${GREEN}✅${NC} MySQL服务正在运行 (mysqld)"
elif systemctl is-active --quiet mariadb 2>/dev/null; then
    echo -e "${GREEN}✅${NC} MariaDB服务正在运行"
else
    echo -e "${YELLOW}⚠️${NC}  MySQL/MariaDB服务未运行"
    echo -e "   运行: sudo systemctl start mysql"
    ((WARNING_COUNT++))
fi

echo ""
echo "=========================================="
echo "  检查结果汇总"
echo "=========================================="

if [ $MISSING_COUNT -eq 0 ] && [ $WARNING_COUNT -eq 0 ]; then
    echo -e "${GREEN}✅ 所有依赖已满足！可以开始编译了！${NC}"
    echo ""
    echo "下一步："
    echo "  mkdir -p build && cd build"
    echo "  cmake .."
    echo "  make -j\$(nproc)"
    exit 0
elif [ $MISSING_COUNT -eq 0 ] && [ $WARNING_COUNT -gt 0 ]; then
    echo -e "${YELLOW}⚠️  有 $WARNING_COUNT 个警告，但可以尝试编译${NC}"
    echo ""
    echo "建议："
    echo "  解决警告后再编译，或直接尝试编译"
    exit 0
else
    echo -e "${RED}❌ 缺少 $MISSING_COUNT 个必需依赖！${NC}"
    echo ""
    echo "安装方法（Ubuntu/Debian）："
    echo "  sudo apt update"
    echo "  sudo apt install -y build-essential cmake libssl-dev \\"
    echo "      libmysqlclient-dev libcurl4-openssl-dev libevent-dev \\"
    echo "      libmosquitto-dev nlohmann-json3-dev pkg-config"
    echo ""
    echo "安装方法（CentOS/RHEL）："
    echo "  sudo yum install -y epel-release"
    echo "  sudo yum install -y gcc gcc-c++ make cmake openssl-devel \\"
    echo "      mysql-devel libcurl-devel libevent-devel \\"
    echo "      mosquitto-devel json-devel pkg-config"
    exit 1
fi

