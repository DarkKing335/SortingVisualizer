# Sorting Visualizer

Ứng dụng trực quan hóa các thuật toán sắp xếp được xây dựng bằng **C++** và **Qt 6 Widgets** với **CMake**, nâng cấp giao diện và cách vẽ cột để dễ quan sát và theo dõi hơn.

## Tính năng chính

- **6 thuật toán sắp xếp phổ biến:**
  - Bubble Sort
  - Selection Sort
  - Insertion Sort
  - Merge Sort
  - Quick Sort
  - Heap Sort
- **Hiển thị cột trực quan (`SortCanvas`):**
  - Cột mọc từ dưới lên trên nền tối (`#0F172A`), bo tròn góc trên, đổ màu gradient và có đường lưới ngang hỗ trợ so sánh độ cao.
  - Tự động điều chỉnh khoảng cách giữa các cột theo số lượng phần tử (`5–250` cột) và hiển thị giá trị số trên đầu cột khi cột đủ rộng.
  - Tự động co giãn mượt khi thay đổi kích thước cửa sổ, kể cả trong lúc đang chạy.
- **Chú thích màu trạng thái (Legend):**
  - **Default** (Xanh dương): Trạng thái mặc định
  - **Comparing** (Vàng hổ phách): Đang so sánh
  - **Swapping** (Đỏ hồng): Đang hoán đổi / dịch chuyển
  - **Pivot / Key** (Tím): Phần tử chốt hoặc phần tử đang xét
  - **Sorted** (Xanh ngọc): Đã nằm đúng vị trí
- **Điều khiển & Thống kê trực tiếp:**
  - Chạy **Sort**, tạm dừng/tiếp tục (**Pause / Resume**), dừng (**Stop**) và xáo trộn dữ liệu (**Shuffle**).
  - Thanh trượt điều chỉnh độ trễ (**Delay**: `1–500 ms`) có hiệu lực ngay cả khi thuật toán đang chạy.
  - Hiển thị độ phức tạp thuật toán, số lần **Comparisons**, số lần **Swaps** và trạng thái hiện tại.
- **Đa luồng (`QThread`):** Thuật toán chạy trên `SortWorker` ở luồng riêng giúp giao diện luôn mượt mà.

## Cấu trúc project

- `CMakeLists.txt`: Cấu hình build CMake với `Qt6` (`Core`, `Widgets`).
- `main.cpp`: Điểm vào ứng dụng, khởi tạo `QApplication` và `MainWindow`.
- `mainwindow.h` / `mainwindow.cpp` / `mainwindow.ui`: Giao diện điều khiển, bảng thống kê, legend và quản lý luồng `SortWorker`.
- `sortcanvas.h` / `sortcanvas.cpp`: Widget vẽ cột tùy chỉnh bằng `QPainter` (khử răng cưa, gradient, lưới ngang, nhãn số).
- `sortworker.h` / `sortworker.cpp`: Cài đặt 6 thuật toán sắp xếp, đếm thống kê và phát tín hiệu cập nhật giao diện theo từng bước.

## Yêu cầu & Build

- **Qt 6.5+** (`Core`, `Widgets`)
- **CMake 3.19+** và trình biên dịch C++ (MinGW / MSVC / GCC)

Mở `CMakeLists.txt` bằng **Qt Creator** hoặc build qua dòng lệnh:

```bash
cmake -B build
cmake --build build --parallel
```
