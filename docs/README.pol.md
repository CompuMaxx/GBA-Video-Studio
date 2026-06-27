<p align="center"><img width="1584" height="594" src="../assets/readme/banner.png" alt="GBA Video Studio" /></p>
<div align="center">
  <a href="https://discord.gg/wsFFExCWFu"><img src="https://img.shields.io/discord/1073012182264066099" alt="Discord"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue" alt="Platforma">
  <img src="https://img.shields.io/badge/python-3.8%2B-blue" alt="Python">
  <img src="https://img.shields.io/badge/license-GPL--3.0-green" alt="Licencja">
</div>

## GBA Video Studio

**GBA Video Studio** to aplikacja komputerowa do konwersji i odtwarzania wideo na **Game Boy Advance**. Konwertuje dowolny plik wideo na ROM `.gba`, który odtwarza się bezpośrednio na sprzęcie lub emulatorze, z pełnym edytorem wizualnym do przycinania, podglądu i konfiguracji każdego parametru kodowania.

> ⚠️ Zaprojektowany dla programistów GBA i hakerów ROM, którzy potrzebują precyzyjnej kontroli nad kodowaniem wideo dla sprzętu GBA.

---

## 🌐 Tłumaczenia

Ten README jest dostępny w następujących językach:

<p align="center">
  <a href="../README.md">English</a> | <a href="README.spa.md">Español</a> | <a href="README.brp.md">Português (BR)</a> | <a href="README.fra.md">Français</a> | <a href="README.deu.md">Deutsch</a> | <a href="README.ita.md">Italiano</a> | <a href="README.por.md">Português</a> | <a href="README.nld.md">Nederlands</a> | <a href="README.pol.md">Polski</a><br>
  <a href="README.tur.md">Türkçe</a> | <a href="README.vie.md">Tiếng Việt</a> | <a href="README.ind.md">Bahasa Indonesia</a> | <a href="README.hin.md">हिन्दी</a> | <a href="README.rus.md">Русский</a> | <a href="README.jpn.md">日本語</a> | <a href="README.zhs.md">简体中文</a> | <a href="README.zht.md">繁體中文</a> | <a href="README.kor.md">한국어</a>
</p>

---

## ✨ Funkcje

- **Konwersja wideo do GBA**
  - Konwertuje dowolny plik wideo na odtwarzalny ROM GBA.
  - Przestrzeń kolorów YUV444 z kompresją VQ codebook na GOP.
  - Opcjonalne dithering Floyd-Steinberg w celu zmniejszenia pasmowości.
  - Letterbox, rozciąganie lub niestandardowe przycinanie przed kodowaniem.

- **Edytor wizualny**
  - Ładuje i wyświetla podgląd dowolnego pliku wideo z pełnymi elementami sterującymi odtwarzaniem.
  - Ustawia znaczniki początku/końca, aby kodować tylko wybrany zakres.
  - Podgląd wyjścia GBA w czasie rzeczywistym (240×160) z zastosowanym letterboxem i przycięciem.

- **Profile kodowania (presety)**
  - Sześć wbudowanych presetów: Domyślny, Zrównoważony, Wysoka Jakość, Niska FPS, Szybkie Kodowanie, Bez Audio.
  - Zapisywanie, przeładowywanie i zarządzanie niestandardowymi presetami użytkownika.
  - Pełna kontrola parametrów: FPS, rozmiar codebooka, iteracje K-means, interwał I-frame, kompensacja ruchu i więcej.

- **Obsługa audio**
  - **PCM**: 8-bitowy mono ze znakiem, dowolna częstotliwość próbkowania 6500–44100 Hz. Pełna obsługa przewijania.
  - **ADPCM**: IMA ADPCM 4-bitowy (~50% mniejszy), dopasowany do przyjaznych dla GBA szybkości. Przewijanie wyłączone.
  - Regulacja głośności i tryb bez audio.

- **Integracja z projektami dekompilacji**
  - Generuje gotowe do użycia `video.c`, `video.h` i zasoby binarne dla projektów pret (pokefirered, pokeemerald, itp.).
  - Konfigurowalny klawisz pomijania (`VIDEO_SKIP_KEY`).
  - Zobacz [`INTEGRATION.pol.md`](INTEGRATION.pol.md) dla kroków integracji.

- **Wielojęzyczny interfejs użytkownika**
  - Obsługuje 18 języków. Język można zmienić w czasie wykonywania bez restartu.

- **Akcje po eksporcie**
  - Opcjonalnie wyłącz, uśpij, hibernuj, zablokuj, wyloguj lub zamknij po zakończeniu kodowania.

---

## 🖼️ Zrzuty ekranu

<p align="center"><img width="1104" height="806" src="../assets/readme/pol_interface.png" alt="Obraz" /></p>

<p align="center"><img width="1071" height="798" src="../assets/readme/result.png" alt="Obraz" /></p>

---

## 🔄 Jak to działa

Potok konwersji jest zoptymalizowany pod kątem wydajnego kodowania wideo, wykorzystując przetwarzanie równoległe i mapowanie pamięci (`memmap`) do obsługi ciężkich plików wideo bez akumulacji RAM.

```mermaid
flowchart TD
    A([input.mp4]) --> B[1. Wstępna transkodacja FFmpeg]
    B --> C[2. Ekstrakcja Klatek]
    C --> D[3. Przetwarzanie GOP Równoległe]
    D --> E[4. Kodowanie Klatek Równoległe]
    E --> F[5. Ekstrakcja i Adaptacja Audio]
    F --> G[6. Budowanie devkitPro]
    G --> H([GBA_Video.gba])

    style A fill:#2d3748,stroke:#4a5568,stroke-width:2px,color:#fff
    style H fill:#2b6cb0,stroke:#3182ce,stroke-width:2px,color:#fff
    classDef steps fill:#1a202c,stroke:#2d3748,stroke-width:1px,color:#e2e8f0;
    class B,C,D,E,F,G steps;
```

### 🛠️ Szczegóły Potoku

#### 1. Wstępna transkodacja FFmpeg

* **Geometria:** Opcjonalne przycięcie $\rightarrow$ wymuszone skalowanie do **240×160** (obsługuje letterbox lub rozciąganie).
* **Czas:** Konwersja liczby klatek na sekundę do dokładnych celów FPS natywnych dla GBA.
* **Przycinanie:** Precyzyjne przewijanie osi czasu za pomocą opcjonalnych parametrów czasu rozpoczęcia.

#### 2. Ekstrakcja Klatek i Zarządzanie Kolorem

* **Przestrzeń Kolorów:** Wyodrębniona bezpośrednio do przestrzeni kolorów **YUV444**.
* **Dithering:** Opcjonalna przestrzenna dyfuzja błędów **Floyd-Steinberg** dla optymalnej reprezentacji kolorów 15-bitowych.
* **Ślad Pamięci:** Klatki są przesyłane bezpośrednio do macierzy `memmap` wspieranej dyskiem, zapewniając **0% akumulacji RAM** nawet na godzinnych filmach.

#### 3. Przetwarzanie GOP (Grupa Obrazów) `Równoległe`

* **Segmentacja:** Wideo jest dzielone na niezależne GOP składające się z jednej **I-klatki** i kilku **P-klatek**.
* **Kwantyzacja:** Trenuje zlokalizowany codebook VQ (Kwantyzacja Wektorowa) na GOP przy użyciu algorytmu grupowania **K-means**.
* **Optymalizacja:** Codebooki są automatycznie sortowane według częstotliwości użycia strukturalnego, aby zminimalizować narzut indeksowania.

#### 4. Kodowanie Klatek `Równoległe`

* **I-klatki:** Kodowane przy użyciu pełnych danych przestrzennych klatki połączonych z lokalnym codebookiem VQ.
* **P-klatki:** Kompresja czasowa, która przechowuje tylko bloki delta (zmienione obszary) i wektory ruchu względem poprzedniej klatki.

#### 5. Ekstrakcja i Adaptowalność Audio

* **Tryb PCM:** Wyraźne, nieskompresowane mono ze znakiem 8-bitowe audio przy wybranej częstotliwości próbkowania.
* **Tryb ADPCM:** Skompresowane 4-bitowe IMA ADPCM, matematycznie dopasowane do najbliższej przyjaznej dla GBA szybkości odtwarzania, aby uniknąć zacinania spowodowanego ponownym próbkowaniem.

#### 6. Kompilacja

* Kompilator zasobów łączy zakodowane wideo, binarny plik audio i komponenty silnika odtwarzania.
* Automatycznie wywołuje **devkitPro / make** aby połączyć wszystko w samodzielny, zgodny ze sprzętem ROM `GBA_Video.gba`.

---

## 📊 Parametry Kodowania

### Wideo

| Parametr | Domyślny | Zakres | Efekt |
|---|---|---|---|
| Docelowe FPS | 9.9546 | 5.97 – 14.93 | Wyższe = płynniejsze, większy plik |
| Interwał I-klatki | 60 | 1–999 | Krótszy = lepsze przewijanie, większy plik |
| Próg Różnicy | 2.5 | 0.0–50.0 | Niższy = ostrzejszy, większy plik |
| Próg Wariancji | 10.0 | 0.0–100.0 | Oddziela bloki płaskie vs. teksturowane |
| Fallback Koloru | 10.0 | 0.0–100.0 | Dystans fallback dla bloków płaskich |
| Próg Wymuszenia I | 0.7 | 0.0–1.0 | Czułość I-klatki przy zmianie sceny |
| Rozmiar Codebooka | 256 | 2–256 | Większy = lepsza jakość |
| Iteracje K-means | 200 | 1–2000 | Więcej = lepsza jakość, wolniejsze |
| Waga I-klatki | 3 | 1–10 | Waga bloku I-klatki w grupowaniu |
| Próg Ruchu | 6 | 0–16 | Maks. podbloków 2×2 aktualizowanych na blok MC 8×8 |
| Dithering | włączony | włączony/wyłączony | Floyd-Steinberg, pomijalna różnica rozmiaru |
| Kompensacja Ruchu | włączona | włączona/wyłączona | Wyłącz dla szybszego kodowania, większe P-klatki |

### Audio

| Parametr | Domyślny | Zakres |
|---|---|---|
| Format | PCM | PCM / ADPCM |
| Częstotliwość Próbkowania | 18157 Hz | 6500–44100 Hz |
| Głośność | 100% | 0–200% |

### Natywne dla GBA wartości FPS

| FPS | Zastosowanie |
|-----|----------|
| 5.9727 | Minimalny rozmiar |
| 6.6364 | Bardzo kompaktowy |
| 7.4659 | Kompaktowy |
| 8.5325 | Umiarkowany |
| **9.9546** | **Domyślny — najlepsza równowaga** |
| 11.9455 | Płynny ruch |
| 14.9319 | Maksymalny (treści o dużym ruchu) |

---

## 📦 Referencyjny Rozmiar Pliku

| FPS | Wideo/min | PCM 18157 Hz | ADPCM 18157 Hz | Bez audio |
|-----|-----------|--------------|----------------|----------|
| 14.9319 | ~6.0 MB | ~6.9 MB | ~6.5 MB | ~6.0 MB |
| **9.9546** | **~4.2 MB** | **~5.0 MB** | **~4.6 MB** | **~4.2 MB** |
| 5.9727 | ~2.5 MB | ~3.3 MB | ~3.0 MB | ~2.5 MB |

Pojemność kartridża 32 MB (ok.):

| FPS | PCM 18157 Hz | ADPCM 18157 Hz | Bez audio |
|-----|--------------|----------------|----------|
| 14.9319 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~9:45 | ~10:45 | ~12:45 |

---

## 🎮 Sterowanie GBA (samodzielny ROM)

| Przycisk | PCM | ADPCM |
|--------|-----|-------|
| START / A — Pauza / Wznów | ✓ | ✓ |
| B — Wycisz / Przywróć dźwięk | ✓ | ✓ |
| PRAWO — Przewiń do przodu 3s | ✓ | ✗ |
| LEWO — Przewiń do tyłu 3s | ✓ | ✗ |
| SELECT — Zablokuj / odblokuj sterowanie | ✓ | ✓ |

> Przewijanie (LEWO/PRAWO) nie jest dostępne w ADPCM, ponieważ predyktor IMA ADPCM jest kumulatywny — skok do dowolnego przesunięcia bajtów bez rozgrzania spowodowałby uszkodzenie audio.

---

## 🏗️ Przegląd Architektury

Zbudowany w **Python** i **PySide6 / PySide2** (wykrywane automatycznie na podstawie wersji Pythona):

- **`VideoEditor`** — główne okno, zarządza ładowaniem, podglądem i eksportem wideo.
- **`VideoController`** — odtwarzanie oparte na OpenCV z precyzyjnym przewijaniem klatek.
- **`PresetManager`** — wbudowane i zdefiniowane przez użytkownika presety kodowania.
- **`VideoEncoderCore`** — równoległy koder VQ na GOP (K-means + kompensacja ruchu).
- **`AudioEncoder`** — ekstraktor PCM / IMA ADPCM przez dołączony ffmpeg (imageio-ffmpeg).
- **`Translator` / `ConfigManager`** — przełączanie języka w czasie wykonywania i trwała konfiguracja.

---

## 📦 Instalacja

### Opcja 1 — Instalator (zalecany)

Pobierz z [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases):

| Instalator | Python | System |
|---|---|---|
| `GBAVideoStudio_Setup.exe` | Dołączony | Windows 10 / 11 |
| `GBAVideoStudio_Legacy_Setup.exe` | Dołączony | Windows 7 / 8 / 8.1 |

### Opcja 2 — Przenośna

Pobierz `GBAVideoStudio_Portable.7z` z [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases), rozpakuj w dowolnym miejscu i uruchom `GBAVideoStudio.exe`. Nie wymaga instalacji.

| Archiwum | Python | System |
|---|---|---|
| `GBAVideoStudio_Portable.7z` | Dołączony (PySide2) | Windows 7+ |

> Wersja przenośna rejestruje swoją lokalizację w rejestrze Windows przy pierwszym uruchomieniu, aby wbudowany aktualizator mógł ją zlokalizować niezależnie od miejsca rozpakowania.

---

### Opcja 3 — Uruchom ze źródła

#### Wymagania

| Środowisko | Python | Backend Qt |
|---|---|---|
| Nowoczesne | 3.10+ | PySide6 (automatyczny) |
| Starsze | 3.8 / 3.9 | PySide2 5.15.2 (automatyczny) |

#### Narzędzia zewnętrzne

- **devkitPro** — zainstaluj grupę `gba-dev` z [devkitpro.org](https://devkitpro.org/wiki/Getting_Started) (wymagane tylko do kompilacji ROM — konwersja wideo działa bez niego)

> ffmpeg jest dołączany automatycznie przez `imageio-ffmpeg` — nie wymaga osobnej instalacji.

#### Kroki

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

## 🚀 Szybki Start

1. **Otwórz wideo** — Plik → Otwórz Wideo lub `Ctrl+O`.
2. **Ustaw zakres** (opcjonalnie) — przejdź do klatki początkowej, naciśnij `Ctrl+PageUp`; przejdź do klatki końcowej, naciśnij `Ctrl+PageDown`.
3. **Skonfiguruj filtry wyjściowe** — włącz/wyłącz Letterbox, ustaw Przycięcie (`x,y,w,h`), kliknij Zastosuj Filtry aby wyświetlić podgląd.
4. **Wybierz preset** — wybierz z rozwijanej listy Presetów (Domyślny, Zrównoważony, Wysoka Jakość, Niska FPS, Szybkie Kodowanie, Bez Audio) lub dostosuj poszczególne parametry.
5. **Wybierz folder wyjściowy** — kliknij Przeglądaj.
6. **Zbuduj ROM** — kliknij Zbuduj ROM. Postęp i czas wykonania są wyświetlane na pasku stanu.
7. **Gotowe** — okno pop-up pokazuje zużycie pamięci (ROM / EWRAM / IWRAM). Plik `.gba` znajduje się w Twoim folderze wyjściowym.

---

## 🧩 Integracja z Projektami Dekompilacji

Po kodowaniu folder `output/` zawiera wszystko, co potrzebne do osadzenia wideo w projekcie dekompilacji pret:

```
output/
  graphics/video/     → skopiuj do <projekt>/graphics/video/  (regenerowane przy każdym kodowaniu)
  include/video.h     → skopiuj do <projekt>/include/video.h  (regenerowane przy każdym kodowaniu)
  src/video.c         → skopiuj do <projekt>/src/video.c      (skopiuj raz)
  INTEGRATION.pol.md
```

Pełny przewodnik integracji, referencja API Task i konfiguracja klawisza pomijania znajdują się w [`INTEGRATION.pol.md`](INTEGRATION.pol.md).

---

## ⚙️ Konfiguracja i Lokalizacja

- Ustawienia są przechowywane w `config.ini` i utrzymują się między sesjami (język, folder wyjściowy, tryb podglądu, maksymalna liczba wątków, domyślny preset, itp.).
- Język można zmienić w czasie wykonywania poprzez **Ustawienia → Język** — wszystkie napisy UI są natychmiast aktualizowane, w tym informacje o wideo, nazwy presetów i nagłówki tabel pamięci.

---

## 🤝 Współpraca

1. Sforkuj to repozytorium.
2. Utwórz gałąź funkcji: `git checkout -b feature/moja-funkcja`
3. Zatwierdź zmiany: `git commit -am "Dodaj moją funkcję"`
4. Wyślij: `git push origin feature/moja-funkcja`
5. Otwórz Pull Request.

---

## 🙏 Podziękowania

- **[Odtwarzacz Wideo GBA Ausara](https://github.com/ArcheyChen/gba_video)** autorstwa ArcheyChen — Inspiracja architektoniczna dla odtwarzania wideo. Silnik używany tutaj zawiera niestandardowe poprawki błędów i krytyczne optymalizacje IWRAM/EWRAM.
- **[Kodek ADPCM 8ad](https://pineight.com/gba/#8ad)** autorstwa Damiana Yerricka ("PinoBatch") — Podstawa koncepcyjna dla obsługi audio IMA ADPCM, zoptymalizowana pod kątem lepszej wydajności pamięci.

---

## 📄 Licencja

Licencjonowany na warunkach **GNU General Public License v3.0 (GPL-3.0)**.
Projekty pochodne muszą być open source. Szczegóły w [LICENSE](LICENSE).

---

## 📩 Kontakt i Wsparcie

<p align="left">
  <a href="https://discord.gg/wsFFExCWFu">
    <img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Serwer Discord" /><img src="https://img.shields.io/badge/CompuMax_Dev's-gray?style=for-the-badge" alt="Dołącz do naszego Discorda" />
  </a>
</p>

Jeśli uważasz to narzędzie za przydatne, rozważ wsparcie jego rozwoju:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/compumax)
