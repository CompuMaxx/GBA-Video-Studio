# GBA Video Studio — Integrazione di progetti di decompilazione

Guida all'integrazione per progetti di decompilazione (come **pokefirered** e **pokeemerald**).

## Dimostrazioni

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 Traduzioni

Questa guida è disponibile nelle seguenti lingue:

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

## Indice

1. [File richiesti](#1-file-richiesti)
2. [Integrazione del codice](#2-integrazione-del-codice)
3. [Esempio di implementazione](#3-esempio-di-implementazione)
4. [Configurazione avanzata](#4-configurazione-avanzata)
5. [Risoluzione dei problemi](#5-risoluzione-dei-problemi)

---

## 1. File richiesti

Dopo aver codificato un video con **GBA Video Studio**, troverai una cartella `output/`. Copia questi file nella struttura del tuo progetto:

| Origine (`output/`) | Destinazione nel tuo progetto |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **Nota:** `video.h` e `graphics/video/` vengono rigenerati ogni volta che esegui una nuova codifica; sostituiscili sempre. `video.c` deve essere copiato solo una volta.

---

## 2. Integrazione del codice

### 2.1 Header
Includi il file header nei file `.c` dove devi controllare il player:

```c
#include "video.h"

```

### 2.2 API di controllo

Usa queste funzioni per gestire la riproduzione:

```c
// Inizializza e avvia il video. Chiama dopo ResetTasks().
u8 VideoPlayer_Start(void);

// Restituisce TRUE una volta terminato il video e liberate le risorse.
bool8 VideoPlayer_IsDone(void);

// Ferma immediatamente la riproduzione e ripristina lo stato dell'hardware.
void VideoPlayer_ForceStop(void);

```

---

## 3. Esempio di implementazione

Il modello consigliato consiste nel gestire lo stato all'interno di `gMain.state` nella tua callback:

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
            SetMainCallback2(CB2_YourNextScreen); // Prossima schermata
        break;
    }
}

```

---

## 4. Configurazione avanzata

### Tasto di salto (Skip)

Il/i tasto/i di salto sono determinati dalle tue impostazioni nell'applicazione al momento della codifica. Tuttavia, puoi sovrascrivere manualmente questa configurazione definendo `VIDEO_SKIP_KEY` nel tuo file sorgente prima di includere `video.h` (puoi usare una bitmask per combinare più pulsanti, es: `A_BUTTON | B_BUTTON | START_BUTTON`):

```c
// Nel tuo file sorgente:
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

Per disabilitare completamente il salto, usa `#define VIDEO_SKIP_KEY 0`.

---

## 5. Risoluzione dei problemi

* **Errore: `undefined reference to VideoPlayer_Start`**
Assicurati che `src/video.c` sia copiato nella directory `src/` del tuo progetto e che il sistema di build lo stia includendo.
* **Errore: `cannot open graphics/video/video_data.bin`**
Verifica che la cartella `graphics/video/` contenga tutti i file generati dall'applicazione.
* **Audio distorto o fluttuazioni di volume (ADPCM)**
Assicurati che `VideoPlayer_Start()` sia chiamato una sola volta all'avvio della sequenza (il modello `gMain.state` sopra riportato impedisce chiamate multiple).
