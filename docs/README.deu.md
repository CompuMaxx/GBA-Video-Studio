<p align="center"><img width="1584" height="594" src="../assets/readme/banner.png" alt="GBA Video Studio" /></p>
<div align="center">
  <a href="https://discord.gg/wsFFExCWFu"><img src="https://img.shields.io/discord/1073012182264066099" alt="Discord"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue" alt="Plattform">
  <img src="https://img.shields.io/badge/python-3.8%2B-blue" alt="Python">
  <img src="https://img.shields.io/badge/license-GPL--3.0-green" alt="Lizenz">
</div>

## GBA Video Studio

**GBA Video Studio** ist eine Desktop-Anwendung zum Konvertieren und Abspielen von Videos auf dem **Game Boy Advance**. Es konvertiert jede Videodatei in eine `.gba`-ROM, die direkt auf Hardware oder Emulator abgespielt werden kann, mit einem vollständigen visuellen Editor zum Zuschneiden, Vorschauen und Konfigurieren jedes Kodierungsparameters.

> ⚠️ Entwickelt für GBA-Entwickler und ROM-Hacker, die eine präzise Kontrolle über die Videokodierung für die GBA-Hardware benötigen.

---

## 🌐 Übersetzungen

Diese README ist in den folgenden Sprachen verfügbar:

<p align="center">
  <a href="../README.md">English</a> | <a href="README.spa.md">Español</a> | <a href="README.brp.md">Português (BR)</a> | <a href="README.fra.md">Français</a> | <a href="README.deu.md">Deutsch</a> | <a href="README.ita.md">Italiano</a> | <a href="README.por.md">Português</a> | <a href="README.nld.md">Nederlands</a> | <a href="README.pol.md">Polski</a><br>
  <a href="README.tur.md">Türkçe</a> | <a href="README.vie.md">Tiếng Việt</a> | <a href="README.ind.md">Bahasa Indonesia</a> | <a href="README.hin.md">हिन्दी</a> | <a href="README.rus.md">Русский</a> | <a href="README.jpn.md">日本語</a> | <a href="README.zhs.md">简体中文</a> | <a href="README.zht.md">繁體中文</a> | <a href="README.kor.md">한국어</a>
</p>

---

## ✨ Funktionen

- **Video-zu-GBA-Konvertierung**
  - Konvertiert jede Videodatei in eine abspielbare GBA-ROM.
  - YUV444-Farbraum mit VQ-Codebuch-Kompression pro GOP.
  - Optionales Floyd-Steinberg-Dithering zur Reduzierung von Farbverläufen.
  - Letterbox, Streckung oder benutzerdefinierter Zuschnitt vor der Kodierung.

- **Visueller Editor**
  - Lädt und zeigt jede Videodatei mit vollständigen Wiedergabesteuerungen vor.
  - Legt Start-/Endmarkierungen fest, um nur einen ausgewählten Bereich zu kodieren.
  - Echtzeit-Vorschau der GBA-Ausgabe (240×160) mit angewendetem Letterbox und Zuschnitt.

- **Kodierungsprofile (Voreinstellungen)**
  - Sechs integrierte Voreinstellungen: Standard, Ausgewogen, Hohe Qualität, Niedrige FPS, Schnelle Kodierung, Kein Audio.
  - Speichert, lädt und verwaltet benutzerdefinierte Voreinstellungen.
  - Vollständige Parameterkontrolle: FPS, Codebuchgröße, K-Means-Iterationen, I-Frame-Intervall, Bewegungskompensation und mehr.

- **Audio-Unterstützung**
  - **PCM**: 8-Bit vorzeichenbehaftetes Mono, jede Abtastrate 6500–44100 Hz. Vollständige Suchunterstützung.
  - **ADPCM**: IMA ADPCM 4-Bit (~50% kleiner), an GBA-freundliche Raten angepasst. Suche deaktiviert.
  - Lautstärkeregelung und Modus ohne Audio.

- **Integration in Dekompilierungsprojekte**
  - Gibt gebrauchsfertige `video.c`, `video.h` und binäre Assets für pret-Projekte (pokefirered, pokeemerald, etc.) aus.
  - Konfigurierbare Überspring-Taste (`VIDEO_SKIP_KEY`).
  - Siehe [`INTEGRATION.deu.md`](INTEGRATION.deu.md) für Integrationsschritte.

- **Mehrsprachige Benutzeroberfläche**
  - Unterstützt 18 Sprachen. Die Sprache kann zur Laufzeit ohne Neustart geändert werden.

- **Aktionen nach dem Export**
  - Optional herunterfahren, in den Ruhezustand versetzen, hibernieren, sperren, abmelden oder beenden nach Abschluss der Kodierung.

---

## 🖼️ Screenshots

<p align="center"><img width="1104" height="806" src="../assets/readme/deu_interface.png" alt="Bild" /></p>

<p align="center"><img width="1071" height="798" src="../assets/readme/result.png" alt="Bild" /></p>

---

## 🔄 Wie es funktioniert

Die Konvertierungspipeline ist für hochleistungsfähige Videokodierung optimiert und nutzt parallele Verarbeitung und Speicherzuordnung (`memmap`), um große Videodateien ohne RAM-Ansammlung zu verarbeiten.

```mermaid
flowchart TD
    A([input.mp4]) --> B[1. FFmpeg-Vortranskodierung]
    B --> C[2. Frame-Extraktion]
    C --> D[3. GOP-Verarbeitung Parallel]
    D --> E[4. Frame-Kodierung Parallel]
    E --> F[5. Audio-Extraktion & -Anpassung]
    F --> G[6. devkitPro-Build]
    G --> H([GBA_Video.gba])

    style A fill:#2d3748,stroke:#4a5568,stroke-width:2px,color:#fff
    style H fill:#2b6cb0,stroke:#3182ce,stroke-width:2px,color:#fff
    classDef steps fill:#1a202c,stroke:#2d3748,stroke-width:1px,color:#e2e8f0;
    class B,C,D,E,F,G steps;
```

### 🛠️ Aufschlüsselung der Pipeline

#### 1. FFmpeg-Vortranskodierung

* **Geometrie:** Optionaler Zuschnitt $\rightarrow$ erzwungene Skalierung auf **240×160** (unterstützt Letterbox oder Streckung).
* **Zeitsteuerung:** Bildratenkonvertierung auf exakte GBA-native FPS-Ziele.
* **Zuschneiden:** Präzise Zeitleistensuche über optionale Startzeitparameter.

#### 2. Frame-Extraktion und Farbmanagement

* **Farbraum:** Direkte Extraktion in den **YUV444**-Farbraum.
* **Dithering:** Optionales **Floyd-Steinberg**-räumliches Fehlerdiffusionsverfahren für optimale 15-Bit-Farbdarstellung.
* **Speicherbedarf:** Frames werden direkt in eine festplattengestützte `memmap`-Matrix gestreamt, was **0% RAM-Ansammlung** selbst bei stundenlangen Videos gewährleistet.

#### 3. GOP-Verarbeitung (Gruppe von Bildern) `Parallel`

* **Segmentierung:** Das Video wird in unabhängige GOPs unterteilt, die aus einem **I-Frame** gefolgt von mehreren **P-Frames** bestehen.
* **Quantisierung:** Trainiert ein lokalisiertes VQ-Codebuch (Vektorquantisierung) pro GOP unter Verwendung des **K-Means**-Clustering-Algorithmus.
* **Optimierung:** Codebücher werden automatisch nach struktureller Nutzungshäufigkeit sortiert, um den Indexierungsaufwand zu minimieren.

#### 4. Frame-Kodierung `Parallel`

* **I-Frames:** Kodiert unter Verwendung vollständiger räumlicher Framedaten in Kombination mit dem lokalen VQ-Codebuch.
* **P-Frames:** Temporale Komprimierung, die nur Delta-Blöcke (veränderte Bereiche) und Bewegungsvektoren relativ zum vorherigen Frame speichert.

#### 5. Audio-Extraktion und Anpassungsfähigkeit

* **PCM-Modus:** Kristallklares, unkomprimiertes Mono-8-Bit-Vorzeichen-Audio mit Ihrer gewählten Abtastrate.
* **ADPCM-Modus:** Komprimiertes 4-Bit-IMA-ADPCM, mathematisch auf die nächste GBA-freundliche Wiedergaberate angepasst, um Ruckler durch Neuabtastung zu vermeiden.

#### 6. Kompilierung

* Der Asset-Compiler bündelt das kodierte Video, die Audio-Binärdatei und die Komponenten der Wiedergabe-Engine.
* Ruft automatisch **devkitPro / make** auf, um alles in eine eigenständige, hardwarekonforme `GBA_Video.gba`-ROM zu verlinken.

---

## 📊 Kodierungsparameter

### Video

| Parameter | Standard | Bereich | Auswirkung |
|---|---|---|---|
| Ziel-FPS | 9.9546 | 5.97 – 14.93 | Höher = flüssiger, größere Datei |
| I-Frame-Intervall | 60 | 1–999 | Kürzer = bessere Suche, größere Datei |
| Differenzschwelle | 2.5 | 0.0–50.0 | Niedriger = schärfer, größere Datei |
| Varianzschwelle | 10.0 | 0.0–100.0 | Trennt flache vs. texturierte Blöcke |
| Farb-Fallback | 10.0 | 0.0–100.0 | Fallback-Distanz für flache Blöcke |
| Erzwinge-I-Schwelle | 0.7 | 0.0–1.0 | Szenenwechsel-I-Frame-Empfindlichkeit |
| Codebuchgröße | 256 | 2–256 | Größer = bessere Qualität |
| K-Means-Iterationen | 200 | 1–2000 | Mehr = bessere Qualität, langsamer |
| I-Frame-Gewicht | 3 | 1–10 | I-Frame-Blockgewicht im Clustering |
| Bewegungsschwelle | 6 | 0–16 | Max. 2×2-Unterblöcke pro 8×8-MC-Block aktualisiert |
| Dithering | aktiviert | aktiviert/deaktiviert | Floyd-Steinberg, vernachlässigbarer Größenunterschied |
| Bewegungskompensation | aktiviert | aktiviert/deaktiviert | Deaktivieren für schnellere Kodierung, größere P-Frames |

### Audio

| Parameter | Standard | Bereich |
|---|---|---|
| Format | PCM | PCM / ADPCM |
| Abtastrate | 18157 Hz | 6500–44100 Hz |
| Lautstärke | 100% | 0–200% |

### GBA-native FPS-Werte

| FPS | Anwendungsfall |
|-----|----------|
| 5.9727 | Minimale Größe |
| 6.6364 | Sehr kompakt |
| 7.4659 | Kompakt |
| 8.5325 | Moderat |
| **9.9546** | **Standard — beste Balance** |
| 11.9455 | Flüssige Bewegung |
| 14.9319 | Maximum (Inhalte mit hoher Bewegung) |

---

## 📦 Dateigrößen-Referenz

| FPS | Video/min | PCM 18157 Hz | ADPCM 18157 Hz | Kein Audio |
|-----|-----------|--------------|----------------|----------|
| 14.9319 | ~6.0 MB | ~6.9 MB | ~6.5 MB | ~6.0 MB |
| **9.9546** | **~4.2 MB** | **~5.0 MB** | **~4.6 MB** | **~4.2 MB** |
| 5.9727 | ~2.5 MB | ~3.3 MB | ~3.0 MB | ~2.5 MB |

32 MB Modulkapazität (ca.):

| FPS | PCM 18157 Hz | ADPCM 18157 Hz | Kein Audio |
|-----|--------------|----------------|----------|
| 14.9319 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~9:45 | ~10:45 | ~12:45 |

---

## 🎮 GBA-Steuerung (eigenständige ROM)

| Taste | PCM | ADPCM |
|--------|-----|-------|
| START / A — Pause / Fortsetzen | ✓ | ✓ |
| B — Stummschalten / Lautschalten | ✓ | ✓ |
| RECHTS — Vorspulen 3s | ✓ | ✗ |
| LINKS — Zurückspulen 3s | ✓ | ✗ |
| SELECT — Steuerung sperren / entsperren | ✓ | ✓ |

> Die Suche (LINKS/RECHTS) ist in ADPCM nicht verfügbar, da der IMA-ADPCM-Prädiktor kumulativ ist — ein Sprung zu einem beliebigen Byte-Offset ohne Vorwärmung würde beschädigtes Audio erzeugen.

---

## 🏗️ Architekturübersicht

Erbaut mit **Python** und **PySide6 / PySide2** (automatische Erkennung basierend auf der Python-Version):

- **`VideoEditor`** — Hauptfenster, verwaltet Videoladung, Vorschau und Export.
- **`VideoController`** — OpenCV-basierte Wiedergabe mit frame-genauer Suche.
- **`PresetManager`** — Integrierte und benutzerdefinierte Kodierungsvoreinstellungen.
- **`VideoEncoderCore`** — GOP-paralleler VQ-Kodierer (K-Means + Bewegungskompensation).
- **`AudioEncoder`** — PCM / IMA ADPCM-Extraktor über mitgeliefertes ffmpeg (imageio-ffmpeg).
- **`Translator` / `ConfigManager`** — Laufzeit-Sprachumschaltung und persistente Konfiguration.

---

## 📦 Installation

### Option 1 — Installer (empfohlen)

Laden Sie von [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases) herunter:

| Installer | Python | OS |
|---|---|---|
| `GBAVideoStudio_Setup.exe` | Integriert | Windows 10 / 11 |
| `GBAVideoStudio_Legacy_Setup.exe` | Integriert | Windows 7 / 8 / 8.1 |

### Option 2 — Tragbar

Laden Sie `GBAVideoStudio_Portable.7z` von [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases) herunter, entpacken Sie es an einen beliebigen Ort und führen Sie `GBAVideoStudio.exe` aus. Keine Installation erforderlich.

| Archiv | Python | OS |
|---|---|---|
| `GBAVideoStudio_Portable.7z` | Gebündelt (PySide2) | Windows 7+ |

> Die tragbare Version registriert ihren Speicherort beim ersten Start in der Windows-Registrierung, damit das integrierte Update-Tool sie unabhängig vom Entpackort finden kann.

---

### Option 3 — Aus dem Quellcode ausführen

#### Anforderungen

| Umgebung | Python | Qt-Backend |
|---|---|---|
| Modern | 3.10+ | PySide6 (automatisch) |
| Legacy | 3.8 / 3.9 | PySide2 5.15.2 (automatisch) |

#### Externe Werkzeuge

- **devkitPro** — installieren Sie die `gba-dev`-Gruppe von [devkitpro.org](https://devkitpro.org/wiki/Getting_Started) (nur für die ROM-Kompilierung erforderlich — die Videokonvertierung funktioniert auch ohne)

> ffmpeg wird automatisch über `imageio-ffmpeg` mitgeliefert — keine separate Installation erforderlich.

#### Schritte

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

## 🚀 Schnellstart

1. **Video öffnen** — Datei → Video öffnen oder `Ctrl+O`.
2. **Bereich festlegen** (optional) — zum Startframe navigieren, `Ctrl+BildAuf` drücken; zum Endframe navigieren, `Ctrl+BildAb` drücken.
3. **Ausgabefilter konfigurieren** — Letterbox aktivieren/deaktivieren, Zuschnitt festlegen (`x,y,w,h`), auf Filter anwenden klicken, um eine Vorschau anzuzeigen.
4. **Voreinstellung wählen** — aus dem Voreinstellungs-Dropdown auswählen (Standard, Ausgewogen, Hohe Qualität, Niedrige FPS, Schnelle Kodierung, Kein Audio) oder einzelne Parameter anpassen.
5. **Ausgabeordner auswählen** — auf Durchsuchen klicken.
6. **ROM erstellen** — auf ROM erstellen klicken. Fortschritt und verstrichene Zeit werden in der Statusleiste angezeigt.
7. **Fertig** — ein Popup zeigt die Speichernutzung (ROM / EWRAM / IWRAM). Die `.gba`-Datei befindet sich in Ihrem Ausgabeordner.

---

## 🧩 Integration in Dekompilierungsprojekte

Nach der Kodierung enthält der `output/`-Ordner alles, was benötigt wird, um das Video in ein pret-Dekompilierungsprojekt einzubetten:

```
output/
  graphics/video/     → kopieren nach <projekt>/graphics/video/  (bei jeder Kodierung neu generiert)
  include/video.h     → kopieren nach <projekt>/include/video.h  (bei jeder Kodierung neu generiert)
  src/video.c         → kopieren nach <projekt>/src/video.c      (einmal kopieren)
  INTEGRATION.deu.md
```

Die vollständige Integrationsanleitung, Task-API-Referenz und Konfiguration der Überspring-Taste finden Sie in [`INTEGRATION.deu.md`](INTEGRATION.deu.md).

---

## ⚙️ Konfiguration und Lokalisierung

- Einstellungen werden in `config.ini` gespeichert und bleiben über Sitzungen hinweg erhalten (Sprache, Ausgabeordner, Vorschaumodus, maximale Worker, Standardvoreinstellung, etc.).
- Die Sprache kann zur Laufzeit über **Einstellungen → Sprache** geändert werden — alle UI-Texte werden sofort aktualisiert, einschließlich Videoinformationen, Voreinstellungsnamen und Speichertabellenköpfe.

---

## 🤝 Mitwirken

1. Forken Sie dieses Repository.
2. Erstellen Sie einen Feature-Branch: `git checkout -b feature/mein-feature`
3. Committen Sie Ihre Änderungen: `git commit -am "Füge mein Feature hinzu"`
4. Pushen: `git push origin feature/mein-feature`
5. Öffnen Sie einen Pull Request.

---

## 🙏 Danksagungen

- **[Ausar's GBA Video Player](https://github.com/ArcheyChen/gba_video)** von ArcheyChen — Architektonische Inspiration für die Videowiedergabe. Die hier verwendete Engine enthält benutzerdefinierte Fehlerbehebungen und kritische IWRAM/EWRAM-Optimierungen.
- **[8ad ADPCM-Codec](https://pineight.com/gba/#8ad)** von Damian Yerrick ("PinoBatch") — Konzeptionelle Grundlage für die IMA-ADPCM-Audiounterstützung, optimiert für bessere Speicherleistung.

---

## 📄 Lizenz

Lizenziert unter der **GNU General Public License v3.0 (GPL-3.0)**.
Abgeleitete Projekte müssen Open Source sein. Siehe [LICENSE](LICENSE) für Details.

---

## 📩 Kontakt & Support

<p align="left">
  <a href="https://discord.gg/wsFFExCWFu">
    <img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord-Server" /><img src="https://img.shields.io/badge/CompuMax_Dev's-gray?style=for-the-badge" alt="Tritt unserem Discord bei" />
  </a>
</p>

Wenn Sie dieses Tool nützlich finden, ziehen Sie in Betracht, seine Entwicklung zu unterstützen:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/compumax)
