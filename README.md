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

1. Trong STM32CubeIDE, chọn **File → Import → General → Existing Projects into Workspace** và chọn thư mục chứa `.project` và `btl.ioc`.
2. Chọn **Project → Build Project**. Để nạp lên XNUCLEO-F103RB qua ST-LINK, dùng **Run → Debug As → STM32 C/C++ Application**, rồi Resume nếu debugger dừng ở `main()`.
3. Kiểm tra khi khởi động hai tuyến cùng đỏ khoảng 2 giây, sau đó luân phiên xanh 3 giây, vàng 2 giây. Thử chế độ bằng tay, chỉnh thời gian và xác nhận LCD đọc được DHT20.

## Tích hợp TIM2 và scheduler

- Giữ clock HSI 8 MHz, APB1 chia 1. TIM2 dùng PSC 7999, ARR 9 và bật TIM2 global interrupt, cho tick 10 ms. SysTick vẫn phục vụ HAL. I2C1 dùng PB8/PB9 remap, 100 kHz.
- Ngắt TIM2 gọi `SCH_Update()`, chỉ tăng tick nên O(1). Danh sách delta sắp theo thời điểm chạy và được xử lý trong main. Task định kỳ giữ mốc chu kỳ và bỏ qua các lần đã lỡ khi main bị trễ.
- Ba task 10 ms chạy theo thứ tự software timer, quét nút, điều phối FSM. `SCH_Add_Task` nhận tick. `setTimer` nhận ms, làm tròn lên đến tick gần nhất và dùng 0 để hủy. `isTimerExpired` đọc và xóa cờ timeout.
- DHT20 bắt đầu đo mỗi 2 giây. Một one-shot đọc kết quả sau khoảng 90 ms, thử lại nếu cảm biến còn bận. Mất dữ liệu cảm biến không dừng FSM.
