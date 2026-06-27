<p align="center"><img width="1584" height="594" src="../assets/readme/banner.png" alt="GBA Video Studio" /></p>
<div align="center">
  <a href="https://discord.gg/wsFFExCWFu"><img src="https://img.shields.io/discord/1073012182264066099" alt="Discord"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue" alt="Nền tảng">
  <img src="https://img.shields.io/badge/python-3.8%2B-blue" alt="Python">
  <img src="https://img.shields.io/badge/license-GPL--3.0-green" alt="Giấy phép">
</div>

## GBA Video Studio

**GBA Video Studio** là ứng dụng máy tính để chuyển đổi và phát video trên **Game Boy Advance**. Nó chuyển đổi bất kỳ tệp video nào thành ROM `.gba` có thể phát trực tiếp trên phần cứng hoặc trình giả lập, với trình chỉnh sửa trực quan đầy đủ để cắt, xem trước và cấu hình mọi tham số mã hóa.

> ⚠️ Được thiết kế cho các nhà phát triển GBA và người hack ROM cần kiểm soát chính xác việc mã hóa video cho phần cứng GBA.

---

## 🌐 Bản dịch

README này có sẵn bằng các ngôn ngữ sau:

<p align="center">
  <a href="../README.md">English</a> | <a href="README.spa.md">Español</a> | <a href="README.brp.md">Português (BR)</a> | <a href="README.fra.md">Français</a> | <a href="README.deu.md">Deutsch</a> | <a href="README.ita.md">Italiano</a> | <a href="README.por.md">Português</a> | <a href="README.nld.md">Nederlands</a> | <a href="README.pol.md">Polski</a><br>
  <a href="README.tur.md">Türkçe</a> | <a href="README.vie.md">Tiếng Việt</a> | <a href="README.ind.md">Bahasa Indonesia</a> | <a href="README.hin.md">हिन्दी</a> | <a href="README.rus.md">Русский</a> | <a href="README.jpn.md">日本語</a> | <a href="README.zhs.md">简体中文</a> | <a href="README.zht.md">繁體中文</a> | <a href="README.kor.md">한국어</a>
</p>

---

## ✨ Tính năng

- **Chuyển đổi video sang GBA**
  - Chuyển đổi bất kỳ tệp video nào thành ROM GBA có thể phát.
  - Không gian màu YUV444 với nén sách mã VQ theo GOP.
  - Làm nhiễu Floyd-Steinberg tùy chọn để giảm hiện tượng banding.
  - Letterbox, kéo giãn hoặc cắt tùy chỉnh trước khi mã hóa.

- **Trình chỉnh sửa trực quan**
  - Tải và xem trước bất kỳ tệp video nào với điều khiển phát lại đầy đủ.
  - Đặt điểm đánh dấu bắt đầu/kết thúc để chỉ mã hóa phạm vi được chọn.
  - Xem trước đầu ra GBA theo thời gian thực (240×160) với letterbox và cắt áp dụng.

- **Hồ sơ mã hóa (cài đặt sẵn)**
  - Sáu cài đặt sẵn tích hợp: Mặc định, Cân bằng, Chất lượng Cao, FPS Thấp, Mã hóa Nhanh, Không Âm thanh.
  - Lưu, tải lại và quản lý cài đặt sẵn tùy chỉnh của người dùng.
  - Kiểm soát tham số đầy đủ: FPS, kích thước sách mã, số lần lặp K-means, khoảng cách I-frame, bù trừ chuyển động và hơn thế nữa.

- **Hỗ trợ âm thanh**
  - **PCM**: Mono có dấu 8-bit, bất kỳ tốc độ mẫu nào 6500–44100 Hz. Hỗ trợ tìm kiếm đầy đủ.
  - **ADPCM**: IMA ADPCM 4-bit (~nhỏ hơn 50%), được căn chỉnh theo tốc độ thân thiện với GBA. Tìm kiếm bị vô hiệu hóa.
  - Điều chỉnh âm lượng và chế độ không âm thanh.

- **Tích hợp với dự án giải nén**
  - Xuất `video.c`, `video.h` và tài nguyên nhị phân sẵn sàng sử dụng cho các dự án pret (pokefirered, pokeemerald, v.v.).
  - Phím bỏ qua có thể cấu hình (`VIDEO_SKIP_KEY`).
  - Xem [`INTEGRATION.vie.md`](INTEGRATION.vie.md) để biết các bước tích hợp.

- **Giao diện đa ngôn ngữ**
  - Hỗ trợ 18 ngôn ngữ. Ngôn ngữ có thể được thay đổi trong thời gian chạy mà không cần khởi động lại.

- **Hành động sau xuất**
  - Tùy chọn tắt máy, ngủ, ngủ đông, khóa, đăng xuất hoặc thoát sau khi hoàn tất mã hóa.

---

## 🖼️ Ảnh chụp màn hình

<p align="center"><img width="1104" height="806" src="../assets/readme/vie_interface.png" alt="Hình ảnh" /></p>

<p align="center"><img width="1071" height="798" src="../assets/readme/result.png" alt="Hình ảnh" /></p>

---

## 🔄 Cách hoạt động

Đường ống chuyển đổi được tối ưu hóa cho mã hóa video hiệu suất cao, tận dụng xử lý song song và ánh xạ bộ nhớ (`memmap`) để xử lý các tệp video nặng mà không tích tụ RAM.

```mermaid
flowchart TD
    A([input.mp4]) --> B[1. Tiền mã hóa FFmpeg]
    B --> C[2. Trích xuất Khung hình]
    C --> D[3. Xử lý GOP Song song]
    D --> E[4. Mã hóa Khung hình Song song]
    E --> F[5. Trích xuất và Điều chỉnh Âm thanh]
    F --> G[6. Xây dựng devkitPro]
    G --> H([GBA_Video.gba])

    style A fill:#2d3748,stroke:#4a5568,stroke-width:2px,color:#fff
    style H fill:#2b6cb0,stroke:#3182ce,stroke-width:2px,color:#fff
    classDef steps fill:#1a202c,stroke:#2d3748,stroke-width:1px,color:#e2e8f0;
    class B,C,D,E,F,G steps;
```

### 🛠️ Chi tiết Đường ống

#### 1. Tiền mã hóa FFmpeg

* **Hình học:** Cắt tùy chọn $\rightarrow$ thay đổi kích thước bắt buộc thành **240×160** (hỗ trợ letterbox hoặc kéo giãn).
* **Thời gian:** Chuyển đổi tốc độ khung hình thành các mục tiêu FPS gốc của GBA chính xác.
* **Cắt:** Tìm kiếm dòng thời gian chính xác thông qua các tham số thời gian bắt đầu tùy chọn.

#### 2. Trích xuất Khung hình và Quản lý Màu sắc

* **Không gian Màu:** Được trích xuất trực tiếp vào không gian màu **YUV444**.
* **Làm nhiễu:** Khuếch tán lỗi không gian **Floyd-Steinberg** tùy chọn để thể hiện màu 15-bit tối ưu.
* **Dấu chân Bộ nhớ:** Các khung hình được truyền trực tiếp vào ma trận `memmap` được hỗ trợ bởi đĩa, đảm bảo **0% tích tụ RAM** ngay cả trên video dài hàng giờ.

#### 3. Xử lý GOP (Nhóm Hình ảnh) `Song song`

* **Phân đoạn:** Video được cắt thành các GOP độc lập bao gồm một **I-frame** theo sau là nhiều **P-frame**.
* **Lượng tử hóa:** Huấn luyện sách mã VQ (Lượng tử hóa Véc-tơ) được bản địa hóa theo GOP bằng thuật toán phân cụm **K-means**.
* **Tối ưu hóa:** Các sách mã được tự động sắp xếp theo tần suất sử dụng cấu trúc để giảm thiểu chi phí đánh chỉ mục.

#### 4. Mã hóa Khung hình `Song song`

* **I-frame:** Được mã hóa bằng dữ liệu không gian toàn khung hình kết hợp với sách mã VQ cục bộ.
* **P-frame:** Nén tạm thời chỉ lưu trữ các khối delta (vùng đã thay đổi) và véc-tơ chuyển động so với khung hình trước đó.

#### 5. Trích xuất và Khả năng Thích ứng Âm thanh

* **Chế độ PCM:** Âm thanh mono có dấu 8-bit không nén, sắc nét ở tốc độ mẫu bạn chọn.
* **Chế độ ADPCM:** Âm thanh IMA ADPCM 4-bit được nén, được căn chỉnh toán học với tốc độ phát thân thiện với GBA gần nhất để tránh giật do lấy mẫu lại.

#### 6. Biên dịch

* Trình biên dịch tài nguyên đóng gói video đã mã hóa, tệp nhị phân âm thanh và các thành phần động cơ phát lại.
* Tự động gọi **devkitPro / make** để liên kết mọi thứ thành một ROM `GBA_Video.gba` độc lập, tương thích với phần cứng.

---

## 📊 Tham số Mã hóa

### Video

| Tham số | Mặc định | Phạm vi | Hiệu ứng |
|---|---|---|---|
| FPS Mục tiêu | 9.9546 | 5.97 – 14.93 | Cao hơn = mượt hơn, tệp lớn hơn |
| Khoảng cách I-frame | 60 | 1–999 | Ngắn hơn = tìm kiếm tốt hơn, tệp lớn hơn |
| Ngưỡng Chênh lệch | 2.5 | 0.0–50.0 | Thấp hơn = sắc nét hơn, tệp lớn hơn |
| Ngưỡng Phương sai | 10.0 | 0.0–100.0 | Phân tách khối phẳng so với khối có kết cấu |
| Dự phòng Màu | 10.0 | 0.0–100.0 | Khoảng cách dự phòng cho khối phẳng |
| Ngưỡng Bắt buộc I | 0.7 | 0.0–1.0 | Độ nhạy I-frame thay đổi cảnh |
| Kích thước Sách Mã | 256 | 2–256 | Lớn hơn = chất lượng tốt hơn |
| Số lần lặp K-means | 200 | 1–2000 | Nhiều hơn = chất lượng tốt hơn, chậm hơn |
| Trọng số I-frame | 3 | 1–10 | Trọng số khối I-frame trong phân cụm |
| Ngưỡng Chuyển động | 6 | 0–16 | Số khối con 2×2 tối đa được cập nhật mỗi khối MC 8×8 |
| Làm nhiễu | bật | bật/tắt | Floyd-Steinberg, chênh lệch kích thước không đáng kể |
| Bù trừ Chuyển động | bật | bật/tắt | Tắt để mã hóa nhanh hơn, P-frame lớn hơn |

### Âm thanh

| Tham số | Mặc định | Phạm vi |
|---|---|---|
| Định dạng | PCM | PCM / ADPCM |
| Tốc độ Mẫu | 18157 Hz | 6500–44100 Hz |
| Âm lượng | 100% | 0–200% |

### Giá trị FPS gốc của GBA

| FPS | Trường hợp sử dụng |
|-----|----------|
| 5.9727 | Kích thước tối thiểu |
| 6.6364 | Rất nhỏ gọn |
| 7.4659 | Nhỏ gọn |
| 8.5325 | Trung bình |
| **9.9546** | **Mặc định — cân bằng tốt nhất** |
| 11.9455 | Chuyển động mượt |
| 14.9319 | Tối đa (nội dung chuyển động cao) |

---

## 📦 Tham khảo Kích thước Tệp

| FPS | Video/phút | PCM 18157 Hz | ADPCM 18157 Hz | Không âm thanh |
|-----|-----------|--------------|----------------|----------|
| 14.9319 | ~6.0 MB | ~6.9 MB | ~6.5 MB | ~6.0 MB |
| **9.9546** | **~4.2 MB** | **~5.0 MB** | **~4.6 MB** | **~4.2 MB** |
| 5.9727 | ~2.5 MB | ~3.3 MB | ~3.0 MB | ~2.5 MB |

Dung lượng băng 32 MB (xấp xỉ):

| FPS | PCM 18157 Hz | ADPCM 18157 Hz | Không âm thanh |
|-----|--------------|----------------|----------|
| 14.9319 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~9:45 | ~10:45 | ~12:45 |

---

## 🎮 Điều khiển GBA (ROM độc lập)

| Nút | PCM | ADPCM |
|--------|-----|-------|
| START / A — Tạm dừng / Tiếp tục | ✓ | ✓ |
| B — Tắt tiếng / Bật tiếng | ✓ | ✓ |
| PHẢI — Tua nhanh 3s | ✓ | ✗ |
| TRÁI — Tua lại 3s | ✓ | ✗ |
| SELECT — Khóa / mở khóa điều khiển | ✓ | ✓ |

> Tìm kiếm (TRÁI/PHẢI) không khả dụng trong ADPCM vì bộ dự đoán IMA ADPCM là tích lũy — nhảy đến một vị trí byte bất kỳ mà không khởi động sẽ tạo ra âm thanh bị hỏng.

---

## 🏗️ Tổng quan Kiến trúc

Được xây dựng với **Python** và **PySide6 / PySide2** (tự động phát hiện theo phiên bản Python):

- **`VideoEditor`** — cửa sổ chính, quản lý tải video, xem trước và xuất.
- **`VideoController`** — phát lại dựa trên OpenCV với tìm kiếm chính xác theo khung hình.
- **`PresetManager`** — cài đặt sẵn mã hóa tích hợp và do người dùng định nghĩa.
- **`VideoEncoderCore`** — bộ mã hóa VQ song song theo GOP (K-means + bù trừ chuyển động).
- **`AudioEncoder`** — trình trích xuất PCM / IMA ADPCM qua ffmpeg được đóng gói sẵn (imageio-ffmpeg).
- **`Translator` / `ConfigManager`** — chuyển đổi ngôn ngữ thời gian chạy và cấu hình lâu dài.

---

## 📦 Cài đặt

### Tùy chọn 1 — Trình cài đặt (khuyến nghị)

Tải xuống từ [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases):

| Trình cài đặt | Python | Hệ điều hành |
|---|---|---|
| `GBAVideoStudio_Setup.exe` | Đóng gói | Windows 10 / 11 |
| `GBAVideoStudio_Legacy_Setup.exe` | Đóng gói | Windows 7 / 8 / 8.1 |

### Tùy chọn 2 — Di động

Tải xuống `GBAVideoStudio_Portable.7z` từ [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases), giải nén ở bất kỳ đâu và chạy `GBAVideoStudio.exe`. Không cần cài đặt.

| Tệp nén | Python | Hệ điều hành |
|---|---|---|
| `GBAVideoStudio_Portable.7z` | Đóng gói sẵn (PySide2) | Windows 7+ |

> Bản di động đăng ký vị trí của nó trong sổ đăng ký Windows khi khởi chạy lần đầu để trình cập nhật tích hợp có thể định vị nó bất kể nó được giải nén ở đâu.

---

### Tùy chọn 3 — Chạy từ mã nguồn

#### Yêu cầu

| Môi trường | Python | Hậu trường Qt |
|---|---|---|
| Hiện đại | 3.10+ | PySide6 (tự động) |
| Cũ | 3.8 / 3.9 | PySide2 5.15.2 (tự động) |

#### Công cụ bên ngoài

- **devkitPro** — cài đặt nhóm `gba-dev` từ [devkitpro.org](https://devkitpro.org/wiki/Getting_Started) (chỉ cần thiết cho biên dịch ROM — chuyển đổi video hoạt động mà không cần nó)

> ffmpeg được đóng gói tự động qua `imageio-ffmpeg` — không cần cài đặt riêng.

#### Các bước

```bash
git clone https://github.com/CompuMaxx/GBA-Video-Studio.git
cd GBA-Video-Studio
python -m venv .venv
# Windows:
.venv\Scripts\activate
pip install -r requirements.txt
python main.py
```

---

## 🚀 Bắt đầu nhanh

1. **Mở video** — Tệp → Mở Video hoặc `Ctrl+O`.
2. **Đặt phạm vi** (tùy chọn) — điều hướng đến khung hình bắt đầu, nhấn `Ctrl+PageUp`; điều hướng đến khung hình kết thúc, nhấn `Ctrl+PageDown`.
3. **Cấu hình bộ lọc đầu ra** — bật/tắt Letterbox, đặt Cắt (`x,y,w,h`), nhấp Áp dụng Bộ lọc để xem trước.
4. **Chọn cài đặt sẵn** — chọn từ danh sách thả xuống Cài đặt sẵn (Mặc định, Cân bằng, Chất lượng Cao, FPS Thấp, Mã hóa Nhanh, Không Âm thanh) hoặc điều chỉnh các tham số riêng lẻ.
5. **Chọn thư mục đầu ra** — nhấp Duyệt.
6. **Xây dựng ROM** — nhấp Xây dựng ROM. Tiến độ và thời gian đã qua được hiển thị trên thanh trạng thái.
7. **Hoàn tất** — một cửa sổ bật lên hiển thị sử dụng bộ nhớ (ROM / EWRAM / IWRAM). Tệp `.gba` nằm trong thư mục đầu ra của bạn.

---

## 🧩 Tích hợp với Dự án Giải nén

Sau khi mã hóa, thư mục `output/` chứa mọi thứ cần thiết để nhúng video vào dự án giải nén pret:

```
output/
  graphics/video/     → sao chép vào <dự án>/graphics/video/  (được tạo lại mỗi lần mã hóa)
  include/video.h     → sao chép vào <dự án>/include/video.h  (được tạo lại mỗi lần mã hóa)
  src/video.c         → sao chép vào <dự án>/src/video.c      (sao chép một lần)
  INTEGRATION.vie.md
```

Xem [`INTEGRATION.vie.md`](INTEGRATION.vie.md) để biết hướng dẫn tích hợp đầy đủ, tham chiếu API Tác vụ và cấu hình phím bỏ qua.

---

## ⚙️ Cấu hình và Bản địa hóa

- Cài đặt được lưu trữ trong `config.ini` và duy trì giữa các phiên (ngôn ngữ, thư mục đầu ra, chế độ xem trước, số lượng tác vụ tối đa, cài đặt sẵn mặc định, v.v.).
- Ngôn ngữ có thể được thay đổi trong thời gian chạy thông qua **Cài đặt → Ngôn ngữ** — tất cả chuỗi giao diện được cập nhật ngay lập tức bao gồm thông tin video, tên cài đặt sẵn và tiêu đề bảng bộ nhớ.

---

## 🤝 Đóng góp

1. Fork kho lưu trữ này.
2. Tạo một nhánh tính năng: `git checkout -b feature/tinh-nang-cua-toi`
3. Cam kết các thay đổi của bạn: `git commit -am "Thêm tính năng của tôi"`
4. Đẩy: `git push origin feature/tinh-nang-cua-toi`
5. Mở một Pull Request.

---

## 🙏 Lời cảm ơn

- **[Trình phát Video GBA của Ausar](https://github.com/ArcheyChen/gba_video)** của ArcheyChen — Cảm hứng kiến trúc cho việc phát lại video. Công cụ được sử dụng ở đây có các bản sửa lỗi tùy chỉnh và tối ưu hóa IWRAM/EWRAM quan trọng.
- **[Bộ giải mã ADPCM 8ad](https://pineight.com/gba/#8ad)** của Damian Yerrick ("PinoBatch") — Cơ sở khái niệm cho hỗ trợ âm thanh IMA ADPCM, được tối ưu hóa cho hiệu suất bộ nhớ tốt hơn.

---

## 📄 Giấy phép

Được cấp phép theo **GNU General Public License v3.0 (GPL-3.0)**.
Các dự án phái sinh phải là mã nguồn mở. Xem [LICENSE](LICENSE) để biết chi tiết.

---

## 📩 Liên hệ và Hỗ trợ

<p align="left">
  <a href="https://discord.gg/wsFFExCWFu">
    <img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Máy chủ Discord" /><img src="https://img.shields.io/badge/CompuMax_Dev's-gray?style=for-the-badge" alt="Tham gia Discord của chúng tôi" />
  </a>
</p>

Nếu bạn thấy công cụ này hữu ích, hãy cân nhắc hỗ trợ phát triển nó:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/compumax)
