# GBA Video Studio — Integracja z projektami dekompilacji

Przewodnik integracji dla projektów dekompilacji (takich jak **pokefirered** i **pokeemerald**).

## Demonstracje

<div align="center">
  <video src="https://github.com/user-attachments/assets/6edfbcfc-aa99-4d08-ba14-8b1e4790552a" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/61943f87-4d0a-4420-b6c7-1237ad15f94f" width="100%" controls></video>
</div>

---

## 🌐 Tłumaczenia

Ten przewodnik jest dostępny w następujących językach:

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

## Spis treści

1. [Wymagane pliki](#1-wymagane-pliki)
2. [Integracja kodu](#2-integracja-kodu)
3. [Przykład implementacji](#3-przykład-implementacji)
4. [Zaawansowana konfiguracja](#4-zaawansowana-konfiguracja)
5. [Rozwiązywanie problemów](#5-rozwiązywanie-problemów)

---

## 1. Wymagane pliki

Po zakodowaniu wideo za pomocą **GBA Video Studio**, w folderze `output/` znajdziesz wymagane pliki. Skopiuj je do struktury swojego projektu:

| Źródło (`output/`) | Cel w twoim projekcie |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **Uwaga:** Pliki `video.h` oraz `graphics/video/` są regenerowane przy każdym kodowaniu; zawsze je zastępuj. `video.c` należy skopiować tylko raz.

---

## 2. Integracja kodu

### 2.1 Header
Dołącz plik nagłówkowy w plikach `.c`, w których potrzebujesz sterować odtwarzaczem:

```c
#include "video.h"

```

### 2.2 API sterowania

Użyj tych funkcji do zarządzania odtwarzaniem:

```c
// Inicjalizuje i uruchamia wideo. Wywołaj po ResetTasks().
u8 VideoPlayer_Start(void);

// Zwraca TRUE, gdy wideo się zakończy i zasoby zostaną zwolnione.
bool8 VideoPlayer_IsDone(void);

// Natychmiast zatrzymuje odtwarzanie i przywraca stan sprzętu.
void VideoPlayer_ForceStop(void);

```

---

## 3. Przykład implementacji

Zalecanym wzorcem jest zarządzanie stanem wewnątrz `gMain.state` w swoim callbacku:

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
            SetMainCallback2(CB2_YourNextScreen); // Następny ekran
        break;
    }
}

```

---

## 4. Zaawansowana konfiguracja

### Klawisz pomijania (Skip)

Klawisz(e) pomijania są określane przez ustawienia w aplikacji w momencie kodowania. Możesz jednak ręcznie nadpisać tę konfigurację, definiując `VIDEO_SKIP_KEY` w swoim pliku źródłowym przed dołączeniem `video.h` (możesz użyć maski bitowej, aby połączyć kilka przycisków, np. `A_BUTTON | B_BUTTON | START_BUTTON`):

```c
// W pliku źródłowym:
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

Aby całkowicie wyłączyć pomijanie, użyj `#define VIDEO_SKIP_KEY 0`.

---

## 5. Rozwiązywanie problemów

* **Błąd: `undefined reference to VideoPlayer_Start`**
Upewnij się, że `src/video.c` został skopiowany do katalogu `src/` Twojego projektu i że system budowania (build system) go uwzględnia.
* **Błąd: `cannot open graphics/video/video_data.bin`**
Sprawdź, czy folder `graphics/video/` zawiera wszystkie pliki wygenerowane przez aplikację.
* **Zniekształcony dźwięk lub wahania głośności (ADPCM)**
Upewnij się, że `VideoPlayer_Start()` jest wywoływany tylko raz podczas rozpoczynania sekwencji (powyższy wzorzec `gMain.state` zapobiega wielokrotnym wywołaniom).
