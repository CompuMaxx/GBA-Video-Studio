# GBA Video Studio — デコンパイルプロジェクトの統合

デコンパイルプロジェクト（**pokefirered** や **pokeemerald** など）向けの統合ガイドです。

## デモ

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 翻訳

このガイドは以下の言語で利用可能です：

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

## 目次

1. [必要なファイル](#1-必要なファイル)
2. [コードの統合](#2-コードの統合)
3. [実装例](#3-実装例)
4. [高度な設定](#4-高度な設定)
5. [トラブルシューティング](#5-トラブルシューティング)

---

## 1. 必要なファイル

**GBA Video Studio** で動画をエンコードすると `output/` フォルダが生成されます。以下のファイルをプロジェクト構造にコピーしてください：

| ソース (`output/`) | プロジェクト内の宛先 |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **注意:** `video.h` と `graphics/video/` はエンコードするたびに再生成されるため、毎回置き換えてください。 `video.c` は一度コピーするだけで十分です。

---

## 2. コードの統合

### 2.1 ヘッダー
プレイヤーを制御する必要がある `.c` ファイルでヘッダーファイルをインクルードします：

```c
#include "video.h"

```

### 2.2 コントロール API

以下の関数を使用して再生を管理します：

```c
// 動画を初期化して開始します。ResetTasks() の後に呼び出してください。
u8 VideoPlayer_Start(void);

// 動画が終了し、リソースが解放されると TRUE を返します。
bool8 VideoPlayer_IsDone(void);

// 即座に再生を停止し、ハードウェアの状態を復元します。
void VideoPlayer_ForceStop(void);

```

---

## 3. 実装例

推奨されるパターンは、コールバック内で `gMain.state` を使用して状態を管理する方法です：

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
            SetMainCallback2(CB2_YourNextScreen); // 次の画面へ
        break;
    }
}

```

---

## 4. 高度な設定

### スキップキー

スキップキーは、エンコード時のアプリケーションの設定によって決定されます。ただし、 `video.h` をインクルードする前にソースファイルで `VIDEO_SKIP_KEY` を定義することで、この設定を上書きできます（ビットマスクを使用して複数のボタンを組み合わせることが可能です。例: `A_BUTTON | B_BUTTON | START_BUTTON`）：

```c
// ソースファイル内：
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

スキップを完全に無効にするには、 `#define VIDEO_SKIP_KEY 0` を使用してください。

---

## 5. トラブルシューティング

* **エラー: `undefined reference to VideoPlayer_Start`**
`src/video.c` がプロジェクトの `src/` ディレクトリにコピーされており、ビルドシステムに含まれていることを確認してください。
* **エラー: `cannot open graphics/video/video_data.bin`**
`graphics/video/` フォルダに、アプリケーションによって生成されたすべてのファイルが含まれていることを確認してください。
* **音声の歪みや音量の変動 (ADPCM)**
`VideoPlayer_Start()` がシーケンス開始時に一度だけ呼び出されるようにしてください（上記の `gMain.state` パターンは複数回呼び出されるのを防ぎます）。
