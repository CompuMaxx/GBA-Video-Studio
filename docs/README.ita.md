<p align="center"><img width="1584" height="594" src="../assets/readme/banner.png" alt="GBA Video Studio" /></p>
<div align="center">
  <a href="https://discord.gg/wsFFExCWFu"><img src="https://img.shields.io/discord/1073012182264066099" alt="Discord"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue" alt="Piattaforma">
  <img src="https://img.shields.io/badge/python-3.8%2B-blue" alt="Python">
  <img src="https://img.shields.io/badge/license-GPL--3.0-green" alt="Licenza">
</div>

## GBA Video Studio

**GBA Video Studio** è un'applicazione desktop per convertire e riprodurre video sul **Game Boy Advance**. Converte qualsiasi file video in un ROM `.gba` che viene riprodotto direttamente su hardware o emulatore, con un editor visivo completo per tagliare, anteprime e configurare ogni parametro di codifica.

> ⚠️ Progettato per sviluppatori GBA e hacker di ROM che necessitano di un controllo preciso sulla codifica video per l'hardware GBA.

---

## 🌐 Traduzioni

Questo README è disponibile nelle seguenti lingue:

<p align="center">
  <a href="../README.md">English</a> | <a href="README.spa.md">Español</a> | <a href="README.brp.md">Português (BR)</a> | <a href="README.fra.md">Français</a> | <a href="README.deu.md">Deutsch</a> | <a href="README.ita.md">Italiano</a> | <a href="README.por.md">Português</a> | <a href="README.nld.md">Nederlands</a> | <a href="README.pol.md">Polski</a><br>
  <a href="README.tur.md">Türkçe</a> | <a href="README.vie.md">Tiếng Việt</a> | <a href="README.ind.md">Bahasa Indonesia</a> | <a href="README.hin.md">हिन्दी</a> | <a href="README.rus.md">Русский</a> | <a href="README.jpn.md">日本語</a> | <a href="README.zhs.md">简体中文</a> | <a href="README.zht.md">繁體中文</a> | <a href="README.kor.md">한국어</a>
</p>

---

## ✨ Funzionalità

- **Conversione video in GBA**
  - Converte qualsiasi file video in un ROM GBA riproducibile.
  - Spazio colore YUV444 con compressione del codebook VQ per GOP.
  - Dithering Floyd-Steinberg opzionale per ridurre il banding.
  - Letterbox, stiramento o ritaglio personalizzato prima della codifica.

- **Editor visivo**
  - Carica e visualizza in anteprima qualsiasi file video con controlli di riproduzione completi.
  - Imposta marcatori di inizio/fine per codificare solo un intervallo selezionato.
  - Anteprima in tempo reale dell'output GBA (240×160) con letterbox e ritaglio applicati.

- **Profili di codifica (preimpostazioni)**
  - Sei preimpostazioni integrate: Predefinito, Bilanciato, Alta Qualità, Basso FPS, Codifica Veloce, Senza Audio.
  - Salva, ricarica e gestisci preimpostazioni utente personalizzate.
  - Controllo completo dei parametri: FPS, dimensione del codebook, iterazioni K-means, intervallo I-frame, compensazione del movimento e altro.

- **Supporto audio**
  - **PCM**: Mono con segno a 8 bit, qualsiasi frequenza di campionamento 6500–44100 Hz. Supporto completo della ricerca.
  - **ADPCM**: IMA ADPCM a 4 bit (~50% più piccolo), allineato alle frequenze GBA-friendly. Ricerca disabilitata.
  - Regolazione del volume e modalità senza audio.

- **Integrazione con progetti di decompilazione**
  - Genera `video.c`, `video.h` e asset binari pronti all'uso per progetti pret (pokefirered, pokeemerald, ecc.).
  - Tasto di salto configurabile (`VIDEO_SKIP_KEY`).
  - Vedi [`INTEGRATION.ita.md`](INTEGRATION.ita.md) per i passaggi di integrazione.

- **Interfaccia utente multilingue**
  - Supporta 18 lingue. La lingua può essere cambiata in fase di esecuzione senza riavviare.

- **Azioni post-esportazione**
  - Opzionalmente spegni, sospendi, iberna, blocca, esci o chiudi dopo il completamento della codifica.

---

## 🖼️ Screenshot

<p align="center"><img width="1104" height="806" src="../assets/readme/ita_interface.png" alt="Immagine" /></p>

<p align="center"><img width="1071" height="798" src="../assets/readme/result.png" alt="Immagine" /></p>

---

## 🔄 Come Funziona

La pipeline di conversione è ottimizzata per la codifica video ad alte prestazioni, sfruttando l'elaborazione parallela e il mapping della memoria (`memmap`) per gestire file video pesanti senza accumulo di RAM.

```mermaid
flowchart TD
    A([input.mp4]) --> B[1. Pre-transcodifica FFmpeg]
    B --> C[2. Estrazione Frame]
    C --> D[3. Elaborazione GOP Parallela]
    D --> E[4. Codifica Frame Parallela]
    E --> F[5. Estrazione e Adattamento Audio]
    F --> G[6. Build devkitPro]
    G --> H([GBA_Video.gba])

    style A fill:#2d3748,stroke:#4a5568,stroke-width:2px,color:#fff
    style H fill:#2b6cb0,stroke:#3182ce,stroke-width:2px,color:#fff
    classDef steps fill:#1a202c,stroke:#2d3748,stroke-width:1px,color:#e2e8f0;
    class B,C,D,E,F,G steps;
```

### 🛠️ Dettaglio della Pipeline

#### 1. Pre-transcodifica FFmpeg

* **Geometria:** Ritaglio opzionale $\rightarrow$ ridimensionamento forzato a **240×160** (supporta letterbox o stiramento).
* **Temporizzazione:** Conversione del frame rate verso obiettivi FPS nativi GBA esatti.
* **Taglio:** Ricerca precisa sulla timeline tramite parametri di tempo di inizio opzionali.

#### 2. Estrazione Frame e Gestione del Colore

* **Spazio Colore:** Estratto direttamente nello spazio colore **YUV444**.
* **Dithering:** Diffusione dell'errore spaziale **Floyd-Steinberg** opzionale per una rappresentazione ottimale del colore a 15 bit.
* **Impronta di Memoria:** I frame vengono trasmessi direttamente in una matrice `memmap` supportata da disco, garantendo **0% di accumulo di RAM** anche su video di un'ora.

#### 3. Elaborazione GOP (Gruppo di Immagini) `in Parallelo`

* **Segmentazione:** Il video viene suddiviso in GOP indipendenti costituiti da un **I-frame** seguito da più **P-frame**.
* **Quantizzazione:** Addestra un codebook VQ (Quantizzazione Vettoriale) localizzato per GOP utilizzando l'algoritmo di clustering **K-means**.
* **Ottimizzazione:** I codebook vengono automaticamente ordinati per frequenza di utilizzo strutturale per ridurre al minimo l'overhead di indicizzazione.

#### 4. Codifica Frame `in Parallelo`

* **I-frame:** Codificati utilizzando dati spaziali a frame completo combinati con il codebook VQ locale.
* **P-frame:** Compressione temporale che memorizza solo i blocchi delta (aree modificate) e i vettori di movimento relativi al frame precedente.

#### 5. Estrazione e Adattabilità dell'Audio

* **Modalità PCM:** Audio mono con segno a 8 bit non compresso e nitido alla frequenza di campionamento scelta.
* **Modalità ADPCM:** Audio IMA ADPCM a 4 bit compresso, matematicamente allineato alla frequenza di riproduzione GBA-friendly più vicina per evitare balbettii dovuti al ricampionamento.

#### 6. Compilazione

* Il compilatore di asset raggruppa il video codificato, il binario audio e i componenti del motore di riproduzione.
* Richiama automaticamente **devkitPro / make** per collegare tutto in un ROM `GBA_Video.gba` autonomo e compatibile con l'hardware.

---

## 📊 Parametri di Codifica

### Video

| Parametro | Predefinito | Intervallo | Effetto |
|---|---|---|---|
| FPS Target | 9.9546 | 5.97 – 14.93 | Più alto = più fluido, file più grande |
| Intervallo I-frame | 60 | 1–999 | Più corto = migliore ricerca, file più grande |
| Soglia Differenza | 2.5 | 0.0–50.0 | Più bassa = più nitido, file più grande |
| Soglia Varianza | 10.0 | 0.0–100.0 | Separa blocchi piatti vs. strutturati |
| Fallback Colore | 10.0 | 0.0–100.0 | Distanza di fallback per blocchi piatti |
| Soglia Force I | 0.7 | 0.0–1.0 | Sensibilità I-frame per cambio scena |
| Dimensione Codebook | 256 | 2–256 | Più grande = migliore qualità |
| Iterazioni K-means | 200 | 1–2000 | Più = migliore qualità, più lento |
| Peso I-frame | 3 | 1–10 | Peso del blocco I-frame nel clustering |
| Soglia Movimento | 6 | 0–16 | Max sub-blocchi 2×2 aggiornati per blocco MC 8×8 |
| Dithering | attivo | attivo/disattivo | Floyd-Steinberg, differenza di dimensioni trascurabile |
| Compensazione Movimento | attiva | attiva/disattiva | Disattiva per codifica più veloce, P-frame più grandi |

### Audio

| Parametro | Predefinito | Intervallo |
|---|---|---|
| Formato | PCM | PCM / ADPCM |
| Frequenza di Campionamento | 18157 Hz | 6500–44100 Hz |
| Volume | 100% | 0–200% |

### Valori FPS nativi GBA

| FPS | Caso d'uso |
|-----|----------|
| 5.9727 | Dimensione minima |
| 6.6364 | Molto compatto |
| 7.4659 | Compatto |
| 8.5325 | Moderato |
| **9.9546** | **Predefinito — miglior equilibrio** |
| 11.9455 | Movimento fluido |
| 14.9319 | Massimo (contenuto ad alto movimento) |

---

## 📦 Riferimento Dimensioni File

| FPS | Video/min | PCM 18157 Hz | ADPCM 18157 Hz | Senza audio |
|-----|-----------|--------------|----------------|----------|
| 14.9319 | ~6.0 MB | ~6.9 MB | ~6.5 MB | ~6.0 MB |
| **9.9546** | **~4.2 MB** | **~5.0 MB** | **~4.6 MB** | **~4.2 MB** |
| 5.9727 | ~2.5 MB | ~3.3 MB | ~3.0 MB | ~2.5 MB |

Capacità cartuccia 32 MB (circa):

| FPS | PCM 18157 Hz | ADPCM 18157 Hz | Senza audio |
|-----|--------------|----------------|----------|
| 14.9319 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~9:45 | ~10:45 | ~12:45 |

---

## 🎮 Controlli GBA (ROM autonomo)

| Pulsante | PCM | ADPCM |
|--------|-----|-------|
| START / A — Pausa / Riprendi | ✓ | ✓ |
| B — Silenzioso / Attiva audio | ✓ | ✓ |
| DESTRA — Avanti veloce 3s | ✓ | ✗ |
| SINISTRA — Riavvolgi 3s | ✓ | ✗ |
| SELECT — Blocca / sblocca controlli | ✓ | ✓ |

> La ricerca (SINISTRA/DESTRA) non è disponibile in ADPCM perché il predittore IMA ADPCM è cumulativo — saltare a un offset di byte arbitrario senza riscaldamento produrrebbe audio corrotto.

---

## 🏗️ Panoramica dell'Architettura

Costruito con **Python** e **PySide6 / PySide2** (rilevati automaticamente in base alla versione di Python):

- **`VideoEditor`** — finestra principale, gestisce il caricamento, l'anteprima e l'esportazione dei video.
- **`VideoController`** — riproduzione basata su OpenCV con ricerca precisa per frame.
- **`PresetManager`** — preimpostazioni di codifica integrate e definite dall'utente.
- **`VideoEncoderCore`** — codificatore VQ parallelo per GOP (K-means + compensazione del movimento).
- **`AudioEncoder`** — estrattore PCM / IMA ADPCM tramite ffmpeg incluso (imageio-ffmpeg).
- **`Translator` / `ConfigManager`** — cambio lingua in fase di esecuzione e configurazione persistente.

---

## 📦 Installazione

### Opzione 1 — Installer (consigliato)

Scarica da [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases):

| Installer | Python | SO |
|---|---|---|
| `GBAVideoStudio_Setup.exe` | Incluso | Windows 10 / 11 |
| `GBAVideoStudio_Legacy_Setup.exe` | Incluso | Windows 7 / 8 / 8.1 |

### Opzione 2 — Portatile

Scarica `GBAVideoStudio_Portable.7z` da [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases), estrai ovunque ed esegui `GBAVideoStudio.exe`. Nessuna installazione richiesta.

| Archivio | Python | SO |
|---|---|---|
| `GBAVideoStudio_Portable.7z` | Incluso (PySide2) | Windows 7+ |

> La versione portatile registra la sua posizione nel registro di Windows al primo avvio in modo che l'aggiornatore integrato possa localizzarla indipendentemente da dove viene estratta.

---

### Opzione 3 — Esegui dal sorgente

#### Requisiti

| Ambiente | Python | Backend Qt |
|---|---|---|
| Moderno | 3.10+ | PySide6 (auto) |
| Legacy | 3.8 / 3.9 | PySide2 5.15.2 (auto) |

#### Strumenti esterni

- **devkitPro** — installa il gruppo `gba-dev` da [devkitpro.org](https://devkitpro.org/wiki/Getting_Started) (richiesto solo per la compilazione del ROM — la conversione video funziona senza)

> ffmpeg è incluso automaticamente tramite `imageio-ffmpeg` — non è richiesta alcuna installazione separata.

#### Passaggi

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

## 🚀 Avvio Rapido

1. **Apri un video** — File → Apri Video o `Ctrl+O`.
2. **Imposta l'intervallo** (opzionale) — naviga al frame iniziale, premi `Ctrl+PageUp`; naviga al frame finale, premi `Ctrl+PageDown`.
3. **Configura i filtri di output** — attiva/disattiva Letterbox, imposta Ritaglio (`x,y,w,h`), clicca Applica Filtri per l'anteprima.
4. **Scegli una preimpostazione** — seleziona dal menu a tendina Preimpostazioni (Predefinito, Bilanciato, Alta Qualità, Basso FPS, Codifica Veloce, Senza Audio) o regola i singoli parametri.
5. **Seleziona la cartella di output** — clicca Sfoglia.
6. **Costruisci il ROM** — clicca Costruisci ROM. L'avanzamento e il tempo trascorso sono mostrati nella barra di stato.
7. **Fatto** — un popup mostra l'utilizzo della memoria (ROM / EWRAM / IWRAM). Il file `.gba` si trova nella tua cartella di output.

---

## 🧩 Integrazione con Progetti di Decompilazione

Dopo la codifica, la cartella `output/` contiene tutto il necessario per incorporare il video in un progetto di decompilazione pret:

```
output/
  graphics/video/     → copia in <progetto>/graphics/video/  (rigenerato ad ogni codifica)
  include/video.h     → copia in <progetto>/include/video.h  (rigenerato ad ogni codifica)
  src/video.c         → copia in <progetto>/src/video.c      (copia una volta)
  INTEGRATION.ita.md
```

Consulta [`INTEGRATION.ita.md`](INTEGRATION.ita.md) per la guida completa all'integrazione, il riferimento API delle Task e la configurazione del tasto di salto.

---

## ⚙️ Configurazione e Localizzazione

- Le impostazioni sono memorizzate in `config.ini` e persistono tra le sessioni (lingua, cartella di output, modalità anteprima, worker massimi, preimpostazione predefinita, ecc.).
- La lingua può essere cambiata in fase di esecuzione tramite **Impostazioni → Lingua** — tutte le stringhe dell'interfaccia vengono aggiornate immediatamente, incluse le informazioni video, i nomi delle preimpostazioni e le intestazioni delle tabelle di memoria.

---

## 🤝 Contribuire

1. Fai un fork di questo repository.
2. Crea un branch per la funzionalità: `git checkout -b feature/mia-funzionalita`
3. Effettua il commit delle tue modifiche: `git commit -am "Aggiungi la mia funzionalità"`
4. Pusha: `git push origin feature/mia-funzionalita`
5. Apri una Pull Request.

---

## 🙏 Ringraziamenti

- **[Lettore Video GBA di Ausar](https://github.com/ArcheyChen/gba_video)** di ArcheyChen — Ispirazione architetturale per la riproduzione video. Il motore qui utilizzato presenta correzioni di bug personalizzate e ottimizzazioni critiche IWRAM/EWRAM.
- **[Codec ADPCM 8ad](https://pineight.com/gba/#8ad)** di Damian Yerrick ("PinoBatch") — Base concettuale per il supporto audio IMA ADPCM, ottimizzato per prestazioni di memoria migliori.

---

## 📄 Licenza

Concesso in licenza sotto **GNU General Public License v3.0 (GPL-3.0)**.
I progetti derivati devono essere open source. Vedi [LICENSE](LICENSE) per i dettagli.

---

## 📩 Contatto e Supporto

<p align="left">
  <a href="https://discord.gg/wsFFExCWFu">
    <img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Server Discord" /><img src="https://img.shields.io/badge/CompuMax_Dev's-gray?style=for-the-badge" alt="Unisciti al nostro Discord" />
  </a>
</p>

Se trovi utile questo strumento, considera di supportare il suo sviluppo:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/compumax)
