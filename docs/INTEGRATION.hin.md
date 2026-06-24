# GBA Video Studio — डिकंपाइलेशन प्रोजेक्ट इंटीग्रेशन

डिकंपाइलेशन प्रोजेक्ट्स (जैसे **pokefirered** और **pokeemerald**) के लिए इंटीग्रेशन गाइड।

## प्रदर्शन

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 अनुवाद

यह गाइड निम्नलिखित भाषाओं में उपलब्ध है:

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

## विषय - सूची

1. [आवश्यक फाइलें](#1-आवश्यक-फाइलें)
2. [कोड इंटीग्रेशन](#2-कोड-इंटीग्रेशन)
3. [इम्प्लीमेंटेशन उदाहरण](#3-इम्प्लीमेंटेशन-उदाहरण)
4. [एडवांस्ड कॉन्फ़िगरेशन](#4-एडवांस्ड-कॉन्फ़िगरेशन)
5. [समस्या निवारण](#5-समस्या-निवारण)

---

## 1. आवश्यक फाइलें

**GBA Video Studio** के साथ वीडियो एनकोड करने के बाद, आपको एक `output/` फ़ोल्डर मिलेगा। इन फाइलों को अपने प्रोजेक्ट स्ट्रक्चर में कॉपी करें:

| सोर्स (`output/`) | आपके प्रोजेक्ट में डेस्टिनेशन |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **नोट:** `video.h` और `graphics/video/` हर बार नया एनकोडिंग करने पर फिर से जेनरेट होते हैं; उन्हें हमेशा रिप्लेस करें। `video.c` को केवल एक बार कॉपी करने की आवश्यकता है।

---

## 2. कोड इंटीग्रेशन

### 2.1 हेडर
हेडर फ़ाइल को उन `.c` फाइलों में शामिल करें जहाँ आपको प्लेयर को कंट्रोल करने की आवश्यकता है:

```c
#include "video.h"

```

### 2.2 कंट्रोल API

प्लेबैक को मैनेज करने के लिए इन फंक्शन्स का उपयोग करें:

```c
// वीडियो को इनिशियलाइज़ और स्टार्ट करें। ResetTasks() के बाद कॉल करें।
u8 VideoPlayer_Start(void);

// वीडियो खत्म होने और रिसोर्सेज फ्री होने पर TRUE रिटर्न करता है।
bool8 VideoPlayer_IsDone(void);

// तुरंत प्लेबैक रोकें और हार्डवेयर स्टेट रिस्टोर करें।
void VideoPlayer_ForceStop(void);

```

---

## 3. इम्प्लीमेंटेशन उदाहरण

रिकमेंडेड पैटर्न यह है कि अपने कॉलबैक में `gMain.state` के भीतर स्टेट को मैनेज करें:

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
            SetMainCallback2(CB2_YourNextScreen); // अगली स्क्रीन
        break;
    }
}

```

---

## 4. एडवांस्ड कॉन्फ़िगरेशन

### स्किप की (Skip Key)

स्किप की (keys) एनकोडिंग के समय एप्लिकेशन में आपकी सेटिंग्स द्वारा निर्धारित की जाती हैं। हालांकि, आप `video.h` को शामिल करने से पहले अपनी सोर्स फ़ाइल में `VIDEO_SKIP_KEY` को परिभाषित करके इस कॉन्फ़िगरेशन को मैन्युअल रूप से ओवरराइड कर सकते हैं (आप कई बटनों को संयोजित करने के लिए बिटमास्क का उपयोग कर सकते हैं, जैसे: `A_BUTTON | B_BUTTON | START_BUTTON`):

```c
// अपनी सोर्स फ़ाइल में:
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

स्किपिंग को पूरी तरह से डिसेबल करने के लिए, `#define VIDEO_SKIP_KEY 0` का उपयोग करें।

---

## 5. समस्या निवारण

* **त्रुटि: `undefined reference to VideoPlayer_Start`**
सुनिश्चित करें कि `src/video.c` को आपके प्रोजेक्ट की `src/` डायरेक्टरी में कॉपी किया गया है और बिल्ड सिस्टम इसे शामिल कर रहा है।
* **त्रुटि: `cannot open graphics/video/video_data.bin`**
सत्यापित करें कि `graphics/video/` फ़ोल्डर में एप्लिकेशन द्वारा जेनरेट की गई सभी फाइलें मौजूद हैं।
* **विकृत ऑडियो या वॉल्यूम में उतार-चढ़ाव (ADPCM)**
सुनिश्चित करें कि `VideoPlayer_Start()` को सीक्वेंस शुरू करते समय केवल एक बार कॉल किया जाता है (ऊपर दिया गया `gMain.state` पैटर्न मल्टीपल कॉल्स को रोकता है)।
