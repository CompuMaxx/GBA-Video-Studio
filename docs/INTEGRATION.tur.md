# GBA Video Studio — Dekompilasyon Projesi Entegrasyonu

Dekompilasyon projeleri ( **pokefirered** ve **pokeemerald** gibi) için entegrasyon kılavuzu.

## Demolar

<div align="center">
  <video src="https://github.com/user-attachments/assets/6edfbcfc-aa99-4d08-ba14-8b1e4790552a" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/61943f87-4d0a-4420-b6c7-1237ad15f94f" width="100%" controls></video>
</div>

---

## 🌐 Çeviriler

Bu kılavuz aşağıdaki dillerde mevcuttur:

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

## İçindekiler

1. [Gerekli Dosyalar](#1-gerekli-dosyalar)
2. [Kod Entegrasyonu](#2-kod-entegrasyonu)
3. [Uygulama Örneği](#3-uygulama-örneği)
4. [Gelişmiş Yapılandırma](#4-gelişmiş-yapılandırma)
5. [Sorun Giderme](#5-sorun-giderme)

---

## 1. Gerekli Dosyalar

Bir videoyu **GBA Video Studio** ile kodladıktan sonra bir `output/` klasörü bulacaksınız. Bu dosyaları proje yapınıza kopyalayın:

| Kaynak (`output/`) | Projenizdeki Hedef |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **Not:** `video.h` ve `graphics/video/` her yeni kodlama yaptığınızda yeniden oluşturulur; bunları her zaman değiştirin. `video.c` yalnızca bir kez kopyalanmalıdır.

---

## 2. Kod Entegrasyonu

### 2.1 Header
Oynatıcıyı kontrol etmeniz gereken `.c` dosyalarına header dosyasını dahil edin:

```c
#include "video.h"

```

### 2.2 Kontrol API'si

Oynatmayı yönetmek için bu fonksiyonları kullanın:

```c
// Videoyu başlatır ve oynatır. ResetTasks()'ten sonra çağırın.
u8 VideoPlayer_Start(void);

// Video bittiğinde ve kaynaklar serbest bırakıldığında TRUE döndürür.
bool8 VideoPlayer_IsDone(void);

// Oynatmayı hemen durdurur ve donanım durumunu geri yükler.
void VideoPlayer_ForceStop(void);

```

---

## 3. Uygulama Örneği

Önerilen yöntem, callback'inizdeki `gMain.state` içinde durumu yönetmektir:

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
            SetMainCallback2(CB2_YourNextScreen); // Sonraki ekran
        break;
    }
}

```

---

## 4. Gelişmiş Yapılandırma

### Atlama (Skip) Tuşu

Atlama tuşu/tuşları, kodlama anında uygulamadaki ayarlarınız tarafından belirlenir. Ancak, `video.h`'yi dahil etmeden önce kaynak dosyanızda `VIDEO_SKIP_KEY` tanımlayarak bu yapılandırmayı manuel olarak geçersiz kılabilirsiniz (birden fazla tuşu birleştirmek için bit maskesi kullanabilirsiniz, örn: `A_BUTTON | B_BUTTON | START_BUTTON`):

```c
// Kaynak dosyanızda:
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

Atlamayı tamamen devre dışı bırakmak için `#define VIDEO_SKIP_KEY 0` kullanın.

---

## 5. Sorun Giderme

* **Hata: `undefined reference to VideoPlayer_Start`**
`src/video.c` dosyasının projenizin `src/` dizinine kopyalandığından ve derleme sisteminin bunu dahil ettiğinden emin olun.
* **Hata: `cannot open graphics/video/video_data.bin`**
`graphics/video/` klasörünün uygulama tarafından oluşturulan tüm dosyaları içerdiğini doğrulayın.
* **Bozuk ses veya ses seviyesinde dalgalanmalar (ADPCM)**
Sekansı başlatırken `VideoPlayer_Start()` fonksiyonunun yalnızca bir kez çağrıldığından emin olun (yukarıdaki `gMain.state` düzeni, birden fazla çağrıyı önler).
