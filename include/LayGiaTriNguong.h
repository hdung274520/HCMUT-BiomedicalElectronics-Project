#ifndef LAY_GIA_TRI_NGUONG_H
#define LAY_GIA_TRI_NGUONG_H

#include <Arduino.h>
#include <Wire.h>
#include <math.h>

// Địa chỉ I2C của 2 MPU6050
// MPU6050 thứ nhất: AD0 nối GND -> 0x68
// MPU6050 thứ hai : AD0 nối VCC -> 0x69
#define MPU_UPPER_ADDR 0x68
#define MPU_LOWER_ADDR 0x69

#define MPU_PWR_MGMT_1 0x6B
#define MPU_ACCEL_XOUT_H 0x3B

// Khởi động MPU6050
bool initMPU6050(uint8_t address) {
    Wire.beginTransmission(address);
    Wire.write(MPU_PWR_MGMT_1);
    Wire.write(0x00);   // Wake up MPU6050
    return (Wire.endTransmission() == 0);
}

// Đọc raw accelerometer từ MPU6050
bool readAccelRaw(uint8_t address, int16_t &ax, int16_t &ay, int16_t &az) {
    Wire.beginTransmission(address);
    Wire.write(MPU_ACCEL_XOUT_H);

    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    Wire.requestFrom(address, (uint8_t)6);

    if (Wire.available() < 6) {
        return false;
    }

    ax = (Wire.read() << 8) | Wire.read();
    ay = (Wire.read() << 8) | Wire.read();
    az = (Wire.read() << 8) | Wire.read();

    return true;
}

// Tính góc nghiêng theta từ accelerometer
float calculateThetaFromAccel(int16_t ax, int16_t ay, int16_t az) {
    float Ax = (float)ax;
    float Ay = (float)ay;
    float Az = (float)az;

    float theta = atan2(-Ax, sqrt(Ay * Ay + Az * Az)) * 180.0 / PI;

    return theta;
}

// Đọc góc hiện tại từ 1 MPU6050
bool readMPUAngle(uint8_t address, float &angle) {
    int16_t ax, ay, az;

    if (!readAccelRaw(address, ax, ay, az)) {
        return false;
    }

    angle = calculateThetaFromAccel(ax, ay, az);

    return true;
}

/*
    Hàm lấy giá trị ngưỡng / giá trị chuẩn sau hiệu chỉnh tư thế

    Tham số trả về:
    - upper_ref: góc chuẩn của MPU6050 lưng trên
    - lower_ref: góc chuẩn của MPU6050 lưng dưới
    - curve_ref: giá trị tương quan chuẩn giữa lưng dưới và lưng trên

    Công thức:
    - curve_ref = lower_ref - upper_ref

    Mặc định:
    - Lấy mẫu trong 5000 ms
    - Mỗi mẫu cách nhau 20 ms
*/
bool layGiaTriNguong(
    float &upper_ref,
    float &lower_ref,
    float &curve_ref,
    unsigned long calibrationTimeMs = 5000,
    unsigned long sampleDelayMs = 20
) {
    float sumUpper = 0.0;
    float sumLower = 0.0;
    unsigned long sampleCount = 0;

    unsigned long startTime = millis();

    while (millis() - startTime < calibrationTimeMs) {
        float upperAngle = 0.0;
        float lowerAngle = 0.0;

        bool upperOK = readMPUAngle(MPU_UPPER_ADDR, upperAngle);
        bool lowerOK = readMPUAngle(MPU_LOWER_ADDR, lowerAngle);

        if (upperOK && lowerOK) {
            sumUpper += upperAngle;
            sumLower += lowerAngle;
            sampleCount++;
        }

        delay(sampleDelayMs);
    }

    if (sampleCount == 0) {
        return false;
    }

    upper_ref = sumUpper / sampleCount;
    lower_ref = sumLower / sampleCount;
    curve_ref = lower_ref - upper_ref;

    return true;
}

#endif