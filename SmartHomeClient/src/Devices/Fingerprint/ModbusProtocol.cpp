#include "ModbusProtocol.h"
#include <QDebug>

ModbusProtocol::ModbusProtocol() {
}

ModbusProtocol::~ModbusProtocol() {
}

// ============================================================================
// CRC-16 校验计算（Modbus标准算法）
// ============================================================================
uint16_t ModbusProtocol::calculateCRC(const QByteArray& data) {
    uint16_t crc = 0xFFFF;  // 初始值
    
    for (int i = 0; i < data.size(); i++) {
        crc ^= static_cast<uint8_t>(data[i]);  // 与当前字节异或
        
        for (int j = 0; j < 8; j++) {
            if (crc & 0x0001) {  // 如果最低位为1
                crc >>= 1;
                crc ^= 0xA001;  // Modbus多项式
            } else {
                crc >>= 1;
            }
        }
    }
    
    return crc;
}

// ============================================================================
// 验证CRC校验
// ============================================================================
bool ModbusProtocol::verifyCRC(const QByteArray& frame) {
    if (frame.size() < 4) {  // 最小帧：地址(1) + 功能码(1) + CRC(2) = 4字节
        qWarning() << "Modbus帧长度不足:" << frame.size();
        return false;
    }
    
    // 分离数据部分和CRC部分
    QByteArray dataWithoutCRC = frame.left(frame.size() - 2);
    uint16_t receivedCRC = static_cast<uint8_t>(frame[frame.size() - 2]) |
                          (static_cast<uint8_t>(frame[frame.size() - 1]) << 8);
    
    // 计算CRC
    uint16_t calculatedCRC = calculateCRC(dataWithoutCRC);
    
    // 比较
    if (receivedCRC == calculatedCRC) {
        return true;
    } else {
        qWarning() << "CRC校验失败! 接收:" << QString::number(receivedCRC, 16) 
                   << "计算:" << QString::number(calculatedCRC, 16);
        return false;
    }
}

// ============================================================================
// 添加CRC到帧末尾
// ============================================================================
QByteArray ModbusProtocol::appendCRC(const QByteArray& frame) {
    QByteArray result = frame;
    uint16_t crc = calculateCRC(frame);
    
    // Modbus CRC是小端序（低字节在前）
    result.append(static_cast<char>(crc & 0xFF));        // CRC低字节
    result.append(static_cast<char>((crc >> 8) & 0xFF)); // CRC高字节
    
    return result;
}

// ============================================================================
// 构建写单个寄存器命令（功能码0x06）
// ============================================================================
QByteArray ModbusProtocol::buildWriteSingleRegister(uint8_t deviceAddress, 
                                                    uint16_t registerAddress, 
                                                    uint16_t value) {
    QByteArray frame;
    
    // 1. 设备地址
    frame.append(static_cast<char>(deviceAddress));
    
    // 2. 功能码
    frame.append(static_cast<char>(WRITE_SINGLE_REGISTER));
    
    // 3. 寄存器地址（大端序：高字节在前）
    frame.append(static_cast<char>((registerAddress >> 8) & 0xFF));
    frame.append(static_cast<char>(registerAddress & 0xFF));
    
    // 4. 寄存器值（大端序）
    frame.append(static_cast<char>((value >> 8) & 0xFF));
    frame.append(static_cast<char>(value & 0xFF));
    
    // 5. 添加CRC校验
    frame = appendCRC(frame);
    
    qDebug() << "构建写单个寄存器命令:" << toHexString(frame);
    return frame;
}

// ============================================================================
// 构建写单个线圈命令（功能码0x05）
// ============================================================================
QByteArray ModbusProtocol::buildWriteSingleCoil(uint8_t deviceAddress, 
                                               uint16_t coilAddress, 
                                               bool state) {
    QByteArray frame;
    
    // 1. 设备地址
    frame.append(static_cast<char>(deviceAddress));
    
    // 2. 功能码
    frame.append(static_cast<char>(WRITE_SINGLE_COIL));
    
    // 3. 线圈地址（大端序）
    frame.append(static_cast<char>((coilAddress >> 8) & 0xFF));
    frame.append(static_cast<char>(coilAddress & 0xFF));
    
    // 4. 线圈状态（0xFF00=ON, 0x0000=OFF）
    if (state) {
        frame.append(static_cast<char>(0xFF));
        frame.append(static_cast<char>(0x00));
    } else {
        frame.append(static_cast<char>(0x00));
        frame.append(static_cast<char>(0x00));
    }
    
    // 5. 添加CRC校验
    frame = appendCRC(frame);
    
    qDebug() << "构建写单个线圈命令:" << toHexString(frame);
    return frame;
}

// ============================================================================
// 构建读保持寄存器命令（功能码0x03）
// ============================================================================
QByteArray ModbusProtocol::buildReadHoldingRegisters(uint8_t deviceAddress, 
                                                     uint16_t startAddress, 
                                                     uint16_t quantity) {
    QByteArray frame;
    
    // 1. 设备地址
    frame.append(static_cast<char>(deviceAddress));
    
    // 2. 功能码
    frame.append(static_cast<char>(READ_HOLDING_REGISTERS));
    
    // 3. 起始地址（大端序）
    frame.append(static_cast<char>((startAddress >> 8) & 0xFF));
    frame.append(static_cast<char>(startAddress & 0xFF));
    
    // 4. 寄存器数量（大端序）
    frame.append(static_cast<char>((quantity >> 8) & 0xFF));
    frame.append(static_cast<char>(quantity & 0xFF));
    
    // 5. 添加CRC校验
    frame = appendCRC(frame);
    
    qDebug() << "构建读保持寄存器命令:" << toHexString(frame);
    return frame;
}

// ============================================================================
// 构建写多个寄存器命令（功能码0x10）
// ============================================================================
QByteArray ModbusProtocol::buildWriteMultipleRegisters(uint8_t deviceAddress, 
                                                       uint16_t startAddress, 
                                                       const QVector<uint16_t>& values) {
    QByteArray frame;
    
    // 1. 设备地址
    frame.append(static_cast<char>(deviceAddress));
    
    // 2. 功能码
    frame.append(static_cast<char>(WRITE_MULTIPLE_REGISTERS));
    
    // 3. 起始地址（大端序）
    frame.append(static_cast<char>((startAddress >> 8) & 0xFF));
    frame.append(static_cast<char>(startAddress & 0xFF));
    
    // 4. 寄存器数量（大端序）
    uint16_t quantity = values.size();
    frame.append(static_cast<char>((quantity >> 8) & 0xFF));
    frame.append(static_cast<char>(quantity & 0xFF));
    
    // 5. 字节数
    uint8_t byteCount = quantity * 2;
    frame.append(static_cast<char>(byteCount));
    
    // 6. 寄存器值（每个值2字节，大端序）
    for (uint16_t value : values) {
        frame.append(static_cast<char>((value >> 8) & 0xFF));
        frame.append(static_cast<char>(value & 0xFF));
    }
    
    // 7. 添加CRC校验
    frame = appendCRC(frame);
    
    qDebug() << "构建写多个寄存器命令:" << toHexString(frame);
    return frame;
}

// ============================================================================
// 解析Modbus响应
// ============================================================================
bool ModbusProtocol::parseResponse(const QByteArray& response, 
                                   uint8_t expectedAddress,
                                   uint8_t expectedFunction,
                                   QByteArray& outData) {
    qDebug() << "解析Modbus响应:" << toHexString(response);
    
    // 1. 最小长度检查（地址+功能码+CRC = 4字节）
    if (response.size() < 4) {
        qWarning() << "响应帧长度不足:" << response.size();
        return false;
    }
    
    // 2. CRC校验
    if (!verifyCRC(response)) {
        qWarning() << "CRC校验失败";
        return false;
    }
    
    // 3. 检查设备地址
    uint8_t address = static_cast<uint8_t>(response[0]);
    if (address != expectedAddress) {
        qWarning() << "设备地址不匹配! 期望:" << expectedAddress << "实际:" << address;
        return false;
    }
    
    // 4. 检查功能码
    uint8_t functionCode = static_cast<uint8_t>(response[1]);
    
    // 检查异常响应（功能码最高位为1表示异常）
    if (functionCode & 0x80) {
        uint8_t exceptionCode = static_cast<uint8_t>(response[2]);
        qWarning() << "Modbus异常响应! 功能码:" << QString::number(functionCode, 16) 
                   << "异常码:" << QString::number(exceptionCode, 16);
        return false;
    }
    
    if (functionCode != expectedFunction) {
        qWarning() << "功能码不匹配! 期望:" << expectedFunction << "实际:" << functionCode;
        return false;
    }
    
    // 5. 提取数据部分（去掉地址、功能码和CRC）
    outData = response.mid(2, response.size() - 4);
    
    qDebug() << "解析成功，数据部分:" << toHexString(outData);
    return true;
}

// ============================================================================
// 转换为十六进制字符串（用于调试）
// ============================================================================
QString ModbusProtocol::toHexString(const QByteArray& data) {
    QString result;
    for (int i = 0; i < data.size(); i++) {
        result += QString("%1").arg(static_cast<uint8_t>(data[i]), 2, 16, QChar('0')).toUpper();
        if (i < data.size() - 1) {
            result += " ";
        }
    }
    return result;
}

