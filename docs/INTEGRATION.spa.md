# GBA Video Studio — Integración con proyectos de descompilación

Guía de integración para proyectos de descompilación (como **pokefirered** y **pokeemerald**).

## Demos

<div align="center">
  <video src="https://github.com/user-attachments/assets/6edfbcfc-aa99-4d08-ba14-8b1e4790552a" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/61943f87-4d0a-4420-b6c7-1237ad15f94f" width="100%" controls></video>
</div>

---

## 🌐 Traducciones

Esta guía está disponible en los siguientes idiomas:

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

## Tabla de contenidos

1. [Archivos necesarios](#1-archivos-necesarios)
2. [Integración de código](#2-integración-de-código)
3. [Ejemplo de implementación](#3-ejemplo-de-implementación)
4. [Configuración avanzada](#4-configuración-avanzada)
5. [Solución de problemas](#5-solución-de-problemas)

---

## 1. Archivos necesarios

Después de codificar un video con **GBA Video Studio**, encontrarás una carpeta `output/`. Copia estos archivos en la estructura de tu proyecto:

| Fuente (`output/`) | Destino en tu proyecto |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **Nota:** `video.h` y `graphics/video/` se regeneran cada vez que realizas una nueva codificación; reemplázalos siempre. `video.c` solo necesita ser copiado una vez.

---

## 2. Integración de código

### 2.1 Encabezado
Incluye el archivo de encabezado en los archivos `.c` donde necesites controlar el reproductor:

```c
#include "video.h"

```

### 2.2 API de control

Usa estas funciones para gestionar la reproducción:

```c
// Inicializa y comienza el video. Llama después de ResetTasks().
u8 VideoPlayer_Start(void);

// Devuelve TRUE una vez que el video ha terminado y se han liberado los recursos.
bool8 VideoPlayer_IsDone(void);

// Detiene la reproducción inmediatamente y restaura el estado del hardware.
void VideoPlayer_ForceStop(void);

```

---

## 3. Ejemplo de implementación

El patrón recomendado es gestionar el estado dentro de `gMain.state` en tu callback:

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
            SetMainCallback2(CB2_YourNextScreen); // Siguiente pantalla
        break;
    }
}

```

---

## 4. Configuración avanzada

### Tecla de salto (Skip)

La(s) tecla(s) de salto están determinadas por tu configuración en la aplicación al momento de la codificación. Sin embargo, puedes anular manualmente esta configuración definiendo `VIDEO_SKIP_KEY` en tu archivo fuente antes de incluir `video.h` (puedes usar una máscara de bits para combinar varios botones, por ejemplo: `A_BUTTON | B_BUTTON | START_BUTTON`):

```c
// En tu archivo fuente:
#define VIDEO_SKIP_KEY (A_BUTTON | B_BUTTON | START_BUTTON)
#include "video.h"

```

Para deshabilitar el salto por completo, usa `#define VIDEO_SKIP_KEY 0`.

---

## 5. Solución de problemas

* **Error: `undefined reference to VideoPlayer_Start`**
Asegúrate de que `src/video.c` esté copiado en el directorio `src/` de tu proyecto y que el sistema de compilación lo incluya.
* **Error: `cannot open graphics/video/video_data.bin`**
Verifica que la carpeta `graphics/video/` contenga todos los archivos generados por la aplicación.
* **Audio distorsionado o fluctuaciones de volumen (ADPCM)**
Asegúrate de que `VideoPlayer_Start()` se llame solo una vez al iniciar la secuencia (el patrón `gMain.state` anterior evita múltiples llamadas).
