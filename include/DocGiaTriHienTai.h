#ifndef DOC_GIA_TRI_HIEN_TAI_H
#define DOC_GIA_TRI_HIEN_TAI_H

#include <Arduino.h>
#include "LayGiaTriNguong.h"

/*
    Hàm đọc giá trị hiện tại của 2 MPU6050

    Trả về qua tham chiếu:
    - upper_current: góc hiện tại của MPU6050 lưng trên
    - lower_current: góc hiện tại của MPU6050 lưng dưới
    - curve_current: độ lệch tương quan hiện tại

    Công thức:
    - curve_current = lower_current - upper_current

    Giá trị trả về của hàm:
    - true  : đọc dữ liệu thành công
    - false : lỗi đọc một trong hai MPU6050
*/

bool docGiaTriHienTai(
    float &upper_current,
    float &lower_current,
    float &curve_current
) {
    bool upperOK = readMPUAngle(MPU_UPPER_ADDR, upper_current);
    bool lowerOK = readMPUAngle(MPU_LOWER_ADDR, lower_current);

    if (!upperOK || !lowerOK) {
        return false;
    }

    curve_current = lower_current - upper_current;

    return true;
}

#endif