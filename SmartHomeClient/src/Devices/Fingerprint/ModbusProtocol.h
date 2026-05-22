#pragma once
#include <QByteArray>
#include <cstdint>

/**
 * @brief Modbus RTU协议封装类
 * 
 * Modbus RTU帧格式：
 * [设备地址(1字节)] [功能码(1字节)] [数据(N字节)] [CRC校验(2字节)]
 */
class ModbusProtocol {
public:
    ModbusProtocol();
    ~ModbusProtocol();
    
    // Modbus功能码定义
    enum FunctionCode {
        READ_COILS = 0x01,              // 读线圈状态
        READ_DISCRETE_INPUTS = 0x02,    // 读离散输入状态
        READ_HOLDING_REGISTERS = 0x03,  // 读保持寄存器
        READ_INPUT_REGISTERS = 0x04,    // 读输入寄存器
        WRITE_SINGLE_COIL = 0x05,       // 写单个线圈
        WRITE_SINGLE_REGISTER = 0x06,   // 写单个寄存器
        WRITE_MULTIPLE_COILS = 0x0F,    // 写多个线圈
        WRITE_MULTIPLE_REGISTERS = 0x10 // 写多个寄存器
    };
    
    /**
     * @brief 构建写单个寄存器命令（功能码0x06）
     * @param deviceAddress 设备地址（1-247）
     * @param registerAddress 寄存器地址
     * @param value 要写入的值
     * @return 完整的Modbus RTU帧
     */
    QByteArray buildWriteSingleRegister(uint8_t deviceAddress, 
                                        uint16_t registerAddress, 
                                        uint16_t value);
    
    /**
     * @brief 构建写单个线圈命令（功能码0x05）
     * @param deviceAddress 设备地址
     * @param coilAddress 线圈地址
     * @param state true=ON(0xFF00), false=OFF(0x0000)
     * @return 完整的Modbus RTU帧
     */
    QByteArray buildWriteSingleCoil(uint8_t deviceAddress, 
                                   uint16_t coilAddress, 
                                   bool state);
    
    /**
     * @brief 构建读保持寄存器命令（功能码0x03）
     * @param deviceAddress 设备地址
     * @param startAddress 起始寄存器地址
     * @param quantity 要读取的寄存器数量
     * @return 完整的Modbus RTU帧
     */
    QByteArray buildReadHoldingRegisters(uint8_t deviceAddress, 
                                         uint16_t startAddress, 
                                         uint16_t quantity);
    
    /**
     * @brief 构建写多个寄存器命令（功能码0x10）
     * @param deviceAddress 设备地址
     * @param startAddress 起始寄存器地址
     * @param values 要写入的值数组
     * @return 完整的Modbus RTU帧
     */
    QByteArray buildWriteMultipleRegisters(uint8_t deviceAddress, 
                                          uint16_t startAddress, 
                                          const QVector<uint16_t>& values);
    
    /**
     * @brief 解析Modbus响应帧
     * @param response 接收到的响应数据
     * @param expectedAddress 期望的设备地址
     * @param expectedFunction 期望的功能码
     * @param outData 输出：解析出的数据部分（不含地址、功能码和CRC）
     * @return true=解析成功, false=解析失败
     */
    bool parseResponse(const QByteArray& response, 
                      uint8_t expectedAddress,
                      uint8_t expectedFunction,
                      QByteArray& outData);
    
    /**
     * @brief 计算CRC-16校验码（Modbus标准）
     * @param data 要计算CRC的数据
     * @return CRC-16校验码
     */
    static uint16_t calculateCRC(const QByteArray& data);
    
    /**
     * @brief 验证Modbus帧的CRC校验
     * @param frame 完整的Modbus帧（含CRC）
     * @return true=校验通过, false=校验失败
     */
    static bool verifyCRC(const QByteArray& frame);
    
    /**
     * @brief 将QByteArray转换为十六进制字符串（用于调试）
     * @param data 字节数组
     * @return 十六进制字符串，如 "01 06 00 10 00 7B"
     */
    static QString toHexString(const QByteArray& data);
    
private:
    /**
     * @brief 添加CRC校验到帧末尾
     * @param frame 不含CRC的帧数据
     * @return 添加CRC后的完整帧
     */
    QByteArray appendCRC(const QByteArray& frame);
};

