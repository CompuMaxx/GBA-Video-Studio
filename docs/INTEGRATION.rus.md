# GBA Video Studio — Integratie met decompileringsprojecten

Integratiegids voor decompileringsprojecten (zoals **pokefirered** en **pokeemerald**).

## Демонстрации

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 Vertalingen

Deze gids is beschikbaar in de volgende talen:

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

## Inhoudsopgave

1. [Vereiste bestanden](#1-vereiste-bestanden)
2. [Code-integratie](#2-code-integratie)
3. [Implementatievoorbeeld](#3-implementatievoorbeeld)
4. [Geavanceerde configuratie](#4-geavanceerde-configuratie)
5. [Probleemoplossing](#5-probleemoplossing)

---

## 1. Vereiste bestanden

Na het coderen van een video met **GBA Video Studio**, vindt u een `output/`-map. Kopieer deze bestanden naar uw projectstructuur:

| Bron (`output/`) | Bestemming in uw project |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **Opmerking:** `video.h` en `graphics/video/` worden telkens opnieuw gegenereerd wanneer u een nieuwe codering uitvoert; vervang ze altijd. `video.c` hoeft slechts één keer gekopieerd te worden.

---

## 2. Code-integratie

### 2.1 Header
Voeg het header-bestand toe in de `.c`-bestanden waar u de speler wilt aansturen:

```c
#include "video.h"

```

### 2.2 Control API

Gebruik deze functies om de weergave te beheren:

```c
// Initialiseer en start de video. Roep aan na ResetTasks().
u8 VideoPlayer_Start(void);

// Geeft TRUE terug zodra de video is afgelopen en bronnen zijn vrijgegeven.
bool8 VideoPlayer_IsDone(void);

// Stop de weergave onmiddellijk en herstel de hardwarestatus.
void VideoPlayer_ForceStop(void);

```

---

## 3. Implementatievoorbeeld

Het aanbevolen patroon is om de status te beheren binnen `gMain.state` in uw callback:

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
            SetMainCallback2(CB2_YourNextScreen); // Volgend scherm
        break;
    }
}

```

---

## 4. Geavanceerde configuratie

### Skip-toets

De skip-toets(en) worden bepaald door uw instellingen in de applicatie op het moment van codering. U kunt deze configuratie echter handmatig overschrijven door `VIDEO_SKIP_KEY` in uw bronbestand te definiëren voordat u `video.h` toevoegt (u kunt een bitmasker gebruiken om meerdere knoppen te combineren, bijv. `A_BUTTON | B_BUTTON | START_BUTTON`):

```c
// In uw bronbestand:
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

Om skippen volledig uit te schakelen, gebruikt u `#define VIDEO_SKIP_KEY 0`.

---

## 5. Probleemoplossing

* **Fout: `undefined reference to VideoPlayer_Start`**
Zorg ervoor dat `src/video.c` naar de `src/`-map van uw project is gekopieerd en dat het build-systeem het opneemt.
* **Fout: `cannot open graphics/video/video_data.bin`**
Controleer of de map `graphics/video/` alle door de applicatie gegenereerde bestanden bevat.
* **Vervormde audio of volumeschommelingen (ADPCM)**
Zorg ervoor dat `VideoPlayer_Start()` slechts één keer wordt aangeroepen bij het starten van de sequentie (het `gMain.state`-patroon hierboven voorkomt meervoudige aanroepen).
