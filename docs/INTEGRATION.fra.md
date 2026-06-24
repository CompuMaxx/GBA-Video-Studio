# GBA Video Studio — Intégration de projets de décompilation

Guide d'intégration pour les projets de décompilation (tels que **pokefirered** et **pokeemerald**).

## Démonstrations

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 Traductions

Ce guide est disponible dans les langues suivantes :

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

## Table des matières

1. [Fichiers requis](#1-fichiers-requis)
2. [Intégration du code](#2-intégration-du-code)
3. [Exemple d'implémentation](#3-exemple-dimplémentation)
4. [Configuration avancée](#4-configuration-avancée)
5. [Dépannage](#5-dépannage)

---

## 1. Fichiers requis

Après avoir encodé une vidéo avec **GBA Video Studio**, vous trouverez un dossier `output/`. Copiez ces fichiers dans la structure de votre projet :

| Source (`output/`) | Destination dans votre projet |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **Note :** `video.h` et `graphics/video/` sont régénérés à chaque nouvel encodage ; remplacez-les systématiquement. `video.c` n'a besoin d'être copié qu'une seule fois.

---

## 2. Intégration du code

### 2.1 Header
Incluez le fichier header dans les fichiers `.c` où vous avez besoin de contrôler le lecteur :

```c
#include "video.h"

```

### 2.2 API de contrôle

Utilisez ces fonctions pour gérer la lecture :

```c
// Initialise et démarre la vidéo. À appeler après ResetTasks().
u8 VideoPlayer_Start(void);

// Renvoie TRUE une fois la vidéo terminée et les ressources libérées.
bool8 VideoPlayer_IsDone(void);

// Arrête immédiatement la lecture et restaure l'état du matériel.
void VideoPlayer_ForceStop(void);

```

---

## 3. Exemple d'implémentation

Le modèle recommandé consiste à gérer l'état au sein de `gMain.state` dans votre callback :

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
            SetMainCallback2(CB2_YourNextScreen); // Écran suivant
        break;
    }
}

```

---

## 4. Configuration avancée

### Touche d'omission (Skip)

La ou les touches d'omission sont déterminées par vos paramètres dans l'application au moment de l'encodage. Cependant, vous pouvez remplacer manuellement cette configuration en définissant `VIDEO_SKIP_KEY` dans votre fichier source avant d'inclure `video.h` (vous pouvez utiliser un masque binaire pour combiner plusieurs boutons, par ex. `A_BUTTON | B_BUTTON | START_BUTTON`) :

```c
// Dans votre fichier source :
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

Pour désactiver complètement l'omission, utilisez `#define VIDEO_SKIP_KEY 0`.

---

## 5. Dépannage

* **Erreur : `undefined reference to VideoPlayer_Start`**
Assurez-vous que `src/video.c` est copié dans le répertoire `src/` de votre projet et que le système de build l'inclut.
* **Erreur : `cannot open graphics/video/video_data.bin`**
Vérifiez que le dossier `graphics/video/` contient tous les fichiers générés par l'application.
* **Audio déformé ou fluctuations de volume (ADPCM)**
Assurez-vous que `VideoPlayer_Start()` n'est appelé qu'une seule fois au démarrage de la séquence (le modèle `gMain.state` ci-dessus empêche les appels multiples).
