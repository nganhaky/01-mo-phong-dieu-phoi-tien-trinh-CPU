# Bài tập lớn môn Cấu trúc dữ liệu và Giải thuật - Đề tài 01: Mô phỏng điều phối tiến trình CPU

Toàn bộ chương trình được viết thuần C++ trong 1 tệp nguồn duy nhất `main.cpp` (`using namespace std;`, chỉ dùng đúng **6 thư viện cơ bản nhất**: `<iostream>`, `<fstream>`, `<iomanip>`, `<string>`, `<vector>`, `<limits>` - không dùng thư viện hệ điều hành hay cấu trúc phức tạp, chạy thẳng trên Dev-C++, Code::Blocks, VS Code hoặc `g++`).

## 1. Chức năng

- Đọc dữ liệu từ tệp hoặc nhập từ bàn phím, lưu dữ liệu vừa nhập ra tệp.
- Kiểm tra mã trùng, thời điểm đến âm, thời lượng và lượng tử không dương, sai định dạng hoặc số dòng.
- Hiển thị Gantt, bảng chỉ số từng tiến trình, bảng so sánh ba thuật toán.
- Thay đổi lượng tử, thử nhiều giá trị q và phân tích thay đổi từ FCFS sang RR.
- Kiểm tra tính hợp lệ của lịch và chạy bộ kiểm thử tự động.

Mỗi tiến trình có một đợt sử dụng CPU. Mô phỏng bỏ qua I/O và chi phí chuyển tiến trình.

## 2. Cấu trúc thư mục

```
.
├── main.cpp
├── 01_CPU/
│   ├── README.txt
│   ├── sample.txt, single.txt, idle.txt, tie.txt
│   ├── cpu10.txt, cpu100.txt, cpu1000.txt
│   ├── invalid.txt
│   └── expected.csv
├── tests/
│    └── custom_cases/              # Bộ kiểm thử xây dựng (thường, biên, lỗi)
│        ├── equal_burst.txt        # Thời lượng bằng nhau (ca cải tiến không vượt FCFS)
│        ├── interleaved.txt        # Tiến trình ngắn - dài xen kẽ
│        ├── starvation_stress.txt  # Kiểm tra chống starvation
│        ├── err_dup_pid.txt        # 1
│        ├── err_missing_rows.txt   # 2
│        ├── err_neg_arrival.txt    # 3
│        ├── err_neg_quantum.txt    # 4
│        └── err_zero_burst.txt     # 5 ca dữ liệu lỗi đầu vào
└── README.md
```

## 3. Hướng dẫn biên dịch và chạy

Dùng g++ hỗ trợ C++17. Mở PowerShell tại thư mục chứa main.cpp và các thư mục dữ liệu.

```powershell
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o main.exe
```

*(Hoặc mở trực tiếp `main.cpp` trong Dev-C++ / Code::Blocks với chuẩn C++11 trở lên rồi nhấn Compile & Run.)*

### Các cách chạy

```powershell
# 1. Chế độ Menu tương tác
.\main.exe

# 2. Chạy kiểm thử toàn bộ 01_CPU (đối chiếu expected.csv) + bộ tự tạo + ca lỗi + đa lượng tử
.\main.exe --test

# 3. Phân tích chi tiết 1 tệp dữ liệu cụ thể (Gantt + bảng chỉ số + so sánh 3 thuật toán + FCFS->RR)
.\main.exe --file 01_CPU/sample.txt
.\main.exe --file tests/custom_cases/interleaved.txt
```

Hiển thị đầy đủ Gantt và bảng khi chạy một tệp

```powershell
.\main.exe --full --file 01_CPU/cpu10.txt
```

Các đường dẫn tương đối được tính từ thư mục đang chạy. Chế độ --file nhận đường dẫn trực tiếp.

### Menu tương tác

| Chọn | Chức năng |
| --- | --- |
| 1 | Đọc tệp trong 01_CPU (nhập tên như sample.txt hoặc để trống để mở dữ liệu mẫu). |
| 2 | Nhập tiến trình từ bàn phím và tùy chọn lưu ra tệp. |
| 3 | Đổi lượng tử q. |
| 4 | Chạy ba thuật toán, xem Gantt, bảng và phân tích FCFS so với RR. |
| 5 | Thử nhiều lượng tử, ví dụ 2 4 8. |
| 6 | Chạy bộ kiểm thử tự động. |
| 7 | Bật hoặc tắt hiển thị đầy đủ. |
| 0 | Thoát. |

## 4. Định dạng dữ liệu

Dòng đầu là n q, với n là số tiến trình và q là lượng tử. Mỗi dòng tiếp theo là PID A B, trong đó A là thời điểm đến và B là thời lượng CPU.

```text
2 2
P1 0 5
P2 1 2
```

Điều kiện n > 0, q > 0, A >= 0, B > 0. PID phải duy nhất. Chương trình bỏ qua dòng trống.

## 5. Thuật toán và cấu trúc dữ liệu

### FCFS

Hàm runFCFS sắp xếp theo thời điểm đến bằng Merge Sort tự cài đặt. Khi bằng thời điểm đến, giữ thứ tự trong tệp. Tiến trình chạy đến khi hoàn thành. Tiến trình ngắn có thể phải chờ tiến trình dài.

### Round Robin

Hàm runRoundRobin dùng hàng đợi liên kết ReadyQueue. Mỗi lượt chạy min(q, thời lượng còn lại). Tiến trình mới đến, kể cả đến đúng cuối lượt, được đưa vào hàng đợi trước tiến trình vừa hết lượng tử. Nếu không có tiến trình sẵn sàng, CPU ở trạng thái IDLE đến lần đến tiếp theo.

### RR-HRRN

Hàm runRRHRRN chọn tiến trình sẵn sàng có tỷ số đáp ứng động cao nhất ở mỗi lần cấp CPU, sau đó chạy tối đa q. Đây là biến thể kết hợp chia lượt với ưu tiên theo tỷ số đáp ứng.

- $W_i(t) = (t - A_i) - (B_i - rem_i)$ là thời gian chờ tích lũy.
- $R_i(t) = 1 + W_i(t) / rem_i$ (với rem_i là thời lượng còn lại).
- Khi bằng tỷ số, ưu tiên thời lượng còn lại nhỏ hơn, rồi thời điểm đến sớm hơn, rồi thứ tự đầu vào.

Ưu tiên tăng theo thời gian chờ giúp giảm nguy cơ trì hoãn. Việc chọn lại bằng cách duyệt danh sách làm tăng chi phí tính toán. Cần theo dõi thời gian chờ lớn nhất và thời gian đáp ứng khi đánh giá.

### Độ phức tạp

Gọi $n$ là số tiến trình và $D = \sum_{i=1}^{n} \lceil B_i / q \rceil$ là tổng số lượt cấp phát CPU:

| Thuật toán | Cấu trúc dữ liệu chính | Độ phức tạp thời gian | Độ phức tạp bộ nhớ |
| :--- | :--- | :--- | :--- |
| **FCFS** | Mảng động sắp xếp ổn định | $O(n \log n)$ | $O(n)$ |
| **Round Robin (RR)** | `ReadyQueue` (danh sách liên kết tự cài đặt) | $O(n \log n + D)$ | $O(n + D)$ |
| **ham cai tien(Cải tiến)** | Danh sách tiến trình sẵn sàng + tỷ số đáp ứng động | $O(n \log n + D \cdot n)$ | $O(n + D)$ |

Khâu kiểm tra PID trùng dùng duyệt danh sách nên có thể mất $O(n²)$. Chi phí in kết quả phụ thuộc lượng dữ liệu hiển thị.

## 6. Chỉ số và ví dụ

Gọi S là thời điểm chạy lần đầu, C là thời điểm hoàn thành.

| Chỉ số | Công thức |
| --- | --- |
| Turnaround | C - A |
| Waiting | C - A - B |
| Response | S - A |

Với sample.txt, q = 2, lịch mong đợi của FCFS và RR

```
FCFS: 0 -- P1 -- 5 -- P2 -- 7
RR:   0 -- P1 -- 2 -- P2 -- 4 -- P1 -- 7
```

| Thuật toán | PID | C | Waiting | Response | Turnaround |
| --- | --- | ---: | ---: | ---: | ---: |
| FCFS | P1 | 5 | 0 | 0 | 5 |
| FCFS | P2 | 7 | 4 | 4 | 6 |
| RR | P1 | 7 | 2 | 0 | 7 |
| RR | P2 | 4 | 1 | 1 | 3 |

Waiting trung bình lần lượt là 2 và 1,5. Chương trình đếm lần đổi sang PID khác, không tính lần cấp CPU đầu tiên. IDLE không đặt lại PID trước đó.

## 7. Kiểm thử và so sánh

Toàn bộ 7 bộ dữ liệu hợp lệ trong `01_CPU/` khớp chính xác `01_CPU/expected.csv` (sai số `< 1e-9`) và toàn bộ 6 ca lỗi đều bị từ chối rõ ràng.

| Bộ dữ liệu | $n$ | $q$ | FCFS AvgWT | RR AvgWT | **RR-HRRN AvgWT** | FCFS AvgRT | RR AvgRT | **RR-HRRN AvgRT** | MaxWT (F / R / **I**) | Switches (R / **I**) | `expected.csv` |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :---: | :---: | :---: |
| `sample` | 2 | 2 | 2.000 | 1.500 | **1.500** | 2.000 | 0.500 | **0.500** | 4 / 2 / **2** | 2 / **2** | MATCH |
| `single` | 1 | 1 | 0.000 | 0.000 | **0.000** | 0.000 | 0.000 | **0.000** | 0 / 0 / **0** | 0 / **0** | MATCH |
| `tie` | 3 | 2 | 2.667 | 3.333 | **2.000** | 2.667 | 1.333 | **2.000** | 4 / 4 / **4** | 4 / **2** | MATCH |
| `idle` | 2 | 2 | 0.000 | 0.000 | **0.000** | 0.000 | 0.000 | **0.000** | 0 / 0 / **0** | 1 / **1** | MATCH |
| `cpu10` | 10 | 4 | 46.700 | 65.300 | **37.100** | 46.700 | 13.100 | **35.900** | 95 / 99 / **95** | 34 / **10** | MATCH |
| `cpu100` | 100 | 4 | 368.280 | 494.240 | **259.330** | 368.280 | 134.200 | **259.280** | 786 / 868 / **809** | 308 / **101** | MATCH |
| `cpu1000` | 1000 | 4 | 3657.579 | 4877.698 | **2505.975** | 3657.579 | 1412.142 | **2505.967** | 7410 / 8645 / **7812** | 2984 / **1002** | MATCH |
| `interleaved` *(tự tạo)* | 10 | 4 | 43.000 | 24.100 | **15.000** | 43.000 | 9.500 | **8.600** | 76 / 60 / **60** | 26 / **12** | CUSTOM |
| `starvation_stress` *(tự tạo)* | 21 | 4 | 23.810 | 15.048 | **10.000** | 23.810 | 12.190 | **7.429** | 25 / 60 / **54** | 26 / **24** | CUSTOM |
| `equal_burst` *(tự tạo)* | 8 | 4 | 35.000 | 63.000 | **36.500** | 35.000 | 14.000 | **32.750** | 70 / 70 / **70** | 23 / **10** | CUSTOM |

### Nhận xét khi nào cải tiến có ích và khi nào chưa hiệu quả

- **Hiệu quả rõ rệt**: Trên nhóm tiến trình ngắn–dài xen kẽ (`interleaved`), RR-HRRN giảm `AvgWT` **65,1%** so với FCFS và **37,8%** so với RR, giảm `AvgRT` thấp hơn cả hai thuật toán gốc, giảm **53,8%** số lần đổi tiến trình so với RR và giữ `MaxWT` không tăng. Trên `cpu10`/`cpu100`/`cpu1000`, giảm `AvgWT` **20,6%–31,5%** so với FCFS và **43,2%–48,6%** so với RR, giảm **66%–70%** số lần đổi tiến trình so với RR, đồng thời giữ `MaxWT` luôn thấp hơn RR.
- **Chưa hiệu quả / đánh đổi**: Trên tập có thời lượng chạy bằng nhau (`equal_burst`), RR-HRRN (`36,5`) không tốt hơn FCFS (`35,0`) dù vẫn vượt xa RR (`63,0`); trên tập lớn đồng đều (`cpu100`, `cpu1000`), `AvgRT` của RR-HRRN cao hơn RR thuần; và thuật toán đòi hỏi biết/ước lượng trước `Burst`.

## 8. Phân công

| Nhiệm vụ | Thành viên | Công việc |
| --- | --- | --- |
|  | A38555 Nguyễn Phúc Thịnh |  |
| NV1 | A53187 Tống Trang Trà | Đọc và kiểm tra dữ liệu, FCFS, tính chỉ số |
| NV2 | A53302 Trần Đức Huy | Round Robin, hàng đợi và lượng tử |
| NV3, NV4 | A52695 Lê Ngân Hà | Phân tích hạn chế, cài đặt hàm cải tiến và đánh giá; Giao diện console, Gantt, kiểm thử và bảng so sánh |
