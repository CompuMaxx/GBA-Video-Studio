<p align="center"><img width="1584" height="594" src="../assets/readme/banner.png" alt="GBA Video Studio" /></p>
<div align="center">
  <a href="https://discord.gg/wsFFExCWFu"><img src="https://img.shields.io/discord/1073012182264066099" alt="Discord"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue" alt="Platform">
  <img src="https://img.shields.io/badge/python-3.8%2B-blue" alt="Python">
  <img src="https://img.shields.io/badge/license-GPL--3.0-green" alt="Lisensi">
</div>

## GBA Video Studio

**GBA Video Studio** adalah aplikasi desktop untuk mengonversi dan memutar video di **Game Boy Advance**. Aplikasi ini mengonversi file video apa pun menjadi ROM `.gba` yang dapat diputar langsung di perangkat keras atau emulator, dengan editor visual lengkap untuk memotong, pratinjau, dan mengonfigurasi setiap parameter pengkodean.

> ⚠️ Dirancang untuk pengembang GBA dan peretas ROM yang membutuhkan kontrol presisi atas pengkodean video untuk perangkat keras GBA.

---

## 🌐 Terjemahan

README ini tersedia dalam bahasa-bahasa berikut:

<p align="center">
  <a href="../README.md">English</a> | <a href="README.spa.md">Español</a> | <a href="README.brp.md">Português (BR)</a> | <a href="README.fra.md">Français</a> | <a href="README.deu.md">Deutsch</a> | <a href="README.ita.md">Italiano</a> | <a href="README.por.md">Português</a> | <a href="README.nld.md">Nederlands</a> | <a href="README.pol.md">Polski</a><br>
  <a href="README.tur.md">Türkçe</a> | <a href="README.vie.md">Tiếng Việt</a> | <a href="README.ind.md">Bahasa Indonesia</a> | <a href="README.hin.md">हिन्दी</a> | <a href="README.rus.md">Русский</a> | <a href="README.jpn.md">日本語</a> | <a href="README.zhs.md">简体中文</a> | <a href="README.zht.md">繁體中文</a> | <a href="README.kor.md">한국어</a>
</p>

---

## ✨ Fitur

- **Konversi video ke GBA**
  - Mengonversi file video apa pun menjadi ROM GBA yang dapat diputar.
  - Ruang warna YUV444 dengan kompresi buku kode VQ per GOP.
  - Dithering Floyd-Steinberg opsional untuk mengurangi banding.
  - Letterbox, peregangan, atau potongan khusus sebelum pengkodean.

- **Editor visual**
  - Memuat dan mempratinjau file video apa pun dengan kontrol pemutaran lengkap.
  - Menetapkan penanda awal/akhir untuk mengkodekan hanya rentang yang dipilih.
  - Pratinjau keluaran GBA real-time (240×160) dengan letterbox dan potongan yang diterapkan.

- **Profil pengkodean (prasetel)**
  - Enam prasetel bawaan: Default, Seimbang, Kualitas Tinggi, FPS Rendah, Encode Cepat, Tanpa Audio.
  - Menyimpan, memuat ulang, dan mengelola prasetel pengguna kustom.
  - Kontrol parameter penuh: FPS, ukuran buku kode, iterasi K-means, interval I-frame, kompensasi gerakan, dan lainnya.

- **Dukungan audio**
  - **PCM**: Mono signed 8-bit, laju sampel 6500–44100 Hz. Dukungan pencarian penuh.
  - **ADPCM**: IMA ADPCM 4-bit (~50% lebih kecil), disesuaikan dengan laju ramah GBA. Pencarian dinonaktifkan.
  - Penyesuaian volume dan mode tanpa audio.

- **Integrasi proyek dekompilasi**
  - Menghasilkan `video.c`, `video.h`, dan aset biner siap pakai untuk proyek pret (pokefirered, pokeemerald, dll.).
  - Tombol skip yang dapat dikonfigurasi (`VIDEO_SKIP_KEY`).
  - Lihat [`INTEGRATION.ind.md`](INTEGRATION.ind.md) untuk langkah-langkah integrasi.

- **UI multi-bahasa**
  - Mendukung 18 bahasa. Bahasa dapat diubah saat runtime tanpa memulai ulang.

- **Tindakan pasca-ekspor**
  - Opsional mematikan, tidur, hibernasi, mengunci, keluar, atau berhenti setelah pengkodean selesai.

---

## 🖼️ Tangkapan Layar

<p align="center"><img width="1104" height="806" src="../assets/readme/ind_interface.png" alt="Gambar" /></p>

<p align="center"><img width="1071" height="798" src="../assets/readme/result.png" alt="Gambar" /></p>

---

## 🔄 Cara Kerja

Pipeline konversi dioptimalkan untuk pengkodean video berkinerja tinggi, memanfaatkan pemrosesan paralel dan pemetaan memori (`memmap`) untuk menangani file video berat tanpa akumulasi RAM.

```mermaid
flowchart TD
    A([input.mp4]) --> B[1. Pra-Transkode FFmpeg]
    B --> C[2. Ekstraksi Bingkai]
    C --> D[3. Pemrosesan GOP Paralel]
    D --> E[4. Pengkodean Bingkai Paralel]
    E --> F[5. Ekstraksi & Adaptasi Audio]
    F --> G[6. Build devkitPro]
    G --> H([GBA_Video.gba])

    style A fill:#2d3748,stroke:#4a5568,stroke-width:2px,color:#fff
    style H fill:#2b6cb0,stroke:#3182ce,stroke-width:2px,color:#fff
    classDef steps fill:#1a202c,stroke:#2d3748,stroke-width:1px,color:#e2e8f0;
    class B,C,D,E,F,G steps;
```

### 🛠️ Rincian Pipeline

#### 1. Pra-Transkode FFmpeg

* **Geometri:** Potongan opsional $\rightarrow$ pengubahan ukuran paksa ke **240×160** (mendukung letterbox atau peregangan).
* **Waktu:** Konversi laju bingkai ke target FPS asli GBA yang tepat.
* **Pemotongan:** Pencarian garis waktu presisi melalui parameter waktu mulai opsional.

#### 2. Ekstraksi Bingkai & Manajemen Warna

* **Ruang Warna:** Diekstraksi langsung ke ruang warna **YUV444**.
* **Dithering:** Difusi kesalahan spasial **Floyd-Steinberg** opsional untuk representasi warna 15-bit yang optimal.
* **Jejak Memori:** Bingkai dialirkan langsung ke matriks `memmap` yang didukung disk, memastikan **0% akumulasi RAM** bahkan pada video selama berjam-jam.

#### 3. Pemrosesan GOP (Grup Gambar) `Paralel`

* **Segmentasi:** Video dipotong menjadi GOP independen yang terdiri dari satu **I-frame** diikuti oleh beberapa **P-frame**.
* **Kuantisasi:** Melatih buku kode VQ (Kuantisasi Vektor) yang dilokalisasi per GOP menggunakan algoritma clustering **K-means**.
* **Optimasi:** Buku kode secara otomatis diurutkan berdasarkan frekuensi penggunaan struktural untuk meminimalkan overhead pengindeksan.

#### 4. Pengkodean Bingkai `Paralel`

* **I-frame:** Dikodekan menggunakan data spasial bingkai penuh yang dikombinasikan dengan buku kode VQ lokal.
* **P-frame:** Kompresi temporal yang hanya menyimpan blok delta (area yang berubah) dan vektor gerakan relatif terhadap bingkai sebelumnya.

#### 5. Ekstraksi & Adaptabilitas Audio

* **Mode PCM:** Audio mono signed 8-bit tidak terkompresi yang jernih pada laju sampel pilihan Anda.
* **Mode ADPCM:** Audio IMA ADPCM 4-bit terkompresi, secara matematis disesuaikan dengan laju pemutaran ramah GBA terdekat untuk menghindari kegagapan akibat resampling.

#### 6. Kompilasi

* Kompiler aset menggabungkan video yang dikodekan, biner audio, dan komponen mesin pemutaran.
* Secara otomatis memanggil **devkitPro / make** untuk menautkan semuanya menjadi ROM `GBA_Video.gba` yang mandiri dan sesuai dengan perangkat keras.

---

## 📊 Parameter Pengkodean

### Video

| Parameter | Default | Rentang | Efek |
|---|---|---|---|
| FPS Target | 9.9546 | 5.97 – 14.93 | Lebih tinggi = lebih halus, file lebih besar |
| Interval I-frame | 60 | 1–999 | Lebih pendek = pencarian lebih baik, file lebih besar |
| Ambang Perbedaan | 2.5 | 0.0–50.0 | Lebih rendah = lebih tajam, file lebih besar |
| Ambang Varians | 10.0 | 0.0–100.0 | Memisahkan blok datar vs. bertekstur |
| Fallback Warna | 10.0 | 0.0–100.0 | Jarak fallback blok datar |
| Ambang Force I | 0.7 | 0.0–1.0 | Sensitivitas I-frame perubahan adegan |
| Ukuran Buku Kode | 256 | 2–256 | Lebih besar = kualitas lebih baik |
| Iterasi K-means | 200 | 1–2000 | Lebih banyak = kualitas lebih baik, lebih lambat |
| Bobot I-frame | 3 | 1–10 | Bobot blok I-frame dalam clustering |
| Ambang Gerakan | 6 | 0–16 | Maksimal sub-blok 2×2 diperbarui per blok MC 8×8 |
| Dithering | aktif | aktif/nonaktif | Floyd-Steinberg, perbedaan ukuran dapat diabaikan |
| Kompensasi Gerakan | aktif | aktif/nonaktif | Nonaktifkan untuk encode lebih cepat, P-frame lebih besar |

### Audio

| Parameter | Default | Rentang |
|---|---|---|
| Format | PCM | PCM / ADPCM |
| Laju Sampel | 18157 Hz | 6500–44100 Hz |
| Volume | 100% | 0–200% |

### Nilai FPS asli GBA

| FPS | Kasus Penggunaan |
|-----|----------|
| 5.9727 | Ukuran minimum |
| 6.6364 | Sangat kompak |
| 7.4659 | Kompak |
| 8.5325 | Sedang |
| **9.9546** | **Default — keseimbangan terbaik** |
| 11.9455 | Gerakan halus |
| 14.9319 | Maksimum (konten gerakan tinggi) |

---

## 📦 Referensi Ukuran File

| FPS | Video/menit | PCM 18157 Hz | ADPCM 18157 Hz | Tanpa audio |
|-----|-----------|--------------|----------------|----------|
| 14.9319 | ~6.0 MB | ~6.9 MB | ~6.5 MB | ~6.0 MB |
| **9.9546** | **~4.2 MB** | **~5.0 MB** | **~4.6 MB** | **~4.2 MB** |
| 5.9727 | ~2.5 MB | ~3.3 MB | ~3.0 MB | ~2.5 MB |

Kapasitas kartrid 32 MB (perkiraan):

| FPS | PCM 18157 Hz | ADPCM 18157 Hz | Tanpa audio |
|-----|--------------|----------------|----------|
| 14.9319 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~9:45 | ~10:45 | ~12:45 |

---

## 🎮 Kontrol GBA (ROM mandiri)

| Tombol | PCM | ADPCM |
|--------|-----|-------|
| START / A — Jeda / Lanjutkan | ✓ | ✓ |
| B — Bisukan / Nyalakan suara | ✓ | ✓ |
| KANAN — Maju cepat 3s | ✓ | ✗ |
| KIRI — Mundur 3s | ✓ | ✗ |
| SELECT — Kunci / buka kunci kontrol | ✓ | ✓ |

> Pencarian (KIRI/KANAN) tidak tersedia di ADPCM karena prediktor IMA ADPCM bersifat kumulatif — melompat ke offset byte arbitrer tanpa pemanasan akan menghasilkan audio rusak.

---

## 🏗️ Gambaran Arsitektur

Dibangun dengan **Python** dan **PySide6 / PySide2** (terdeteksi otomatis berdasarkan versi Python):

- **`VideoEditor`** — jendela utama, mengelola pemuatan video, pratinjau, dan ekspor.
- **`VideoController`** — pemutaran berbasis OpenCV dengan pencarian akurat per bingkai.
- **`PresetManager`** — prasetel pengkodean bawaan dan yang ditentukan pengguna.
- **`VideoEncoderCore`** — enkoder VQ paralel GOP (K-means + kompensasi gerakan).
- **`AudioEncoder`** — ekstraktor PCM / IMA ADPCM melalui ffmpeg yang dibundel (imageio-ffmpeg).
- **`Translator` / `ConfigManager`** — pengalihan bahasa runtime dan konfigurasi persisten.

---

## 📦 Instalasi

### Opsi 1 — Instalasi (direkomendasikan)

Unduh dari [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases):

| Instalasi | Python | OS |
|---|---|---|
| `GBAVideoStudio_Setup.exe` | Bundel | Windows 10 / 11 |
| `GBAVideoStudio_Legacy_Setup.exe` | Bundel | Windows 7 / 8 / 8.1 |

### Opsi 2 — Portabel

Unduh `GBAVideoStudio_Portable.7z` dari [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases), ekstrak di mana saja dan jalankan `GBAVideoStudio.exe`. Tidak perlu instalasi.

| Arsip | Python | OS |
|---|---|---|
| `GBAVideoStudio_Portable.7z` | Dibundel (PySide2) | Windows 7+ |

> Versi portabel mendaftarkan lokasinya di registri Windows pada peluncuran pertama sehingga pembaruan bawaan dapat menemukannya di mana pun ia diekstrak.

---

### Opsi 3 — Jalankan dari sumber

#### Persyaratan

| Lingkungan | Python | Backend Qt |
|---|---|---|
| Modern | 3.10+ | PySide6 (otomatis) |
| Legasi | 3.8 / 3.9 | PySide2 5.15.2 (otomatis) |

#### Alat eksternal

- **devkitPro** — instal grup `gba-dev` dari [devkitpro.org](https://devkitpro.org/wiki/Getting_Started) (hanya diperlukan untuk kompilasi ROM — konversi video berfungsi tanpanya)

> ffmpeg dibundel secara otomatis melalui `imageio-ffmpeg` — tidak diperlukan instalasi terpisah.

#### Langkah-langkah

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

## 🚀 Mulai Cepat

1. **Buka video** — File → Buka Video atau `Ctrl+O`.
2. **Atur rentang** (opsional) — navigasi ke bingkai awal, tekan `Ctrl+PageUp`; navigasi ke bingkai akhir, tekan `Ctrl+PageDown`.
3. **Konfigurasi filter keluaran** — aktif/nonaktifkan Letterbox, atur Potongan (`x,y,w,h`), klik Terapkan Filter untuk pratinjau.
4. **Pilih prasetel** — pilih dari dropdown Prasetel (Default, Seimbang, Kualitas Tinggi, FPS Rendah, Encode Cepat, Tanpa Audio) atau sesuaikan parameter individual.
5. **Pilih folder keluaran** — klik Jelajahi.
6. **Bangun ROM** — klik Bangun ROM. Kemajuan dan waktu yang berlalu ditampilkan di bilah status.
7. **Selesai** — popup menunjukkan penggunaan memori (ROM / EWRAM / IWRAM). File `.gba` ada di folder keluaran Anda.

---

## 🧩 Integrasi Proyek Dekompilasi

Setelah pengkodean, folder `output/` berisi semua yang diperlukan untuk menyematkan video dalam proyek dekompilasi pret:

```
output/
  graphics/video/     → salin ke <proyek>/graphics/video/  (dihasilkan ulang setiap encode)
  include/video.h     → salin ke <proyek>/include/video.h  (dihasilkan ulang setiap encode)
  src/video.c         → salin ke <proyek>/src/video.c      (salin sekali)
  INTEGRATION.ind.md
```

Lihat [`INTEGRATION.ind.md`](INTEGRATION.ind.md) untuk panduan integrasi lengkap, referensi API Tugas, dan konfigurasi tombol skip.

---

## ⚙️ Konfigurasi & Lokalisasi

- Pengaturan disimpan di `config.ini` dan bertahan di seluruh sesi (bahasa, folder keluaran, mode pratinjau, pekerja maksimum, prasetel default, dll.).
- Bahasa dapat diubah saat runtime melalui **Pengaturan → Bahasa** — semua string UI diperbarui secara instan termasuk info video, nama prasetel, dan header tabel memori.

---

## 🤝 Berkontribusi

1. Fork repositori ini.
2. Buat cabang fitur: `git checkout -b feature/fitur-saya`
3. Komit perubahan Anda: `git commit -am "Tambahkan fitur saya"`
4. Dorong: `git push origin feature/fitur-saya`
5. Buka Pull Request.

---

## 🙏 Ucapan Terima Kasih

- **[Pemutar Video GBA Ausar](https://github.com/ArcheyChen/gba_video)** oleh ArcheyChen — Inspirasi arsitektur untuk pemutaran video. Mesin yang digunakan di sini memiliki perbaikan bug kustom dan optimasi IWRAM/EWRAM kritis.
- **[Kodek ADPCM 8ad](https://pineight.com/gba/#8ad)** oleh Damian Yerrick ("PinoBatch") — Dasar konseptual untuk dukungan audio IMA ADPCM, dioptimalkan untuk kinerja memori yang lebih baik.

---

## 📄 Lisensi

Dilisensikan di bawah **GNU General Public License v3.0 (GPL-3.0)**.
Proyek turunan harus bersumber terbuka. Lihat [LICENSE](LICENSE) untuk detailnya.

---

## 📩 Kontak & Dukungan

<p align="left">
  <a href="https://discord.gg/wsFFExCWFu">
    <img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Server Discord" /><img src="https://img.shields.io/badge/CompuMax_Dev's-gray?style=for-the-badge" alt="Bergabunglah dengan Discord kami" />
  </a>
</p>

Jika Anda menemukan alat ini berguna, pertimbangkan untuk mendukung pengembangannya:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/compumax)
