# Dự án ESP32 - DTYS

Dự án này được thiết lập để sử dụng với **PlatformIO**.

## Cấu trúc thư mục
- `src/`: Chứa mã nguồn chính (`main.cpp`).
- `include/`: Chứa các file header (`.h`).
- `lib/`: Chứa các thư viện riêng của dự án.
- `platformio.ini`: File cấu hình quan trọng nhất.

## Cách sử dụng
1. Mở thư mục này bằng **VS Code**.
2. Cài đặt extension **PlatformIO IDE** (nếu chưa có).
3. Kết nối ESP32 vào máy tính.
4. Nhấn biểu tượng mũi tên (→) ở thanh trạng thái phía dưới để **Build & Upload**.
5. Nhấn biểu tượng ổ cắm điện để mở **Serial Monitor** (tốc độ 115200).

## Cấu hình mặc định
- **Board:** ESP32 Dev Module
- **Framework:** Arduino
- **Baudrate:** 115200
