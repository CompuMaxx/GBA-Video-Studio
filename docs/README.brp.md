<p align="center"><img width="1584" height="594" src="../assets/readme/banner.png" alt="GBA Video Studio" /></p>
<div align="center">
  <a href="https://discord.gg/wsFFExCWFu"><img src="https://img.shields.io/discord/1073012182264066099" alt="Discord"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue" alt="Plataforma">
  <img src="https://img.shields.io/badge/python-3.8%2B-blue" alt="Python">
  <img src="https://img.shields.io/badge/license-GPL--3.0-green" alt="Licença">
</div>

## GBA Video Studio

**GBA Video Studio** é um aplicativo de desktop para converter e reproduzir vídeo no **Game Boy Advance**. Ele converte qualquer arquivo de vídeo em uma ROM `.gba` que é reproduzida diretamente no hardware ou emulador, com um editor visual completo para cortar, visualizar e configurar cada parâmetro de codificação.

> ⚠️ Projetado para desenvolvedores de GBA e hackers de ROMs que precisam de controle preciso sobre a codificação de vídeo para o hardware do GBA.

---

## 🌐 Traduções

Este README está disponível nos seguintes idiomas:

<p align="center">
  <a href="../README.md">English</a> | <a href="README.spa.md">Español</a> | <a href="README.brp.md">Português (BR)</a> | <a href="README.fra.md">Français</a> | <a href="README.deu.md">Deutsch</a> | <a href="README.ita.md">Italiano</a> | <a href="README.por.md">Português</a> | <a href="README.nld.md">Nederlands</a> | <a href="README.pol.md">Polski</a><br>
  <a href="README.tur.md">Türkçe</a> | <a href="README.vie.md">Tiếng Việt</a> | <a href="README.ind.md">Bahasa Indonesia</a> | <a href="README.hin.md">हिन्दी</a> | <a href="README.rus.md">Русский</a> | <a href="README.jpn.md">日本語</a> | <a href="README.zhs.md">简体中文</a> | <a href="README.zht.md">繁體中文</a> | <a href="README.kor.md">한국어</a>
</p>

---

## ✨ Recursos

- **Conversão de vídeo para GBA**
  - Converte qualquer arquivo de vídeo em uma ROM GBA reproduzível.
  - Espaço de cor YUV444 com compressão por livro de códigos VQ por GOP.
  - Dithering Floyd-Steinberg opcional para reduzir bandeamento.
  - Letterbox, esticamento ou corte personalizado antes da codificação.

- **Editor visual**
  - Carrega e visualiza qualquer arquivo de vídeo com controles de reprodução completos.
  - Define marcadores de início/fim para codificar apenas um intervalo selecionado.
  - Visualização em tempo real da saída GBA (240×160) com letterbox e corte aplicados.

- **Perfis de codificação (predefinições)**
  - Seis predefinições integradas: Padrão, Equilibrado, Alta Qualidade, Baixo FPS, Codificação Rápida, Sem Áudio.
  - Salva, recarrega e gerencia predefinições personalizadas do usuário.
  - Controle total de parâmetros: FPS, tamanho do livro de códigos, iterações do K-means, intervalo de quadros I, compensação de movimento e mais.

- **Suporte a áudio**
  - **PCM**: Mono com sinal de 8 bits, qualquer taxa de amostragem entre 6500–44100 Hz. Suporte completo de busca.
  - **ADPCM**: IMA ADPCM de 4 bits (~50% menor), ajustado a taxas agradáveis para GBA. Busca desabilitada.
  - Ajuste de volume e modo sem áudio.

- **Integração com projetos de descompilação**
  - Gera `video.c`, `video.h` e ativos binários prontos para uso em projetos pret (pokefirered, pokeemerald, etc.).
  - Tecla de omissão configurável (`VIDEO_SKIP_KEY`).
  - Consulte [`INTEGRATION.brp.md`](INTEGRATION.brp.md) para as etapas de integração.

- **Interface de usuário multilíngue**
  - Suporte a 18 idiomas. O idioma pode ser alterado em tempo de execução sem reiniciar.

- **Ações pós-exportação**
  - Opcionalmente desligar, suspender, hibernar, bloquear, encerrar sessão ou sair após a conclusão da codificação.

---

## 🖼️ Capturas de tela

<p align="center"><img width="1104" height="806" src="../assets/readme/brp_interface.png" alt="Imagem" /></p>

<p align="center"><img width="1071" height="798" src="../assets/readme/result.png" alt="Imagem" /></p>

---

## 🔄 Como funciona

O fluxo de conversão é otimizado para codificação de vídeo de alto desempenho, aproveitando o processamento paralelo e o mapeamento de memória (`memmap`) para lidar com arquivos de vídeo pesados sem acumulação de RAM.

```mermaid
flowchart TD
    A([input.mp4]) --> B[1. Pré-transcodificação FFmpeg]
    B --> C[2. Extração de Quadros]
    C --> D[3. Processamento GOP em Paralelo]
    D --> E[4. Codificação de Quadros em Paralelo]
    E --> F[5. Extração e Adaptação de Áudio]
    F --> G[6. Compilação com devkitPro]
    G --> H([GBA_Video.gba])

    style A fill:#2d3748,stroke:#4a5568,stroke-width:2px,color:#fff
    style H fill:#2b6cb0,stroke:#3182ce,stroke-width:2px,color:#fff
    classDef steps fill:#1a202c,stroke:#2d3748,stroke-width:1px,color:#e2e8f0;
    class B,C,D,E,F,G steps;
```

### 🛠️ Detalhamento do Fluxo

#### 1. Pré-transcodificação FFmpeg

* **Geometria:** Corte opcional $\rightarrow$ redimensionamento forçado para **240×160** (suporta letterbox ou esticamento).
* **Temporização:** Conversão da taxa de quadros para alvos exatos nativos do GBA.
* **Corte:** Busca precisa na linha do tempo através de parâmetros de tempo de início opcionais.

#### 2. Extração de Quadros e Gerenciamento de Cor

* **Espaço de Cor:** Extraído diretamente para o espaço de cor **YUV444**.
* **Dithering:** Difusão de erro espacial **Floyd-Steinberg** opcional para representação ideal de cor de 15 bits.
* **Pegada de Memória:** Os quadros são transmitidos diretamente para uma matriz `memmap` com suporte em disco, garantindo **0% de acumulação de RAM** mesmo em vídeos de uma hora.

#### 3. Processamento GOP (Grupo de Imagens) `em Paralelo`

* **Segmentação:** O vídeo é dividido em GOPs independentes que consistem em um **quadro I** seguido por múltiplos **quadros P**.
* **Quantização:** Treina um livro de códigos de Quantização Vetorial (VQ) localizado por GOP usando o algoritmo de agrupamento **K-means**.
* **Otimização:** Os livros de códigos são automaticamente ordenados por frequência de uso estrutural para minimizar a sobrecarga de indexação.

#### 4. Codificação de Quadros `em Paralelo`

* **Quadros I:** Codificados usando dados espaciais de quadro completo combinados com o livro de códigos VQ local.
* **Quadros P:** Compressão temporal que armazena apenas blocos delta (áreas alteradas) e vetores de movimento em relação ao quadro anterior.

#### 5. Extração e Adaptabilidade de Áudio

* **Modo PCM:** Áudio mono com sinal de 8 bits não comprimido e nítido na taxa de amostragem escolhida.
* **Modo ADPCM:** Áudio comprimido IMA ADPCM de 4 bits, matematicamente ajustado à taxa de reprodução mais próxima compatível com GBA para evitar gagueiras por reamostragem.

#### 6. Compilação

* O compilador de ativos agrupa o vídeo codificado, o binário de áudio e os componentes do mecanismo de reprodução.
* Invoca automaticamente **devkitPro / make** para vincular tudo em uma ROM `GBA_Video.gba` independente e compatível com o hardware.

---

## 📊 Parâmetros de Codificação

### Vídeo

| Parâmetro | Padrão | Faixa | Efeito |
|---|---|---|---|
| FPS Alvo | 9.9546 | 5.97 – 14.93 | Mais alto = mais suave, arquivo maior |
| Intervalo de Quadros I | 60 | 1–999 | Mais curto = melhor busca, arquivo maior |
| Limiar de Diferença | 2.5 | 0.0–50.0 | Mais baixo = mais nítido, arquivo maior |
| Limiar de Variância | 10.0 | 0.0–100.0 | Separa blocos planos vs. texturizados |
| Reversão de Cor | 10.0 | 0.0–100.0 | Distância de reversão para blocos planos |
| Limiar de Quadro I Forçado | 0.7 | 0.0–1.0 | Sensibilidade de quadro I por mudança de cena |
| Tamanho do Livro de Códigos | 256 | 2–256 | Maior = melhor qualidade |
| Iterações do K-means | 200 | 1–2000 | Mais = melhor qualidade, mais lento |
| Peso do Quadro I | 3 | 1–10 | Peso do bloco do quadro I no agrupamento |
| Limiar de Movimento | 6 | 0–16 | Máximo de sub-blocos 2×2 atualizados por bloco MC de 8×8 |
| Dithering | ativado | ativado/desativado | Floyd-Steinberg, diferença de tamanho insignificante |
| Compensação de Movimento | ativada | ativada/desativada | Desativar para codificação mais rápida, quadros P maiores |

### Áudio

| Parâmetro | Padrão | Faixa |
|---|---|---|
| Formato | PCM | PCM / ADPCM |
| Taxa de Amostragem | 18157 Hz | 6500–44100 Hz |
| Volume | 100% | 0–200% |

### Valores de FPS nativos do GBA

| FPS | Caso de uso |
|-----|----------|
| 5.9727 | Tamanho mínimo |
| 6.6364 | Muito compacto |
| 7.4659 | Compacto |
| 8.5325 | Moderado |
| **9.9546** | **Padrão — melhor equilíbrio** |
| 11.9455 | Movimento suave |
| 14.9319 | Máximo (conteúdo de alto movimento) |

---

## 📦 Referência de Tamanho de Arquivo

| FPS | Vídeo/min | PCM 18157 Hz | ADPCM 18157 Hz | Sem áudio |
|-----|-----------|--------------|----------------|----------|
| 14.9319 | ~6.0 MB | ~6.9 MB | ~6.5 MB | ~6.0 MB |
| **9.9546** | **~4.2 MB** | **~5.0 MB** | **~4.6 MB** | **~4.2 MB** |
| 5.9727 | ~2.5 MB | ~3.3 MB | ~3.0 MB | ~2.5 MB |

Capacidade de cartucho de 32 MB (aprox.):

| FPS | PCM 18157 Hz | ADPCM 18157 Hz | Sem áudio |
|-----|--------------|----------------|----------|
| 14.9319 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~9:45 | ~10:45 | ~12:45 |

---

## 🎮 Controles do GBA (ROM independente)

| Botão | PCM | ADPCM |
|--------|-----|-------|
| START / A — Pausar / Retomar | ✓ | ✓ |
| B — Silenciar / Ativar som | ✓ | ✓ |
| DIREITA — Avanço rápido 3s | ✓ | ✗ |
| ESQUERDA — Retrocesso 3s | ✓ | ✗ |
| SELECT — Bloquear / desbloquear controles | ✓ | ✓ |

> A busca (ESQUERDA/DIREITA) não está disponível em ADPCM porque o preditor IMA ADPCM é cumulativo — saltar para um byte arbitrário sem aquecimento produziria áudio corrompido.

---

## 🏗️ Visão Geral da Arquitetura

Construído com **Python** e **PySide6 / PySide2** (detecção automática de acordo com a versão do Python):

- **`VideoEditor`** — janela principal, gerencia o carregamento de vídeo, visualização e exportação.
- **`VideoController`** — reprodução baseada em OpenCV com busca precisa por quadro.
- **`PresetManager`** — predefinições de codificação integradas e definidas pelo usuário.
- **`VideoEncoderCore`** — codificador VQ em paralelo por GOP (K-means + compensação de movimento).
- **`AudioEncoder`** — extrator PCM / IMA ADPCM via ffmpeg integrado (imageio-ffmpeg).
- **`Translator` / `ConfigManager`** — troca de idioma em tempo de execução e configuração persistente.

---

## 📦 Instalação

### Opção 1 — Instalador (recomendado)

Baixe em [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases):

| Instalador | Python | SO |
|---|---|---|
| `GBAVideoStudio_Setup.exe` | Integrado | Windows 10 / 11 |
| `GBAVideoStudio_Legacy_Setup.exe` | Integrado | Windows 7 / 8 / 8.1 |

### Opção 2 — Portátil

Baixe `GBAVideoStudio_Portable.7z` do [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases), extraia em qualquer lugar e execute `GBAVideoStudio.exe`. Não requer instalação.

| Arquivo | Python | SO |
|---|---|---|
| `GBAVideoStudio_Portable.7z` | Incluído (PySide2) | Windows 7+ |

> A versão portátil registra sua localização no registro do Windows no primeiro início para que o atualizador integrado possa localizá-la independentemente de onde foi extraída.

---

### Opção 3 — Executar a partir do código fonte

#### Requisitos

| Ambiente | Python | Backend Qt |
|---|---|---|
| Moderno | 3.10+ | PySide6 (automático) |
| Legado | 3.8 / 3.9 | PySide2 5.15.2 (automático) |

#### Ferramentas externas

- **devkitPro** — instale o grupo `gba-dev` do [devkitpro.org](https://devkitpro.org/wiki/Getting_Started) (necessário apenas para compilação de ROM — a conversão de vídeo funciona sem ele)

> ffmpeg é incluído automaticamente via `imageio-ffmpeg` — não requer instalação separada.

#### Passos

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

## 🚀 Início Rápido

1. **Abra um vídeo** — Arquivo → Abrir Vídeo ou `Ctrl+O`.
2. **Defina o intervalo** (opcional) — navegue até o quadro inicial, pressione `Ctrl+PageUp`; navegue até o quadro final, pressione `Ctrl+PageDown`.
3. **Configure os filtros de saída** — ative/desative Letterbox, defina Corte (`x,y,w,h`), clique em Aplicar Filtros para visualizar.
4. **Escolha uma predefinição** — selecione no menu suspenso de Predefinições (Padrão, Equilibrado, Alta Qualidade, Baixo FPS, Codificação Rápida, Sem Áudio) ou ajuste parâmetros individuais.
5. **Selecione a pasta de saída** — clique em Procurar.
6. **Compile a ROM** — clique em Compilar ROM. O progresso e o tempo decorrido são mostrados na barra de status.
7. **Concluído** — um popup mostra o uso de memória (ROM / EWRAM / IWRAM). O arquivo `.gba` está na sua pasta de saída.

---

## 🧩 Integração com Projetos de Descompilação

Após a codificação, a pasta `output/` contém tudo o que é necessário para incorporar o vídeo em um projeto de descompilação pret:

```
output/
  graphics/video/     → copiar para <projeto>/graphics/video/  (regenerado em cada codificação)
  include/video.h     → copiar para <projeto>/include/video.h  (regenerado em cada codificação)
  src/video.c         → copiar para <projeto>/src/video.c      (copiar uma vez)
  INTEGRATION.brp.md
```

Consulte [`INTEGRATION.brp.md`](INTEGRATION.brp.md) para o guia de integração completo, referência da API de Tarefas e configuração da tecla de omissão.

---

## ⚙️ Configuração e Localização

- As configurações são armazenadas em `config.ini` e persistem entre sessões (idioma, pasta de saída, modo de visualização, trabalhadores máximos, predefinição padrão, etc.).
- O idioma pode ser alterado em tempo de execução através de **Configuração → Idioma** — todas as strings da interface são atualizadas imediatamente, incluindo informações do vídeo, nomes das predefinições e cabeçalhos da tabela de memória.

---

## 🤝 Contribuindo

1. Faça um fork deste repositório.
2. Crie um branch de recurso: `git checkout -b feature/minha-funcionalidade`
3. Confirme suas alterações: `git commit -am "Adiciona minha funcionalidade"`
4. Envie: `git push origin feature/minha-funcionalidade`
5. Abra um Pull Request.

---

## 🙏 Agradecimentos

- **[Reprodutor de Vídeo GBA de Ausar](https://github.com/ArcheyChen/gba_video)** por ArcheyChen — Inspiração arquitetônica para a reprodução de vídeo. O mecanismo usado aqui apresenta correções de bugs personalizadas e otimizações críticas de IWRAM/EWRAM.
- **[Codec ADPCM 8ad](https://pineight.com/gba/#8ad)** por Damian Yerrick ("PinoBatch") — Base conceitual para o suporte de áudio IMA ADPCM, otimizado para melhor desempenho de memória.

---

## 📄 Licença

Licenciado sob a **GNU General Public License v3.0 (GPL-3.0)**.
Projetos derivados devem ser de código aberto. Consulte [LICENSE](LICENSE) para mais detalhes.

---

## 📩 Contato e Suporte

<p align="left">
  <a href="https://discord.gg/wsFFExCWFu">
    <img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Servidor Discord" /><img src="https://img.shields.io/badge/CompuMax_Dev's-gray?style=for-the-badge" alt="Junte-se ao nosso Discord" />
  </a>
</p>

Se você achar esta ferramenta útil, considere apoiar seu desenvolvimento:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/compumax)
