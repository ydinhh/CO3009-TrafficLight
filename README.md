# CO3009 - Hệ thống đèn giao thông hai tuyến

Bài tập lớn môn Vi xử lý - Vi điều khiển, học kỳ 1 năm học 2026–2027.
Dự án dùng mạch XNUCLEO-F103RB (STM32F103RB), STM32CubeIDE và C/HAL.

Hệ thống có ba chế độ tự động, bằng tay và chỉnh thời gian. DHT20 đo nhiệt độ, độ ẩm để hiển thị trên LCD. Scheduler điều phối các tác vụ theo tick 10 ms, có thao tác cập nhật O(1) và hỗ trợ tác vụ one-shot.

## Cấu trúc repo

| Đường dẫn | Nội dung |
| --- | --- |
| `README.md` | Hướng dẫn làm việc, build và nạp |
| `.gitignore` | Bỏ qua đầu ra build và dữ liệu workspace |


## Phân công

| Thành viên | Phần việc | Nhánh |
| --- | --- | --- |
| Yi Ting | Tạo project, cấu hình GPIO và TIM2 ngắt 10 ms, viết scheduler và software timer, tích hợp `main.c` | `feature/cubeide-setup`, `feature/scheduler` |
| Tâm Như | Kiểm thử phần cứng, viết module nút nhấn chống dội, đèn giao thông, DHT20 và LCD, kiểm tra I2C | `feature/peripherals` |
| Minh Khôi | Thiết kế và viết `fsm_automatic`, `fsm_manual`, `fsm_tuning`, xử lý chuyển chế độ và trạng thái an toàn | `feature/traffic-fsm` |

## Build và nạp
