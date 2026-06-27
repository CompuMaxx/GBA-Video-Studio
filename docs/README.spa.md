<p align="center"><img width="1584" height="594" src="../assets/readme/banner.png" alt="GBA Video Studio" /></p>
<div align="center">
  <a href="https://discord.gg/wsFFExCWFu"><img src="https://img.shields.io/discord/1073012182264066099" alt="Discord"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue" alt="Plataforma">
  <img src="https://img.shields.io/badge/python-3.8%2B-blue" alt="Python">
  <img src="https://img.shields.io/badge/license-GPL--3.0-green" alt="Licencia">
</div>

## GBA Video Studio

**GBA Video Studio** es una aplicación de escritorio para convertir y reproducir video en la **Game Boy Advance**. Convierte cualquier archivo de video en un ROM `.gba` que se reproduce directamente en hardware o emulador, con un editor visual completo para recortar, previsualizar y configurar cada parámetro de codificación.

> ⚠️ Diseñado para desarrolladores de GBA y ROM hackers que necesitan un control preciso sobre la codificación de video para el hardware de GBA.

---

## 🌐 Traducciones

Este README está disponible en los siguientes idiomas:

<p align="center">
  <a href="../README.md">English</a> | <a href="README.spa.md">Español</a> | <a href="README.brp.md">Português (BR)</a> | <a href="README.fra.md">Français</a> | <a href="README.deu.md">Deutsch</a> | <a href="README.ita.md">Italiano</a> | <a href="README.por.md">Português</a> | <a href="README.nld.md">Nederlands</a> | <a href="README.pol.md">Polski</a><br>
  <a href="README.tur.md">Türkçe</a> | <a href="README.vie.md">Tiếng Việt</a> | <a href="README.ind.md">Bahasa Indonesia</a> | <a href="README.hin.md">हिन्दी</a> | <a href="README.rus.md">Русский</a> | <a href="README.jpn.md">日本語</a> | <a href="README.zhs.md">简体中文</a> | <a href="README.zht.md">繁體中文</a> | <a href="README.kor.md">한국어</a>
</p>

---

## ✨ Características

- **Conversión de video a GBA**
  - Convierte cualquier archivo de video en un ROM de GBA reproducible.
  - Espacio de color YUV444 con compresión por libro de códigos VQ por GOP.
  - Difuminado Floyd-Steinberg opcional para reducir el bandeo.
  - Letterbox, estiramiento o recorte personalizado antes de la codificación.

- **Editor visual**
  - Carga y previsualiza cualquier archivo de video con controles de reproducción completos.
  - Establece marcadores de inicio/fin para codificar solo un rango seleccionado.
  - Previsualización en tiempo real de la salida GBA (240×160) con letterbox y recorte aplicados.

- **Perfiles de codificación (preajustes)**
  - Seis preajustes integrados: Predeterminado, Equilibrado, Alta Calidad, Bajo FPS, Codificación Rápida, Sin Audio.
  - Guarda, recarga y gestiona preajustes personalizados de usuario.
  - Control total de parámetros: FPS, tamaño del libro de códigos, iteraciones de K-means, intervalo de fotogramas I, compensación de movimiento y más.

- **Soporte de audio**
  - **PCM**: Mono con signo de 8 bits, cualquier frecuencia de muestreo entre 6500–44100 Hz. Soporte completo de búsqueda.
  - **ADPCM**: IMA ADPCM de 4 bits (~50% más pequeño), ajustado a tasas agradables para GBA. Búsqueda deshabilitada.
  - Ajuste de volumen y modo sin audio.

- **Integración con proyectos de descompilación**
  - Genera `video.c`, `video.h` y activos binarios listos para usar en proyectos pret (pokefirered, pokeemerald, etc.).
  - Tecla de omisión configurable (`VIDEO_SKIP_KEY`).
  - Consulta [`INTEGRATION.spa.md`](INTEGRATION.spa.md) para los pasos de integración.

- **Interfaz de usuario multi-idioma**
  - Compatible con 18 idiomas. El idioma se puede cambiar en tiempo de ejecución sin reiniciar.

- **Acciones posteriores a la exportación**
  - Opcionalmente apagar, suspender, hibernar, bloquear, cerrar sesión o salir después de completar la codificación.

---

## 🖼️ Capturas de pantalla

<p align="center"><img width="1104" height="806" src="../assets/readme/spa_interface.png" alt="Imagen" /></p>

<p align="center"><img width="1071" height="798" src="../assets/readme/result.png" alt="Imagen" /></p>

---

## 🔄 Cómo funciona

El flujo de conversión está optimizado para la codificación de video de alto rendimiento, aprovechando el procesamiento en paralelo y el mapeo de memoria (`memmap`) para manejar archivos de video pesados sin acumulación de RAM.

```mermaid
flowchart TD
    A([input.mp4]) --> B[1. Pre-Transcodificación FFmpeg]
    B --> C[2. Extracción de Fotogramas]
    C --> D[3. Procesamiento GOP en Paralelo]
    D --> E[4. Codificación de Fotogramas en Paralelo]
    E --> F[5. Extracción y Adaptación de Audio]
    F --> G[6. Compilación con devkitPro]
    G --> H([GBA_Video.gba])

    style A fill:#2d3748,stroke:#4a5568,stroke-width:2px,color:#fff
    style H fill:#2b6cb0,stroke:#3182ce,stroke-width:2px,color:#fff
    classDef steps fill:#1a202c,stroke:#2d3748,stroke-width:1px,color:#e2e8f0;
    class B,C,D,E,F,G steps;
```

### 🛠️ Desglose del Flujo

#### 1. Pre-Transcodificación FFmpeg

* **Geometría:** Recorte opcional $\rightarrow$ redimensionado forzado a **240×160** (admite letterbox o estiramiento).
* **Temporización:** Conversión de la tasa de fotogramas a objetivos exactos nativos de GBA.
* **Recorte:** Búsqueda precisa en la línea de tiempo mediante parámetros de tiempo de inicio opcionales.

#### 2. Extracción de Fotogramas y Gestión de Color

* **Espacio de Color:** Extraído directamente al espacio de color **YUV444**.
* **Difuminado:** Difusión de error espacial **Floyd-Steinberg** opcional para una representación óptima de color de 15 bits.
* **Huella de Memoria:** Los fotogramas se transmiten directamente a una matriz `memmap` respaldada por disco, asegurando **0% de acumulación de RAM** incluso en videos de una hora.

#### 3. Procesamiento GOP (Grupo de Imágenes) `en Paralelo`

* **Segmentación:** El video se divide en GOPs independientes que consisten en un **fotograma I** seguido de múltiples **fotogramas P**.
* **Cuantización:** Entrena un libro de códigos de Cuantización Vectorial (VQ) localizado por GOP utilizando el algoritmo de agrupamiento **K-means**.
* **Optimización:** Los libros de códigos se ordenan automáticamente por frecuencia de uso estructural para minimizar la sobrecarga de indexación.

#### 4. Codificación de Fotogramas `en Paralelo`

* **Fotogramas I:** Codificados utilizando datos espaciales de fotograma completo combinados con el libro de códigos VQ local.
* **Fotogramas P:** Compresión temporal que solo almacena bloques delta (áreas modificadas) y vectores de movimiento en relación con el fotograma anterior.

#### 5. Extracción y Adaptabilidad de Audio

* **Modo PCM:** Audio mono con signo de 8 bits sin comprimir y nítido a la frecuencia de muestreo elegida.
* **Modo ADPCM:** Audio comprimido IMA ADPCM de 4 bits, matemáticamente ajustado a la tasa de reproducción más cercana compatible con GBA para evitar tartamudeos por remuestreo.

#### 6. Compilación

* El compilador de activos agrupa el video codificado, el binario de audio y los componentes del motor de reproducción.
* Invoca automáticamente **devkitPro / make** para enlazar todo en un ROM `GBA_Video.gba` independiente y compatible con el hardware.

---

## 📊 Parámetros de Codificación

### Video

| Parámetro | Predeterminado | Rango | Efecto |
|---|---|---|---|
| FPS Objetivo | 9.9546 | 5.97 – 14.93 | Más alto = más suave, archivo más grande |
| Intervalo de Fotogramas I | 60 | 1–999 | Más corto = mejor búsqueda, archivo más grande |
| Umbral de Diferencia | 2.5 | 0.0–50.0 | Más bajo = más nítido, archivo más grande |
| Umbral de Varianza | 10.0 | 0.0–100.0 | Separa bloques planos vs. texturizados |
| Reversión de Color | 10.0 | 0.0–100.0 | Distancia de reversión para bloques planos |
| Umbral de Fotograma I Forzado | 0.7 | 0.0–1.0 | Sensibilidad de fotograma I por cambio de escena |
| Tamaño del Libro de Códigos | 256 | 2–256 | Más grande = mejor calidad |
| Iteraciones de K-means | 200 | 1–2000 | Más = mejor calidad, más lento |
| Peso del Fotograma I | 3 | 1–10 | Peso del bloque del fotograma I en el agrupamiento |
| Umbral de Movimiento | 6 | 0–16 | Máximo de sub-bloques 2×2 actualizados por bloque MC de 8×8 |
| Difuminado | activado | activado/desactivado | Floyd-Steinberg, diferencia de tamaño insignificante |
| Compensación de Movimiento | activada | activada/desactivada | Desactivar para codificación más rápida, fotogramas P más grandes |

### Audio

| Parámetro | Predeterminado | Rango |
|---|---|---|
| Formato | PCM | PCM / ADPCM |
| Frecuencia de Muestreo | 18157 Hz | 6500–44100 Hz |
| Volumen | 100% | 0–200% |

### Valores de FPS nativos de GBA

| FPS | Caso de uso |
|-----|----------|
| 5.9727 | Tamaño mínimo |
| 6.6364 | Muy compacto |
| 7.4659 | Compacto |
| 8.5325 | Moderado |
| **9.9546** | **Predeterminado — mejor equilibrio** |
| 11.9455 | Movimiento suave |
| 14.9319 | Máximo (contenido de alto movimiento) |

---

## 📦 Referencia de Tamaño de Archivo

| FPS | Video/min | PCM 18157 Hz | ADPCM 18157 Hz | Sin audio |
|-----|-----------|--------------|----------------|----------|
| 14.9319 | ~6.0 MB | ~6.9 MB | ~6.5 MB | ~6.0 MB |
| **9.9546** | **~4.2 MB** | **~5.0 MB** | **~4.6 MB** | **~4.2 MB** |
| 5.9727 | ~2.5 MB | ~3.3 MB | ~3.0 MB | ~2.5 MB |

Capacidad de cartucho de 32 MB (aprox.):

| FPS | PCM 18157 Hz | ADPCM 18157 Hz | Sin audio |
|-----|--------------|----------------|----------|
| 14.9319 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~9:45 | ~10:45 | ~12:45 |

---

## 🎮 Controles de GBA (ROM independiente)

| Botón | PCM | ADPCM |
|--------|-----|-------|
| START / A — Pausa / Reanudar | ✓ | ✓ |
| B — Silenciar / Activar sonido | ✓ | ✓ |
| DERECHA — Avance rápido 3s | ✓ | ✗ |
| IZQUIERDA — Retroceso 3s | ✓ | ✗ |
| SELECT — Bloquear / desbloquear controles | ✓ | ✓ |

> La búsqueda (IZQUIERDA/DERECHA) no está disponible en ADPCM porque el predictor IMA ADPCM es acumulativo: saltar a un byte arbitrario sin calentamiento produciría audio corrupto.

---

## 🏗️ Descripción General de la Arquitectura

Construido con **Python** y **PySide6 / PySide2** (detección automática según la versión de Python):

- **`VideoEditor`** — ventana principal, gestiona la carga de video, previsualización y exportación.
- **`VideoController`** — reproducción basada en OpenCV con búsqueda precisa por fotogramas.
- **`PresetManager`** — preajustes de codificación integrados y definidos por el usuario.
- **`VideoEncoderCore`** — codificador VQ en paralelo por GOP (K-means + compensación de movimiento).
- **`AudioEncoder`** — extractor PCM / IMA ADPCM a través de ffmpeg incluido (imageio-ffmpeg).
- **`Translator` / `ConfigManager`** — cambio de idioma en tiempo de ejecución y configuración persistente.

---

## 📦 Instalación

### Opción 1 — Instalador (recomendado)

Descarga desde [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases):

| Instalador | Python | SO |
|---|---|---|
| `GBAVideoStudio_Setup.exe` | Integrado | Windows 10 / 11 |
| `GBAVideoStudio_Legacy_Setup.exe` | Integrado | Windows 7 / 8 / 8.1 |

### Opción 2 — Portable

Descargue `GBAVideoStudio_Portable.7z` desde [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases), extraiga en cualquier lugar y ejecute `GBAVideoStudio.exe`. No requiere instalación.

| Archivo | Python | SO |
|---|---|---|
| `GBAVideoStudio_Portable.7z` | Incluido (PySide2) | Windows 7+ |

> La versión portable registra su ubicación en el registro de Windows en el primer inicio para que el actualizador integrado pueda localizarla independientemente de dónde se extraiga.

---

### Opción 3 — Ejecutar desde el código fuente

#### Requisitos

| Entorno | Python | Backend Qt |
|---|---|---|
| Moderno | 3.10+ | PySide6 (automático) |
| Legado | 3.8 / 3.9 | PySide2 5.15.2 (automático) |

#### Herramientas externas

- **devkitPro** — instale el grupo `gba-dev` desde [devkitpro.org](https://devkitpro.org/wiki/Getting_Started) (requerido solo para la compilación de ROM — la conversión de video funciona sin él)

> ffmpeg se incluye automáticamente a través de `imageio-ffmpeg` — no se requiere instalación por separado.

#### Pasos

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

## 🚀 Inicio Rápido

1. **Abre un video** — Archivo → Abrir Video o `Ctrl+O`.
2. **Establece el rango** (opcional) — navega al fotograma de inicio, presiona `Ctrl+RePág`; navega al fotograma de fin, presiona `Ctrl+AvPág`.
3. **Configura los filtros de salida** — activa/desactiva Letterbox, establece Recorte (`x,y,w,h`), haz clic en Aplicar Filtros para previsualizar.
4. **Elige un preajuste** — selecciona del menú desplegable de Preajustes (Predeterminado, Equilibrado, Alta Calidad, Bajo FPS, Codificación Rápida, Sin Audio) o ajusta parámetros individuales.
5. **Selecciona la carpeta de salida** — haz clic en Examinar.
6. **Compila el ROM** — haz clic en Compilar ROM. El progreso y el tiempo transcurrido se muestran en la barra de estado.
7. **Listo** — una ventana emergente muestra el uso de memoria (ROM / EWRAM / IWRAM). El archivo `.gba` está en tu carpeta de salida.

---

## 🧩 Integración con Proyectos de Descompilación

Después de la codificación, la carpeta `output/` contiene todo lo necesario para incrustar el video en un proyecto de descompilación pret:

```
output/
  graphics/video/     → copiar a <proyecto>/graphics/video/  (regenerado en cada codificación)
  include/video.h     → copiar a <proyecto>/include/video.h  (regenerado en cada codificación)
  src/video.c         → copiar a <proyecto>/src/video.c      (copiar una vez)
  INTEGRATION.spa.md
```

Consulta [`INTEGRATION.spa.md`](INTEGRATION.spa.md) para la guía de integración completa, referencia de la API de Tareas y configuración de la tecla de omisión.

---

## ⚙️ Configuración y Localización

- La configuración se almacena en `config.ini` y persiste entre sesiones (idioma, carpeta de salida, modo de previsualización, trabajadores máximos, preajuste predeterminado, etc.).
- El idioma se puede cambiar en tiempo de ejecución mediante **Configuración → Idioma** — todas las cadenas de la interfaz se actualizan inmediatamente, incluida la información del video, los nombres de los preajustes y los encabezados de la tabla de memoria.

---

## 🤝 Contribuciones

1. Haz un fork de este repositorio.
2. Crea una rama de características: `git checkout -b feature/mi-caracteristica`
3. Confirma tus cambios: `git commit -am "Agrega mi característica"`
4. Sube: `git push origin feature/mi-caracteristica`
5. Abre una Solicitud de Extracción (Pull Request).

---

## 🙏 Agradecimientos

- **[Reproductor de Video GBA de Ausar](https://github.com/ArcheyChen/gba_video)** de ArcheyChen — Inspiración arquitectónica para la reproducción de video. El motor utilizado aquí incluye correcciones de errores personalizadas y optimizaciones críticas de IWRAM/EWRAM.
- **[Códec ADPCM 8ad](https://pineight.com/gba/#8ad)** de Damian Yerrick ("PinoBatch") — Base conceptual para el soporte de audio IMA ADPCM, optimizado para un mejor rendimiento de memoria.

---

## 📄 Licencia

Licenciado bajo la **GNU General Public License v3.0 (GPL-3.0)**.
Los proyectos derivados deben ser de código abierto. Consulta [LICENSE](LICENSE) para más detalles.

---

## 📩 Contacto y Soporte

<p align="left">
  <a href="https://discord.gg/wsFFExCWFu">
    <img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Servidor de Discord" /><img src="https://img.shields.io/badge/CompuMax_Dev's-gray?style=for-the-badge" alt="Únete a nuestro Discord" />
  </a>
</p>

Si encuentras útil esta herramienta, considera apoyar su desarrollo:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/compumax)
