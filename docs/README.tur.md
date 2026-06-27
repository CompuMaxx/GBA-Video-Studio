<p align="center"><img width="1584" height="594" src="../assets/readme/banner.png" alt="GBA Video Studio" /></p>
<div align="center">
  <a href="https://discord.gg/wsFFExCWFu"><img src="https://img.shields.io/discord/1073012182264066099" alt="Discord"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue" alt="Platform">
  <img src="https://img.shields.io/badge/python-3.8%2B-blue" alt="Python">
  <img src="https://img.shields.io/badge/license-GPL--3.0-green" alt="Lisans">
</div>

## GBA Video Studio

**GBA Video Studio**, **Game Boy Advance** üzerinde video dönüştürmek ve oynatmak için bir masaüstü uygulamasıdır. Herhangi bir video dosyasını, donanımda veya emülatörde doğrudan oynatılan bir `.gba` ROM'una dönüştürür; kırpma, önizleme ve her kodlama parametresini yapılandırmak için tam görsel düzenleyiciye sahiptir.

> ⚠️ GBA donanımı için video kodlama üzerinde hassas kontrole ihtiyaç duyan GBA geliştiricileri ve ROM korsanları için tasarlanmıştır.

---

## 🌐 Çeviriler

Bu README aşağıdaki dillerde mevcuttur:

<p align="center">
  <a href="../README.md">English</a> | <a href="README.spa.md">Español</a> | <a href="README.brp.md">Português (BR)</a> | <a href="README.fra.md">Français</a> | <a href="README.deu.md">Deutsch</a> | <a href="README.ita.md">Italiano</a> | <a href="README.por.md">Português</a> | <a href="README.nld.md">Nederlands</a> | <a href="README.pol.md">Polski</a><br>
  <a href="README.tur.md">Türkçe</a> | <a href="README.vie.md">Tiếng Việt</a> | <a href="README.ind.md">Bahasa Indonesia</a> | <a href="README.hin.md">हिन्दी</a> | <a href="README.rus.md">Русский</a> | <a href="README.jpn.md">日本語</a> | <a href="README.zhs.md">简体中文</a> | <a href="README.zht.md">繁體中文</a> | <a href="README.kor.md">한국어</a>
</p>

---

## ✨ Özellikler

- **Video'dan GBA'ya dönüştürme**
  - Herhangi bir video dosyasını oynatılabilir bir GBA ROM'una dönüştürür.
  - GOP başına VQ kod kitabı sıkıştırması ile YUV444 renk uzayı.
  - Bantlanmayı azaltmak için isteğe bağlı Floyd-Steinberg titreme.
  - Kodlamadan önce letterbox, germe veya özel kırpma.

- **Görsel düzenleyici**
  - Tam oynatım kontrolleri ile herhangi bir video dosyasını yükler ve önizler.
  - Yalnızca seçili bir aralığı kodlamak için başlangıç/bitiş işaretçileri ayarlar.
  - Letterbox ve kırpma uygulanmış gerçek zamanlı GBA çıktı önizlemesi (240×160).

- **Kodlama profilleri (hazır ayarlar)**
  - Altı yerleşik hazır ayar: Varsayılan, Dengeli, Yüksek Kalite, Düşük FPS, Hızlı Kodlama, Sessiz.
  - Özel kullanıcı hazır ayarlarını kaydeder, yeniden yükler ve yönetir.
  - Tam parametre kontrolü: FPS, kod kitabı boyutu, K-means iterasyonları, I-kare aralığı, hareket telafisi ve daha fazlası.

- **Ses desteği**
  - **PCM**: 8-bit işaretli mono, herhangi bir örnekleme hızı 6500–44100 Hz. Tam arama desteği.
  - **ADPCM**: IMA ADPCM 4-bit (~%50 daha küçük), GBA dostu hızlara sabitlenmiş. Arama devre dışı.
  - Ses seviyesi ayarı ve sessiz mod.

- **Derleme projeleri ile entegrasyon**
  - pret projeleri (pokefirered, pokeemerald, vb.) için kullanıma hazır `video.c`, `video.h` ve ikili varlıklar çıkarır.
  - Yapılandırılabilir atlama tuşu (`VIDEO_SKIP_KEY`).
  - Entegrasyon adımları için [`INTEGRATION.tur.md`](INTEGRATION.tur.md) sayfasına bakın.

- **Çok dilli arayüz**
  - 18 dili destekler. Dil, yeniden başlatma gerektirmeden çalışma zamanında değiştirilebilir.

- **Dışa aktarma sonrası eylemler**
  - Kodlama tamamlandıktan sonra isteğe bağlı olarak kapatma, uyku, hazırda bekletme, kilitleme, oturumu kapatma veya çıkış.

---

## 🖼️ Ekran Görüntüleri

<p align="center"><img width="1104" height="806" src="../assets/readme/tur_interface.png" alt="Görüntü" /></p>

<p align="center"><img width="1071" height="798" src="../assets/readme/result.png" alt="Görüntü" /></p>

---

## 🔄 Nasıl Çalışır

Dönüştürme hattı, yüksek performanslı video kodlama için optimize edilmiştir; ağır video dosyalarını RAM birikimi olmadan işlemek için paralel işleme ve bellek eşlemesinden (`memmap`) yararlanır.

```mermaid
flowchart TD
    A([input.mp4]) --> B[1. FFmpeg Ön Dönüştürme]
    B --> C[2. Kare Çıkarma]
    C --> D[3. GOP Paralel İşleme]
    D --> E[4. Kare Paralel Kodlama]
    E --> F[5. Ses Çıkarma ve Uyarlama]
    F --> G[6. devkitPro Derleme]
    G --> H([GBA_Video.gba])

    style A fill:#2d3748,stroke:#4a5568,stroke-width:2px,color:#fff
    style H fill:#2b6cb0,stroke:#3182ce,stroke-width:2px,color:#fff
    classDef steps fill:#1a202c,stroke:#2d3748,stroke-width:1px,color:#e2e8f0;
    class B,C,D,E,F,G steps;
```

### 🛠️ Hat Detayları

#### 1. FFmpeg Ön Dönüştürme

* **Geometri:** İsteğe bağlı kırpma $\rightarrow$ **240×160**'a zorunlu yeniden boyutlandırma (letterbox veya germeyi destekler).
* **Zamanlama:** Tam GBA yerel FPS hedeflerine kare hızı dönüştürme.
* **Kırpma:** İsteğe bağlı başlangıç zamanı parametreleri ile hassas zaman çizelgesi arama.

#### 2. Kare Çıkarma ve Renk Yönetimi

* **Renk Uzayı:** Doğrudan **YUV444** renk uzayına çıkarılır.
* **Titreme:** Optimum 15-bit renk temsili için isteğe bağlı **Floyd-Steinberg** uzamsal hata yayılımı.
* **Bellek Ayak İzi:** Kareler, disk destekli bir `memmap` matrisine doğrudan akış yapılır; bu, saatlerce süren videolarda bile **%0 RAM birikimi** sağlar.

#### 3. GOP (Görüntü Grubu) İşleme `Paralel`

* **Bölümlendirme:** Video, bir **I-kare** ve ardından gelen birden çok **P-kare**den oluşan bağımsız GOP'lara dilimlenir.
* **Nicemleme:** **K-means** kümeleme algoritmasını kullanarak GOP başına yerelleştirilmiş bir VQ (Vektör Nicemleme) kod kitabı eğitir.
* **Optimizasyon:** Dizine ekleme yükünü en aza indirmek için kod kitapları yapısal kullanım sıklığına göre otomatik olarak sıralanır.

#### 4. Kare Kodlama `Paralel`

* **I-kareler:** Yerel VQ kod kitabı ile birleştirilmiş tam kare uzamsal veriler kullanılarak kodlanır.
* **P-kareler:** Önceki kareye göre yalnızca delta bloklarını (değişen alanlar) ve hareket vektörlerini depolayan zamansal sıkıştırma.

#### 5. Ses Çıkarma ve Uyarlanabilirlik

* **PCM Modu:** Seçtiğiniz örnekleme hızında net, sıkıştırılmamış mono işaretli 8-bit ses.
* **ADPCM Modu:** Sıkıştırılmış 4-bit IMA ADPCM, yeniden örnekleme takılmalarını önlemek için matematiksel olarak en yakın GBA dostu oynatım hızına sabitlenir.

#### 6. Derleme

* Varlık derleyicisi, kodlanmış videoyu, ses ikili dosyasını ve oynatım motoru bileşenlerini birleştirir.
* Her şeyi bağımsız, donanım uyumlu bir `GBA_Video.gba` ROM'una bağlamak için otomatik olarak **devkitPro / make**'i çağırır.

---

## 📊 Kodlama Parametreleri

### Video

| Parametre | Varsayılan | Aralık | Etki |
|---|---|---|---|
| Hedef FPS | 9.9546 | 5.97 – 14.93 | Yüksek = daha akıcı, dosya büyük |
| I-kare Aralığı | 60 | 1–999 | Kısa = daha iyi arama, dosya büyük |
| Fark Eşiği | 2.5 | 0.0–50.0 | Düşük = daha keskin, dosya büyük |
| Varyans Eşiği | 10.0 | 0.0–100.0 | Düz ve dokulu blokları ayırır |
| Renk Geri Dönüşü | 10.0 | 0.0–100.0 | Düz blok geri dönüş mesafesi |
| Zorla I Eşiği | 0.7 | 0.0–1.0 | Sahne değişimi I-kare hassasiyeti |
| Kod Kitabı Boyutu | 256 | 2–256 | Büyük = daha iyi kalite |
| K-means İterasyonları | 200 | 1–2000 | Fazla = daha iyi kalite, daha yavaş |
| I-kare Ağırlığı | 3 | 1–10 | Kümelemede I-kare blok ağırlığı |
| Hareket Eşiği | 6 | 0–16 | 8×8 MC bloğu başına maksimum 2×2 alt blok güncellenir |
| Titreme | açık | açık/kapalı | Floyd-Steinberg, boyut farkı ihmal edilebilir |
| Hareket Telafisi | açık | açık/kapalı | Daha hızlı kodlama için kapatın, P-kareler daha büyük |

### Ses

| Parametre | Varsayılan | Aralık |
|---|---|---|
| Biçim | PCM | PCM / ADPCM |
| Örnekleme Hızı | 18157 Hz | 6500–44100 Hz |
| Ses Seviyesi | %100 | %0–200 |

### GBA yerel FPS değerleri

| FPS | Kullanım alanı |
|-----|----------|
| 5.9727 | Minimum boyut |
| 6.6364 | Çok kompakt |
| 7.4659 | Kompakt |
| 8.5325 | Orta |
| **9.9546** | **Varsayılan — en iyi denge** |
| 11.9455 | Akıcı hareket |
| 14.9319 | Maksimum (yüksek hareketli içerik) |

---

## 📦 Dosya Boyutu Referansı

| FPS | Video/dk | PCM 18157 Hz | ADPCM 18157 Hz | Sessiz |
|-----|-----------|--------------|----------------|----------|
| 14.9319 | ~6.0 MB | ~6.9 MB | ~6.5 MB | ~6.0 MB |
| **9.9546** | **~4.2 MB** | **~5.0 MB** | **~4.6 MB** | **~4.2 MB** |
| 5.9727 | ~2.5 MB | ~3.3 MB | ~3.0 MB | ~2.5 MB |

32 MB kartuş kapasitesi (yaklaşık):

| FPS | PCM 18157 Hz | ADPCM 18157 Hz | Sessiz |
|-----|--------------|----------------|----------|
| 14.9319 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~9:45 | ~10:45 | ~12:45 |

---

## 🎮 GBA Kontrolleri (bağımsız ROM)

| Tuş | PCM | ADPCM |
|--------|-----|-------|
| START / A — Duraklat / Devam et | ✓ | ✓ |
| B — Sessiz / Sesi aç | ✓ | ✓ |
| SAĞ — 3s ileri sar | ✓ | ✗ |
| SOL — 3s geri sar | ✓ | ✗ |
| SELECT — Kontrolleri kilitle / kilidi aç | ✓ | ✓ |

> Arama (SOL/SAĞ), ADPCM'de kullanılamaz çünkü IMA ADPCM tahmin edicisi kümülatiftir — ısınma olmadan rastgele bir bayt ofsetine atlamak bozuk ses üretir.

---

## 🏗️ Mimari Genel Bakış

**Python** ve **PySide6 / PySide2** (Python sürümüne göre otomatik olarak algılanır) ile oluşturulmuştur:

- **`VideoEditor`** — ana pencere, video yükleme, önizleme ve dışa aktarmayı yönetir.
- **`VideoController`** — kare hassasiyetinde aramaya sahip OpenCV tabanlı oynatım.
- **`PresetManager`** — yerleşik ve kullanıcı tanımlı kodlama hazır ayarları.
- **`VideoEncoderCore`** — GOP-paralel VQ kodlayıcı (K-means + hareket telafisi).
- **`AudioEncoder`** — dahili ffmpeg (imageio-ffmpeg) aracılığıyla PCM / IMA ADPCM çıkarıcı.
- **`Translator` / `ConfigManager`** — çalışma zamanı dil değiştirme ve kalıcı yapılandırma.

---

## 📦 Kurulum

### Seçenek 1 — Yükleyici (önerilir)

[GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases) sayfasından indirin:

| Yükleyici | Python | İşletim Sistemi |
|---|---|---|
| `GBAVideoStudio_Setup.exe` | Paketli | Windows 10 / 11 |
| `GBAVideoStudio_Legacy_Setup.exe` | Paketli | Windows 7 / 8 / 8.1 |

### Seçenek 2 — Taşınabilir

`GBAVideoStudio_Portable.7z` dosyasını [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases) sayfasından indirin, istediğiniz yere çıkarın ve `GBAVideoStudio.exe` dosyasını çalıştırın. Kurulum gerektirmez.

| Arşiv | Python | İşletim Sistemi |
|---|---|---|
| `GBAVideoStudio_Portable.7z` | Paketli (PySide2) | Windows 7+ |

> Taşınabilir sürüm, ilk çalıştırmada konumunu Windows kayıt defterine kaydeder, böylece yerleşik güncelleyici onu nereye çıkarıldığına bakılmaksızın bulabilir.

---

### Seçenek 3 — Kaynaktan çalıştırma

#### Gereksinimler

| Ortam | Python | Qt Arka Ucu |
|---|---|---|
| Modern | 3.10+ | PySide6 (otomatik) |
| Eski | 3.8 / 3.9 | PySide2 5.15.2 (otomatik) |

#### Harici araçlar

- **devkitPro** — [devkitpro.org](https://devkitpro.org/wiki/Getting_Started) adresinden `gba-dev` grubunu yükleyin (yalnızca ROM derlemesi için gereklidir — video dönüştürme onsuz çalışır)

> ffmpeg, `imageio-ffmpeg` aracılığıyla otomatik olarak paketlenir — ayrı bir kurulum gerektirmez.

#### Adımlar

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

## 🚀 Hızlı Başlangıç

1. **Bir video açın** — Dosya → Video Aç veya `Ctrl+O`.
2. **Aralık belirleyin** (isteğe bağlı) — başlangıç karesine gidin, `Ctrl+PageUp` basın; bitiş karesine gidin, `Ctrl+PageDown` basın.
3. **Çıktı filtrelerini yapılandırın** — Letterbox'ı etkinleştirin/devre dışı bırakın, Kırpma ayarlayın (`x,y,w,h`), önizleme için Filtreleri Uygula'ya tıklayın.
4. **Bir hazır ayar seçin** — Hazır Ayar açılır menüsünden seçin (Varsayılan, Dengeli, Yüksek Kalite, Düşük FPS, Hızlı Kodlama, Sessiz) veya bireysel parametreleri ayarlayın.
5. **Çıktı klasörünü seçin** — Gözat'a tıklayın.
6. **ROM'u derleyin** — ROM Derle'ye tıklayın. İlerleme ve geçen süre durum çubuğunda gösterilir.
7. **Tamam** — bir pencere bellek kullanımını (ROM / EWRAM / IWRAM) gösterir. `.gba` dosyası çıktı klasörünüzdedir.

---

## 🧩 Derleme Projeleri ile Entegrasyon

Kodlamadan sonra, `output/` klasörü, videoyu bir pret derleme projesine yerleştirmek için gereken her şeyi içerir:

```
output/
  graphics/video/     → <proje>/graphics/video/ klasörüne kopyalayın (her kodlamada yeniden oluşturulur)
  include/video.h     → <proje>/include/video.h klasörüne kopyalayın (her kodlamada yeniden oluşturulur)
  src/video.c         → <proje>/src/video.c klasörüne kopyalayın (bir kez kopyalayın)
  INTEGRATION.tur.md
```

Tam entegrasyon kılavuzu, Görev API referansı ve atlama tuşu yapılandırması için [`INTEGRATION.tur.md`](INTEGRATION.tur.md) sayfasına bakın.

---

## ⚙️ Yapılandırma ve Yerelleştirme

- Ayarlar `config.ini` dosyasında saklanır ve oturumlar arasında kalıcıdır (dil, çıktı klasörü, önizleme modu, maksimum işçi sayısı, varsayılan hazır ayar, vb.).
- Dil, **Ayarlar → Dil** üzerinden çalışma zamanında değiştirilebilir — video bilgileri, hazır ayar adları ve bellek tablosu başlıkları dahil tüm arayüz metinleri anında güncellenir.

---

## 🤝 Katkıda Bulunma

1. Bu depoyu forklayın.
2. Bir özellik dalı oluşturun: `git checkout -b feature/benim-ozelligim`
3. Değişikliklerinizi işleyin: `git commit -am "Özelliğimi ekle"`
4. Gönderin: `git push origin feature/benim-ozelligim`
5. Bir Pull Request açın.

---

## 🙏 Teşekkürler

- **[Ausar'ın GBA Video Oynatıcısı](https://github.com/ArcheyChen/gba_video)** ArcheyChen tarafından — Video oynatımı için mimari ilham. Burada kullanılan motor, özel hata düzeltmeleri ve kritik IWRAM/EWRAM optimizasyonları içerir.
- **[8ad ADPCM codec'i](https://pineight.com/gba/#8ad)** Damian Yerrick ("PinoBatch") tarafından — IMA ADPCM ses desteği için kavramsal temel, daha iyi bellek performansı için optimize edilmiştir.

---

## 📄 Lisans

**GNU General Public License v3.0 (GPL-3.0)** altında lisanslanmıştır.
Türev projeler açık kaynak olmalıdır. Ayrıntılar için [LICENSE](LICENSE) dosyasına bakın.

---

## 📩 İletişim ve Destek

<p align="left">
  <a href="https://discord.gg/wsFFExCWFu">
    <img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord Sunucusu" /><img src="https://img.shields.io/badge/CompuMax_Dev's-gray?style=for-the-badge" alt="Discord'umuza katılın" />
  </a>
</p>

Bu aracı faydalı buluyorsanız, geliştirilmesini desteklemeyi düşünün:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/compumax)
