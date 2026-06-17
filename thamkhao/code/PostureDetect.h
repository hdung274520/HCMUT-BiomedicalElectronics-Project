#ifndef POSTURE_DETECT_H
#define POSTURE_DETECT_H

#include <math.h>

// Ngưỡng phát hiện sai tư thế
const float THRESHOLD_UPPER = 10.0;
const float THRESHOLD_LOWER = 10.0;
const float THRESHOLD_CURVE = 5.0;

/*
  Hàm phát hiện sai tư thế

  Tham số:
  - upper_current: góc hiện tại của MPU6050 lưng trên
  - lower_current: góc hiện tại của MPU6050 lưng dưới
  - curve_current: độ lệch tương quan hiện tại giữa lưng dưới và lưng trên

  - upper_ref: góc chuẩn của MPU6050 lưng trên sau hiệu chuẩn
  - lower_ref: góc chuẩn của MPU6050 lưng dưới sau hiệu chuẩn
  - curve_ref: độ lệch tương quan chuẩn sau hiệu chuẩn

  Trả về:
  - true  : sai tư thế
  - false : đúng tư thế
*/

bool detectWrongPosture(
    float upper_current,
    float lower_current,
    float curve_current,
    float upper_ref,
    float lower_ref,
    float curve_ref
) {
    float abs_upper_current = fabs(upper_current - upper_ref);
    float abs_lower_current = fabs(lower_current - lower_ref);
    float abs_curve_current = fabs(curve_current - curve_ref);

    if (abs_upper_current > THRESHOLD_UPPER ||
        abs_lower_current > THRESHOLD_LOWER ||
        abs_curve_current > THRESHOLD_CURVE) {
        return true;    // Sai tư thế
    }

    return false;       // Đúng tư thế
}

#endif