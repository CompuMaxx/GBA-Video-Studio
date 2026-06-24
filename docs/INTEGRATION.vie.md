# GBA Video Studio — Tích hợp dự án dịch ngược (Decompilation)

Hướng dẫn tích hợp cho các dự án dịch ngược (như **pokefirered** và **pokeemerald**).

## Bản trình diễn

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 Bản dịch

Hướng dẫn này có sẵn trong các ngôn ngữ sau:

<p align="center">
  <a href="../INTEGRATION.md">English</a> |
  <a href="INTEGRATION.spa.md">Español</a> |
  <a href="INTEGRATION.brp.md">Português (BR)</a> |
  <a href="INTEGRATION.fra.md">Français</a> |
  <a href="INTEGRATION.deu.md">Deutsch</a> |
  <a href="INTEGRATION.ita.md">Italiano</a> |
  <a href="INTEGRATION.por.md">Português</a> |
  <a href="INTEGRATION.nld.md">Nederlands</a> |
  <a href="INTEGRATION.pol.md">Polski</a><br>
  <a href="INTEGRATION.tur.md">Türkçe</a> |
  <a href="INTEGRATION.vie.md">Tiếng Việt</a> |
  <a href="INTEGRATION.ind.md">Bahasa Indonesia</a> |
  <a href="INTEGRATION.hin.md">हिन्दी</a> |
  <a href="INTEGRATION.rus.md">Русский</a> |
  <a href="INTEGRATION.jpn.md">日本語</a> |
  <a href="INTEGRATION.zhs.md">简体中文</a> |
  <a href="INTEGRATION.zht.md">繁體中文</a> |
  <a href="INTEGRATION.kor.md">한국어</a>
</p>

---

## Mục lục

1. [Các tệp cần thiết](#1-các-tệp-cần-thiết)
2. [Tích hợp mã](#2-tích-hợp-mã)
3. [Ví dụ thực hiện](#3-ví-dụ-thực-hiện)
4. [Cấu hình nâng cao](#4-cấu-hình-nâng-cao)
5. [Khắc phục sự cố](#5-khắc-phục-sự-cố)

---

## 1. Các tệp cần thiết

Sau khi mã hóa video bằng **GBA Video Studio**, bạn sẽ tìm thấy một thư mục `output/`. Hãy sao chép các tệp này vào cấu trúc dự án của bạn:

| Nguồn (`output/`) | Đích trong dự án của bạn |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **Lưu ý:** `video.h` và `graphics/video/` được tạo lại mỗi khi bạn thực hiện mã hóa mới; hãy luôn thay thế chúng. `video.c` chỉ cần sao chép một lần duy nhất.

---

## 2. Tích hợp mã

### 2.1 Header
Bao gồm tệp header trong các tệp `.c` nơi bạn cần điều khiển trình phát:

```c
#include "video.h"

```

### 2.2 API Điều khiển

Sử dụng các hàm sau để quản lý phát lại:

```c
// Khởi tạo và bắt đầu video. Gọi sau khi ResetTasks().
u8 VideoPlayer_Start(void);

// Trả về TRUE sau khi video kết thúc và tài nguyên đã được giải phóng.
bool8 VideoPlayer_IsDone(void);

// Dừng phát ngay lập tức và khôi phục trạng thái phần cứng.
void VideoPlayer_ForceStop(void);

```

---

## 3. Ví dụ thực hiện

Mô hình được khuyến nghị là quản lý trạng thái bên trong `gMain.state` trong callback của bạn:

```c
static void CB2_PlayVideo(void)
{
    switch (gMain.state)
    {
    case 0:
        ResetTasks();
        if (VideoPlayer_Start() != TASK_NONE)
            gMain.state++;
        break;
    case 1:
        RunTasks();
        if (VideoPlayer_IsDone())
            SetMainCallback2(CB2_YourNextScreen); // Màn hình tiếp theo
        break;
    }
}

```

---

## 4. Cấu hình nâng cao

### Phím bỏ qua (Skip)

Phím bỏ qua được xác định bởi cài đặt của bạn trong ứng dụng tại thời điểm mã hóa. Tuy nhiên, bạn có thể ghi đè cấu hình này theo cách thủ công bằng cách xác định `VIDEO_SKIP_KEY` trong tệp nguồn trước khi bao gồm `video.h` (bạn có thể sử dụng bitmask để kết hợp nhiều nút, ví dụ: `A_BUTTON | B_BUTTON | START_BUTTON`):

```c
// Trong tệp nguồn của bạn:
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

Để vô hiệu hóa hoàn toàn chức năng bỏ qua, hãy sử dụng `#define VIDEO_SKIP_KEY 0`.

---

## 5. Khắc phục sự cố

* **Lỗi: `undefined reference to VideoPlayer_Start`**
Đảm bảo rằng `src/video.c` đã được sao chép vào thư mục `src/` của dự án và hệ thống xây dựng (build system) đã bao gồm nó.
* **Lỗi: `cannot open graphics/video/video_data.bin`**
Xác minh rằng thư mục `graphics/video/` chứa tất cả các tệp được tạo bởi ứng dụng.
* **Âm thanh bị méo hoặc biến động âm lượng (ADPCM)**
Đảm bảo rằng `VideoPlayer_Start()` chỉ được gọi một lần khi bắt đầu chuỗi (mô hình `gMain.state` ở trên ngăn chặn nhiều lệnh gọi).
