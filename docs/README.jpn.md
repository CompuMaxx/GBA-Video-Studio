<p align="center"><img width="1584" height="594" src="../assets/readme/banner.png" alt="GBA Video Studio" /></p>
<div align="center">
  <a href="https://discord.gg/wsFFExCWFu"><img src="https://img.shields.io/discord/1073012182264066099" alt="Discord"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue" alt="プラットフォーム">
  <img src="https://img.shields.io/badge/python-3.8%2B-blue" alt="Python">
  <img src="https://img.shields.io/badge/license-GPL--3.0-green" alt="ライセンス">
</div>

## GBA Video Studio

**GBA Video Studio** は、**Game Boy Advance** で動画を変換および再生するためのデスクトップアプリケーションです。あらゆる動画ファイルを `.gba` ROM に変換し、ハードウェアまたはエミュレータで直接再生できます。トリミング、プレビュー、すべてのエンコードパラメータの設定が可能な完全なビジュアルエディタを備えています。

> ⚠️ GBA ハードウェア向けの動画エンコードを精密に制御する必要がある GBA 開発者および ROM ハッカー向けに設計されています。

---

## 🌐 翻訳

この README は以下の言語で利用可能です：

<p align="center">
  <a href="../README.md">English</a> | <a href="README.spa.md">Español</a> | <a href="README.brp.md">Português (BR)</a> | <a href="README.fra.md">Français</a> | <a href="README.deu.md">Deutsch</a> | <a href="README.ita.md">Italiano</a> | <a href="README.por.md">Português</a> | <a href="README.nld.md">Nederlands</a> | <a href="README.pol.md">Polski</a><br>
  <a href="README.tur.md">Türkçe</a> | <a href="README.vie.md">Tiếng Việt</a> | <a href="README.ind.md">Bahasa Indonesia</a> | <a href="README.hin.md">हिन्दी</a> | <a href="README.rus.md">Русский</a> | <a href="README.jpn.md">日本語</a> | <a href="README.zhs.md">简体中文</a> | <a href="README.zht.md">繁體中文</a> | <a href="README.kor.md">한국어</a>
</p>

---

## ✨ 機能

- **動画を GBA に変換**
  - あらゆる動画ファイルを再生可能な GBA ROM に変換します。
  - GOP ごとに VQ コードブック圧縮を使用した YUV444 色空間。
  - バンディングを軽減するオプションの Floyd-Steinberg ディザリング。
  - エンコード前のレターボックス、ストレッチ、またはカスタムクロップ。

- **ビジュアルエディタ**
  - 完全な再生コントロールを備え、あらゆる動画ファイルをロードしてプレビュー。
  - 選択した範囲のみをエンコードするための開始/終了マーカーを設定。
  - レターボックスとクロップを適用したリアルタイム GBA 出力プレビュー（240×160）。

- **エンコードプロファイル（プリセット）**
  - 6 つの内蔵プリセット：デフォルト、バランス、高品質、低 FPS、高速エンコード、オーディオなし。
  - カスタムユーザープリセットの保存、再読み込み、管理。
  - 完全なパラメータ制御：FPS、コードブックサイズ、K-means 反復回数、I フレーム間隔、動き補償など。

- **オーディオサポート**
  - **PCM**：8 ビット符号付きモノラル、サンプルレート 6500–44100 Hz。完全なシークサポート。
  - **ADPCM**：IMA ADPCM 4 ビット（約 50% 小さい）、GBA フレンドリーなレートにスナップ。シークは無効。
  - ボリューム調整およびオーディオなしモード。

- **逆コンパイルプロジェクトとの統合**
  - pret プロジェクト（pokefirered、pokeemerald など）で使用可能な `video.c`、`video.h`、バイナリアセットを出力。
  - 設定可能なスキップキー（`VIDEO_SKIP_KEY`）。
  - 統合手順については [`INTEGRATION.jpn.md`](INTEGRATION.jpn.md) を参照。

- **多言語 UI**
  - 18 言語をサポート。再起動せずに実行時に言語を変更可能。

- **エクスポート後のアクション**
  - エンコード完了後に、シャットダウン、スリープ、休止状態、ロック、ログオフ、または終了をオプションで実行。

---

## 🖼️ スクリーンショット

<p align="center"><img width="1104" height="806" src="../assets/readme/jpn_interface.png" alt="画像" /></p>

<p align="center"><img width="1071" height="798" src="../assets/readme/result.png" alt="画像" /></p>

---

## 🔄 仕組み

変換パイプラインは高性能な動画エンコード向けに最適化されており、並列処理とメモリマッピング（`memmap`）を活用して、RAM を蓄積することなく大容量の動画ファイルを処理します。

```mermaid
flowchart TD
    A([input.mp4]) --> B[1. FFmpeg 事前トランスコード]
    B --> C[2. フレーム抽出]
    C --> D[3. GOP 並列処理]
    D --> E[4. フレーム並列エンコード]
    E --> F[5. オーディオ抽出と適応]
    F --> G[6. devkitPro ビルド]
    G --> H([GBA_Video.gba])

    style A fill:#2d3748,stroke:#4a5568,stroke-width:2px,color:#fff
    style H fill:#2b6cb0,stroke:#3182ce,stroke-width:2px,color:#fff
    classDef steps fill:#1a202c,stroke:#2d3748,stroke-width:1px,color:#e2e8f0;
    class B,C,D,E,F,G steps;
```

### 🛠️ パイプラインの詳細

#### 1. FFmpeg 事前トランスコード

* **ジオメトリ：** オプションのクロップ $\rightarrow$ **240×160** への強制リサイズ（レターボックスまたはストレッチに対応）。
* **タイミング：** 正確な GBA ネイティブ FPS ターゲットへのフレームレート変換。
* **トリミング：** オプションの開始時間パラメータによる正確なタイムラインシーク。

#### 2. フレーム抽出とカラー管理

* **色空間：** **YUV444** 色空間に直接抽出。
* **ディザリング：** 最適な 15 ビット色表現のためのオプションの **Floyd-Steinberg** 空間誤差拡散。
* **メモリフットプリント：** フレームはディスクバックアップの `memmap` マトリックスに直接ストリーミングされ、数時間の動画でも **RAM の蓄積が 0%** であることを保証します。

#### 3. GOP（画像グループ）処理 `並列`

* **セグメンテーション：** 動画は 1 つの **I フレーム** とそれに続く複数の **P フレーム** で構成される独立した GOP に分割されます。
* **量子化：** **K-means** クラスタリングアルゴリズムを使用して、GOP ごとに局所的な VQ（ベクトル量子化）コードブックをトレーニングします。
* **最適化：** コードブックは構造的使用頻度によって自動的にソートされ、インデックス作成のオーバーヘッドを最小化します。

#### 4. フレームエンコード `並列`

* **I フレーム：** 局所的な VQ コードブックと組み合わせた全フレーム空間データを使用してエンコード。
* **P フレーム：** 前のフレームに対するデルタブロック（変更された領域）と動きベクトルのみを保存する時間圧縮。

#### 5. オーディオ抽出と適応性

* **PCM モード：** 選択したサンプルレートでのクリアで非圧縮のモノラル符号付き 8 ビットオーディオ。
* **ADPCM モード：** 圧縮された 4 ビット IMA ADPCM。リサンプリングによるカクつきを避けるため、数学的に最も近い GBA フレンドリーな再生レートにスナップされます。

#### 6. コンパイル

* アセットコンパイラは、エンコードされた動画、オーディオバイナリ、再生エンジンコンポーネントをバンドルします。
* 自動的に **devkitPro / make** を呼び出して、すべてをスタンドアロンのハードウェア互換 `GBA_Video.gba` ROM にリンクします。

---

## 📊 エンコードパラメータ

### 動画

| パラメータ | デフォルト | 範囲 | 効果 |
|---|---|---|---|
| ターゲット FPS | 9.9546 | 5.97 – 14.93 | 高いほど滑らか、ファイルサイズ大 |
| I フレーム間隔 | 60 | 1–999 | 短いほどシーク良好、ファイルサイズ大 |
| 差分しきい値 | 2.5 | 0.0–50.0 | 低いほどシャープ、ファイルサイズ大 |
| 分散しきい値 | 10.0 | 0.0–100.0 | 平坦ブロックとテクスチャブロックを分離 |
| カラーフォールバック | 10.0 | 0.0–100.0 | 平坦ブロックのフォールバック距離 |
| 強制 I しきい値 | 0.7 | 0.0–1.0 | シーン変更 I フレーム感度 |
| コードブックサイズ | 256 | 2–256 | 大きいほど高品質 |
| K-means 反復回数 | 200 | 1–2000 | 多いほど高品質、低速 |
| I フレーム重み | 3 | 1–10 | クラスタリングにおける I フレームブロックの重み |
| 動きしきい値 | 6 | 0–16 | 8×8 MC ブロックあたりの最大更新 2×2 サブブロック数 |
| ディザリング | オン | オン/オフ | Floyd-Steinberg、サイズ差は無視できる |
| 動き補償 | オン | オン/オフ | オフでエンコード高速化、P フレーム大 |

### オーディオ

| パラメータ | デフォルト | 範囲 |
|---|---|---|
| フォーマット | PCM | PCM / ADPCM |
| サンプルレート | 18157 Hz | 6500–44100 Hz |
| ボリューム | 100% | 0–200% |

### GBA ネイティブ FPS 値

| FPS | 使用例 |
|-----|----------|
| 5.9727 | 最小サイズ |
| 6.6364 | 非常にコンパクト |
| 7.4659 | コンパクト |
| 8.5325 | 中程度 |
| **9.9546** | **デフォルト — 最良のバランス** |
| 11.9455 | 滑らかな動き |
| 14.9319 | 最大（高動きコンテンツ） |

---

## 📦 ファイルサイズリファレンス

| FPS | 動画/分 | PCM 18157 Hz | ADPCM 18157 Hz | オーディオなし |
|-----|-----------|--------------|----------------|----------|
| 14.9319 | ~6.0 MB | ~6.9 MB | ~6.5 MB | ~6.0 MB |
| **9.9546** | **~4.2 MB** | **~5.0 MB** | **~4.6 MB** | **~4.2 MB** |
| 5.9727 | ~2.5 MB | ~3.3 MB | ~3.0 MB | ~2.5 MB |

32 MB カートリッジ容量（概算）：

| FPS | PCM 18157 Hz | ADPCM 18157 Hz | オーディオなし |
|-----|--------------|----------------|----------|
| 14.9319 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~9:45 | ~10:45 | ~12:45 |

---

## 🎮 GBA コントロール（スタンドアロン ROM）

| ボタン | PCM | ADPCM |
|--------|-----|-------|
| START / A — 一時停止 / 再開 | ✓ | ✓ |
| B — ミュート / ミュート解除 | ✓ | ✓ |
| 右 — 3 秒早送り | ✓ | ✗ |
| 左 — 3 秒巻き戻し | ✓ | ✗ |
| SELECT — コントロールロック / ロック解除 | ✓ | ✓ |

> ADPCM ではシーク（左/右）は利用できません。IMA ADPCM 予測子は累積的であるため、ウォームアップなしで任意のバイトオフセットにジャンプすると、オーディオが破損するためです。

---

## 🏗️ アーキテクチャ概要

**Python** と **PySide6 / PySide2**（Python バージョンに応じて自動検出）で構築：

- **`VideoEditor`** — メインウィンドウ、動画の読み込み、プレビュー、エクスポートを管理。
- **`VideoController`** — フレーム正確なシークを備えた OpenCV ベースの再生。
- **`PresetManager`** — 内蔵およびユーザー定義のエンコードプリセット。
- **`VideoEncoderCore`** — GOP 並列 VQ エンコーダー（K-means + 動き補償）。
- **`AudioEncoder`** — バンドルされた ffmpeg (imageio-ffmpeg) による PCM / IMA ADPCM 抽出器。
- **`Translator` / `ConfigManager`** — 実行時の言語切り替えと永続的な設定。

---

## 📦 インストール

### オプション 1 — インストーラー（推奨）

[GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases) からダウンロード：

| インストーラー | Python | OS |
|---|---|---|
| `GBAVideoStudio_Setup.exe` | バンドル | Windows 10 / 11 |
| `GBAVideoStudio_Legacy_Setup.exe` | バンドル | Windows 7 / 8 / 8.1 |

### オプション 2 — ポータブル

[GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases) から `GBAVideoStudio_Portable.7z` をダウンロードし、任意の場所に解凍して `GBAVideoStudio.exe` を実行します。インストールは不要です。

| アーカイブ | Python | OS |
|---|---|---|
| `GBAVideoStudio_Portable.7z` | バンドル (PySide2) | Windows 7+ |

> ポータブルビルドは、初回起動時に Windows レジストリに自身の場所を登録するため、内蔵アップデーターは解凍場所に関係なくアプリケーションを特定できます。

---

### オプション 3 — ソースから実行

#### 要件

| 環境 | Python | Qt バックエンド |
|---|---|---|
| モダン | 3.10+ | PySide6（自動） |
| レガシー | 3.8 / 3.9 | PySide2 5.15.2（自動） |

#### 外部ツール

- **devkitPro** — [devkitpro.org](https://devkitpro.org/wiki/Getting_Started) から `gba-dev` グループをインストール（ROM コンパイルにのみ必要 — ビデオ変換はなくても動作します）

> ffmpeg は `imageio-ffmpeg` 経由で自動的にバンドルされます — 別途インストールは不要です。

#### 手順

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

## 🚀 クイックスタート

1. **動画を開く** — ファイル → 動画を開く または `Ctrl+O`。
2. **範囲を設定**（オプション）— 開始フレームに移動し `Ctrl+PageUp` を押す；終了フレームに移動し `Ctrl+PageDown` を押す。
3. **出力フィルタを設定** — レターボックスを有効/無効にし、クロップを設定（`x,y,w,h`）、フィルタ適用をクリックしてプレビュー。
4. **プリセットを選択** — プリセットドロップダウンから選択（デフォルト、バランス、高品質、低 FPS、高速エンコード、オーディオなし）または個別のパラメータを調整。
5. **出力フォルダを選択** — 参照をクリック。
6. **ROM をビルド** — ROM をビルド をクリック。進捗と経過時間がステータスバーに表示されます。
7. **完了** — ポップアップにメモリ使用量（ROM / EWRAM / IWRAM）が表示されます。`.gba` ファイルは出力フォルダにあります。

---

## 🧩 逆コンパイルプロジェクトとの統合

エンコード後、`output/` フォルダには、pret 逆コンパイルプロジェクトに動画を埋め込むために必要なすべてが含まれています：

```
output/
  graphics/video/     → <プロジェクト>/graphics/video/ にコピー（エンコードごとに再生成）
  include/video.h     → <プロジェクト>/include/video.h にコピー（エンコードごとに再生成）
  src/video.c         → <プロジェクト>/src/video.c にコピー（1 回だけコピー）
  INTEGRATION.jpn.md
```

完全な統合ガイド、Task API リファレンス、スキップキー設定については [`INTEGRATION.jpn.md`](INTEGRATION.jpn.md) を参照してください。

---

## ⚙️ 設定とローカライズ

- 設定は `config.ini` に保存され、セッション間で保持されます（言語、出力フォルダ、プレビューモード、最大ワーカー数、デフォルトプリセットなど）。
- 言語は **設定 → 言語** から実行時に変更可能です — 動画情報、プリセット名、メモリテーブルヘッダーを含むすべての UI 文字列が即座に更新されます。

---

## 🤝 貢献

1. このリポジトリをフォークします。
2. 機能ブランチを作成します：`git checkout -b feature/マイ機能`
3. 変更をコミットします：`git commit -am "マイ機能を追加"`
4. プッシュします：`git push origin feature/マイ機能`
5. プルリクエストを開きます。

---

## 🙏 謝辞

- **[Ausar's GBA Video Player](https://github.com/ArcheyChen/gba_video)** by ArcheyChen — 動画再生のアーキテクチャのインスピレーション。ここで使用されているエンジンには、カスタムバグ修正と重要な IWRAM/EWRAM 最適化が含まれています。
- **[8ad ADPCM コーデック](https://pineight.com/gba/#8ad)** by Damian Yerrick（"PinoBatch"）— IMA ADPCM オーディオサポートの概念的基盤。メモリ性能向上のために最適化されています。

---

## 📄 ライセンス

**GNU General Public License v3.0 (GPL-3.0)** の下でライセンスされています。
派生プロジェクトはオープンソースである必要があります。詳細は [LICENSE](LICENSE) を参照してください。

---

## 📩 連絡先とサポート

<p align="left">
  <a href="https://discord.gg/wsFFExCWFu">
    <img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord サーバー" /><img src="https://img.shields.io/badge/CompuMax_Dev's-gray?style=for-the-badge" alt="Discord に参加" />
  </a>
</p>

このツールがお役に立った場合は、開発のサポートをご検討ください：

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/compumax)
