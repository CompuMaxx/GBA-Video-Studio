# GBA Video Studio — Integração com Projetos de Descompilação

Guia de integração para projetos de descompilação (como **pokefirered** e **pokeemerald**).

## Demonstrações

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 Traduções

Este guia está disponível nos seguintes idiomas:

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

## Índice

1. [Arquivos Necessários](#1-arquivos-necessários)
2. [Integração de Código](#2-integração-de-código)
3. [Exemplo de Implementação](#3-exemplo-de-implementação)
4. [Configuração Avançada](#4-configuração-avançada)
5. [Resolução de Problemas](#5-resolução-de-problemas)

---

## 1. Arquivos Necessários

Após codificar um vídeo com o **GBA Video Studio**, você encontrará uma pasta `output/`. Copie estes arquivos para a estrutura do seu projeto:

| Origem (`output/`) | Destino no seu projeto |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **Nota:** `video.h` e `graphics/video/` são regenerados cada vez que você realiza uma nova codificação; substitua-os sempre. `video.c` só precisa ser copiado uma vez.

---

## 2. Integração de Código

### 2.1 Header
Inclua o arquivo de header nos arquivos `.c` onde você precisa controlar o player:

```c
#include "video.h"

```

### 2.2 API de Controle

Use estas funções para gerenciar a reprodução:

```c
// Inicializa e inicia o vídeo. Chame após ResetTasks().
u8 VideoPlayer_Start(void);

// Retorna TRUE quando o vídeo terminar e os recursos forem liberados.
bool8 VideoPlayer_IsDone(void);

// Para a reprodução imediatamente e restaura o estado do hardware.
void VideoPlayer_ForceStop(void);

```

---

## 3. Exemplo de Implementação

O padrão recomendado é gerenciar o estado dentro de `gMain.state` no seu callback:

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
            SetMainCallback2(CB2_YourNextScreen); // Próxima tela
        break;
    }
}

```

---

## 4. Configuração Avançada

### Tecla de Pular (Skip)

A(s) tecla(s) de pular são determinadas pelas suas configurações no aplicativo no momento da codificação. No entanto, você pode sobrescrever manualmente essa configuração definindo `VIDEO_SKIP_KEY` no seu arquivo fonte antes de incluir `video.h` (você pode usar uma máscara de bits para combinar vários botões, por exemplo: `A_BUTTON | B_BUTTON | START_BUTTON`):

```c
// No seu arquivo fonte:
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

Para desabilitar o pulo completamente, use `#define VIDEO_SKIP_KEY 0`.

---

## 5. Resolução de Problemas

* **Erro: `undefined reference to VideoPlayer_Start`**
Certifique-se de que `src/video.c` foi copiado para o diretório `src/` do seu projeto e que o sistema de compilação o está incluindo.
* **Erro: `cannot open graphics/video/video_data.bin`**
Verifique se a pasta `graphics/video/` contém todos os arquivos gerados pelo aplicativo.
* **Áudio distorcido ou flutuações de volume (ADPCM)**
Certifique-se de que `VideoPlayer_Start()` seja chamado apenas uma vez ao iniciar a sequência (o padrão `gMain.state` acima evita chamadas múltiplas).
