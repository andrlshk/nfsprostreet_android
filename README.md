<div align="center">

# NFS ProStreet — Android (ARM64)

**Native static AOT recompilation port of *Need for Speed: ProStreet* (PC v1.1) for Android `arm64-v8a`**

![Platform](https://img.shields.io/badge/Platform-Android%2010%2B%20(arm64--v8a)-3DDC84?style=flat-square&logo=android&logoColor=white)
![Renderer](https://img.shields.io/badge/Renderer-Native%20Vulkan%20(ps__vk)-AC162C?style=flat-square&logo=vulkan&logoColor=white)
![Release](https://img.shields.io/badge/Release-v1.0%20(vc236)-C2D100?style=flat-square)
![License](https://img.shields.io/badge/License-Noncommercial%20(PolyForm%201.0)-informational?style=flat-square)

**Pure ARM64 execution (no x86 emulator) · Custom Vulkan renderer · Built-in launcher & archive extractor · Turnip Mesa 27**

[Download](https://github.com/andrlshk/nfsprostreet_android/releases/latest) · [Русская версия](#-русская-версия)

</div>

> **Legal Notice:** This repository and APK contain **no copyrighted game files**. You must supply your own legal PC copy of *Need for Speed: ProStreet*.

---

## Features

- **Native ARM64 AOT Port** — static recompilation based on [`uvindusl/NFSProStreet_online`](https://github.com/uvindusl/NFSProStreet_online) (no Wine/Box64/Winlator).
- **Custom Vulkan Renderer (`ps_vk`)** — bindless + FP16 fast path (Turnip / capable GPUs) and safe fallback path (`system` Vulkan).
- **Drivers** — **System Vulkan** enabled by default (Mali, PowerVR, Xclipse, Adreno). **Turnip Mesa 27** is bundled and selectable in **Graphics** for Snapdragon / Adreno.
- **Performance & Stability**
  - Unified `ADPF` (`APerformanceHintManager`) + `ANativeWindow_setFrameRate()` (Android 12+, safe `dlsym` fallback on older Android).
  - Big+prime CPU pool scheduling (`rt_pin=2`).
  - Menu-only 60 FPS cap to keep thermals low before the race (racing is uncapped).
  - `cmd_queue=0` (sync inline) default for Turnip stability.
  - VB `NOOVERWRITE` dirty-range upload, per-frame UBO deduplication (`1024`), and fallback descriptor set cache (`1024`).
- **Custom Launcher & Localization**
  - **16 launcher languages:** English, Русский, Español, Português (BR), Українська, Bahasa Indonesia, Türkçe, 简体中文, Polski, Deutsch, Français, Italiano, 繁體中文, Tiếng Việt, Filipino, العربية (RTL).
  - **In-game language selector** right in the launcher, plus built-in **localization & voiceover import/download** (automatically detects missing language packs and installs them straight into the discovered game folder).
  - Built-in archive extractor (`libarchive` + `libzstd` + `liblzma`) supporting `.tar.zst`, `.7z`, `.zip`, `.rar`, `.tar.xz`.
  - Automatic nested folder detection for `nfs.exe` inside `/storage/emulated/0/nfsps/`.
  - Exact screen aspect-ratio resolution list (`480p` up to native).
- **Controls & Live HUD Editor**
  - **3 gearbox / shifting modes:** sequential `Shift Up / Down` buttons, **swipe shifter**, and full **H-pattern gearbox** (`1–6`, `R`, `N`) with optional **clutch** pedal.
  - **Full HUD layout editor:** drag and scale every touch button **as well as live game HUD elements (minimap, speedometer / tachometer)**.
  - **Dedicated drag warmup layout** (shows only Gas + Pause).
  - **ProStreet-style FPS counter** (movable & toggleable in controls settings).
  - **Seamless gamepad / touch switching:** touch controls hide on gamepad input and reappear immediately on screen tap.

---

## Requirements

| Component | Requirement |
|---|---|
| OS | Android 10+ (`minSdk 29`, `targetSdk 36`) |
| Architecture | `arm64-v8a` |
| GPU | Vulkan 1.1+ (Adreno recommended with Turnip; `system` default for others) |
| Storage | ~4–6 GB free space for game files |
| Game Files | Legal PC copy of *Need for Speed: ProStreet* (`nfs.exe` + data) |

---

## Installation

1. Download and install **`nfsps-v1.0.apk`** (`~35 MB`) from [Releases](https://github.com/andrlshk/nfsprostreet_android/releases/latest).
2. On first launch, grant **All files access** (`MANAGE_EXTERNAL_STORAGE`).
3. Choose one option:
   - Unpack your archive (`.tar.zst`, `.7z`, `.zip`, `.rar`, `.tar.xz`) right inside the launcher into `/storage/emulated/0/nfsps/`, **or**
   - Copy your existing PC game folder into `/storage/emulated/0/nfsps/` (nested subfolders are scanned automatically).
4. *(Optional)* In **Graphics**, select your preferred render resolution (strictly matching your screen aspect ratio) and driver (`Turnip Mesa 27` on Snapdragon / Adreno).

---

## Recommended Settings Preset (Max FPS)

For the best FPS while keeping cars sharp and detailed:
- **World Detail:** Minimum / Low
- **Car Detail / Effects:** Maximum / High
- **Smoke:** Off

> **Note:** This is the **first public build (`v1.0`)** with an initial test optimization pass. Performance, compatibility, and visual fixes will continue to be refined based on player feedback and logs.

## Known Issues (`v1.0`)

- A road mesh chunk may briefly flicker white on some tracks.
- Primarily tested on **Xiaomi 12X** (Snapdragon 870 / Adreno 650) and **POCO F7** (`Xiaomi 25053PC47G`, Adreno 825). Compatibility and speed on Mali / PowerVR / other drivers may vary.
- At full native resolution on high-DPI screens, lower the render resolution in **Graphics** if you hit high temperatures.

---

## Bug Reports

Please attach **`/storage/emulated/0/nfsps/nfsps_on.log`** and include:
- Device model & SoC
- Android version
- Driver (`system` or `Turnip`) and selected resolution

---

## Credits & Third-Party Licenses

- Lifter & x86-to-C runtime based on **[uvindusl/NFSProStreet_online](https://github.com/uvindusl/NFSProStreet_online)** (*PolyForm Noncommercial License 1.0.0*). This Android port is strictly **non-commercial**.
- **Turnip (Mesa 27)** & **[libadrenotools](https://github.com/bylaws/libadrenotools)** for custom Adreno Vulkan driver loading.
- **libarchive**, **zstd**, and **XZ / liblzma** for built-in archive extraction.

*Unofficial fan port, not affiliated with or endorsed by Electronic Arts. Need for Speed and Need for Speed: ProStreet are trademarks of Electronic Arts Inc. Built with assistance from AI coding tools.*

---

## Русская версия

**Нативный статический AOT-порт *Need for Speed: ProStreet* (PC v1.1) на Android `arm64-v8a`.**

> **Важно:** в репозитории и APK **нет** игровых файлов. Нужна собственная легальная ПК-копия *Need for Speed: ProStreet*.

### Возможности
- **Чистый ARM64 (без эмулятора x86)** на базе [`uvindusl/NFSProStreet_online`](https://github.com/uvindusl/NFSProStreet_online).
- **Свой Vulkan-рендерер (`ps_vk`):** `bindless` + `FP16` путь для Turnip/совместимых GPU и fallback для `system` Vulkan.
- **Драйверы:** по умолчанию стоит **`system` Vulkan** (для Mali / PowerVR / Xclipse / Adreno); **Turnip Mesa 27** встроен в APK и включается в разделе **Графика**.
- **Оптимизации и стабильность:**
  - Единая `ADPF`-сессия (`APerformanceHintManager`) + `ANativeWindow_setFrameRate()` (Android 12+, безопасный `dlsym` на более старых версиях).
  - Пул big+prime ядер (`rt_pin=2`).
  - Лок `60 FPS` **только в меню** (чтобы не греть телефон до гонки; сама гонка без лимита).
  - `cmd_queue=0` по умолчанию (стабильность Turnip).
  - `VB NOOVERWRITE` dirty-range, UBO deduplication (`1024`), кэш дескрипторов `fallback_pool` (`1024`).
- **Лаунчер и локализация:**
  - **16 языков лаунчера:** English, Русский, Español, Português (BR), Українська, Bahasa Indonesia, Türkçe, 简体中文, Polski, Deutsch, Français, Italiano, 繁體中文, Tiếng Việt, Filipino, العربية (с поддержкой RTL).
  - **Удобный выбор языка игры** прямо в лаунчере + **импорт и скачивание локализации / озвучки** (лаунчер сам проверяет наличие нужного языкового пакета и ставит файлы именно в найденную папку игры).
  - Встроенный распаковщик (`.tar.zst`, `.7z`, `.zip`, `.rar`, `.tar.xz`) на базе `libarchive` + `libzstd` + `liblzma`.
  - Автопоиск `nfs.exe` во вложенных папках внутри `/storage/emulated/0/nfsps/`.
  - Выбор разрешения строго под соотношение сторон вашего экрана (вплоть до `480p`).
- **Управление и редактор HUD:**
  - **3 режима КПП:** обычные кнопки `Shift Up / Down`, **свайп-шифтер** и полноценная **H-образная коробка** (`1–6`, `R`, `N`) с кнопкой **сцепления**.
  - **Свободный редактор раскладки:** можно двигать и масштабировать не только все сенсорные кнопки, **но и элементы игрового HUD — миникарту и спидометр/тахометр**.
  - **Отдельный режим прогрева шин в драге:** на экране остаются только газ и пауза.
  - **Счётчик FPS в стиле ProStreet** (можно двигать и включать/выключать в настройках управления).
  - **Автопереключение с геймпадом:** при нажатии с геймпада тач-кнопки исчезают, при касании экрана — сразу возвращаются.

### Установка
1. Установите **`nfsps-v1.0.apk`** (~35 МБ).
2. При первом запуске выдайте **Доступ ко всем файлам**.
3. Распакуйте свой архив с игрой прямо в лаунчере в `/storage/emulated/0/nfsps/` **или** скопируйте папку с ПК-версией в `/storage/emulated/0/nfsps/`.
4. *(Опционально)* В разделе **Графика** выберите разрешение и драйвер (`Turnip Mesa 27` на Snapdragon/Adreno).

### Рекомендуемый пресет настроек (максимум FPS)
Чтобы выжать максимум FPS без потери нормального вида машин:
- **Мир (World Detail):** минимум
- **Машины (Car Detail / Effects):** максимум
- **Дым (Smoke):** выкл

> **Примечание:** это **первый публичный билд (`v1.0`)** с тестовой оптимизацией. Стабильность, производительность и графика будут дальше дорабатываться после сбора достаточного количества фидбека и логов.

### Известные проблемы (`v1.0`)
- На некоторых трассах может кратковременно мигать кусок дороги.
- Основной тест: **Xiaomi 12X** (SD 870 / Adreno 650) и **POCO F7** (`Xiaomi 25053PC47G`, Adreno 825). На Mali / PowerVR поведение может отличаться.

### Репорты багов
Прикладывайте **`/storage/emulated/0/nfsps/nfsps_on.log`**, модель устройства/SoC, версию Android, выбранный драйвер и разрешение.
