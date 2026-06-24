# GBA Video Studio — Integrasi Proyek Dekompilasi

Panduan integrasi untuk proyek dekompilasi (seperti **pokefirered** dan **pokeemerald**).

## Demonstrasi

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 Terjemahan

Panduan ini tersedia dalam bahasa berikut:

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

## Daftar Isi

1. [File yang Diperlukan](#1-file-yang-diperlukan)
2. [Integrasi Kode](#2-integrasi-kode)
3. [Contoh Implementasi](#3-contoh-implementasi)
4. [Konfigurasi Lanjutan](#4-konfigurasi-lanjutan)
5. [Pemecahan Masalah](#5-pemecahan-masalah)

---

## 1. File yang Diperlukan

Setelah mengodekan video dengan **GBA Video Studio**, Anda akan menemukan folder `output/`. Salin file-file ini ke dalam struktur proyek Anda:

| Sumber (`output/`) | Tujuan di proyek Anda |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **Catatan:** `video.h` dan `graphics/video/` dibuat ulang setiap kali Anda melakukan pengodean baru; selalu ganti file-file tersebut. `video.c` hanya perlu disalin sekali.

---

## 2. Integrasi Kode

### 2.1 Header
Sertakan file header dalam file `.c` tempat Anda perlu mengontrol pemutar:

```c
#include "video.h"

```

### 2.2 API Kontrol

Gunakan fungsi-fungsi ini untuk mengelola pemutaran:

```c
// Inisialisasi dan mulai video. Panggil setelah ResetTasks().
u8 VideoPlayer_Start(void);

// Mengembalikan TRUE setelah video selesai dan sumber daya dibebaskan.
bool8 VideoPlayer_IsDone(void);

// Segera hentikan pemutaran dan pulihkan status perangkat keras.
void VideoPlayer_ForceStop(void);

```

---

## 3. Contoh Implementasi

Pola yang disarankan adalah mengelola status di dalam `gMain.state` pada callback Anda:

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
            SetMainCallback2(CB2_YourNextScreen); // Layar berikutnya
        break;
    }
}

```

---

## 4. Konfigurasi Lanjutan

### Tombol Lewati (Skip)

Tombol lewati ditentukan oleh pengaturan Anda di aplikasi pada saat pengodean. Namun, Anda dapat mengganti konfigurasi ini secara manual dengan mendefinisikan `VIDEO_SKIP_KEY` di file sumber Anda sebelum menyertakan `video.h` (Anda dapat menggunakan bitmask untuk menggabungkan beberapa tombol, misal: `A_BUTTON | B_BUTTON | START_BUTTON`):

```c
// Di file sumber Anda:
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

Untuk menonaktifkan fungsi lewati sepenuhnya, gunakan `#define VIDEO_SKIP_KEY 0`.

---

## 5. Pemecahan Masalah

* **Error: `undefined reference to VideoPlayer_Start`**
Pastikan `src/video.c` telah disalin ke direktori `src/` proyek Anda dan sistem build menyertakannya.
* **Error: `cannot open graphics/video/video_data.bin`**
Verifikasi bahwa folder `graphics/video/` berisi semua file yang dihasilkan oleh aplikasi.
* **Audio terdistorsi atau fluktuasi volume (ADPCM)**
Pastikan `VideoPlayer_Start()` dipanggil hanya sekali saat memulai urutan (pola `gMain.state` di atas mencegah pemanggilan ganda).
