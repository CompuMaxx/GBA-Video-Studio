# GBA Video Studio — Integration mit Dekompilierungsprojekten

Integrationsanleitung für Dekompilierungsprojekte (wie **pokefirered** und **pokeemerald**).

## Demos

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 Übersetzungen

Diese Anleitung ist in folgenden Sprachen verfügbar:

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

## Inhaltsverzeichnis

1. [Erforderliche Dateien](#1-erforderliche-dateien)
2. [Code-Integration](#2-code-integration)
3. [Implementierungsbeispiel](#3-implementierungsbeispiel)
4. [Erweiterte Konfiguration](#4-erweiterte-konfiguration)
5. [Fehlerbehebung](#5-fehlerbehebung)

---

## 1. Erforderliche Dateien

Nach der Codierung eines Videos mit **GBA Video Studio** finden Sie einen `output/`-Ordner. Kopieren Sie diese Dateien in Ihre Projektstruktur:

| Quelle (`output/`) | Ziel in Ihrem Projekt |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **Hinweis:** `video.h` und `graphics/video/` werden bei jeder neuen Codierung neu generiert; ersetzen Sie diese immer. `video.c` muss nur einmal kopiert werden.

---

## 2. Code-Integration

### 2.1 Header
Binden Sie die Header-Datei in die `.c`-Dateien ein, in denen Sie den Player steuern müssen:

```c
#include "video.h"

```

### 2.2 Control API

Verwenden Sie diese Funktionen, um die Wiedergabe zu verwalten:

```c
// Initialisiert und startet das Video. Nach ResetTasks() aufrufen.
u8 VideoPlayer_Start(void);

// Gibt TRUE zurück, sobald das Video beendet und die Ressourcen freigegeben sind.
bool8 VideoPlayer_IsDone(void);

// Stoppt die Wiedergabe sofort und stellt den Hardware-Zustand wieder her.
void VideoPlayer_ForceStop(void);

```

---

## 3. Implementierungsbeispiel

Das empfohlene Muster ist die Verwaltung des Zustands innerhalb von `gMain.state` in Ihrem Callback:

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
            SetMainCallback2(CB2_YourNextScreen); // Nächster Bildschirm
        break;
    }
}

```

---

## 4. Erweiterte Konfiguration

### Skip-Taste

Die Skip-Taste(n) werden durch Ihre Einstellungen in der Anwendung zum Zeitpunkt der Codierung festgelegt. Sie können diese Konfiguration jedoch manuell überschreiben, indem Sie `VIDEO_SKIP_KEY` in Ihrer Quelldatei definieren, bevor Sie `video.h` einbinden (Sie können eine Bitmaske verwenden, um mehrere Tasten zu kombinieren, z. B. `A_BUTTON | B_BUTTON | START_BUTTON`):

```c
// In Ihrer Quelldatei:
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

Um das Überspringen vollständig zu deaktivieren, verwenden Sie `#define VIDEO_SKIP_KEY 0`.

---

## 5. Fehlerbehebung

* **Fehler: `undefined reference to VideoPlayer_Start`**
Stellen Sie sicher, dass `src/video.c` in das `src/`-Verzeichnis Ihres Projekts kopiert wurde und das Build-System es einbezieht.
* **Fehler: `cannot open graphics/video/video_data.bin`**
Überprüfen Sie, ob der Ordner `graphics/video/` alle von der Anwendung generierten Dateien enthält.
* **Verzerrter Ton oder Lautstärkeschwankungen (ADPCM)**
Stellen Sie sicher, dass `VideoPlayer_Start()` nur einmal beim Starten der Sequenz aufgerufen wird (das `gMain.state`-Muster oben verhindert mehrfache Aufrufe).
