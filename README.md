# GBA-S40

[English](#english) | [Русский](#русский)

---

<a id="english"></a>
## English

Native Game Boy Advance emulator for **Nokia Series 40** feature phones, powered by **gpSP (ARM dynarec)** and the **s40homebrew** runtime.

> **Tested on:** Nokia X2-00 (`RM-618`, Series 40 6th Edition, Broadcom BCM21351 ARM9).  
> Other S40 models are currently untested and may require firmware/display/input adaptation.

### Features (v0.8.1)

- **Native gpSP core** with **ARM dynarec** (`s40_jit_mem`)
- **Audio support** with volume control
- **Built-in `.gba` file browser** (*Browse ROM*) + auto-scan for `C:/predefgallery/gba/`, `C:/gba/`, `D:/gba/`
- **Saves & Savestates** and persistent settings (`gba_s40.cfg`)
- **Display modes:** `1:1`, `FULL`, `ROT-R`, `ROT-L`
- **Fast-Forward**, **Rewind**, **Frameskip** (`AUTO` / manual), **Turbo**, **Night mode**, and configurable **ROM Cache**
- **HLE / external BIOS** option, **EN / RU** interface, and optional 3D intro

### Installation & Usage

1. Download **`GBA-S40-0.8.1.jar`** (and `.jad` if required by your device) from **[Releases](../../releases)**.
2. Copy your `.gba` ROMs (and optional `gba_bios.bin`) to your phone or SD card (e.g., `C:/predefgallery/gba/`, `C:/gba/`, or `D:/gba/`). *No copyrighted ROMs or BIOS files are included in this repository.*
3. Launch the MIDlet and select a ROM via **Browse ROM** or the built-in list.

### Controls

| Key | Action |
| :--- | :--- |
| `2` / `4` / `6` / `8` | D-Pad (Up / Left / Right / Down) |
| `5` | **A** |
| `0` | **B** |
| `1` / `3` | **L** / **R** |
| `7` / `9` | **Select** / **Start** |
| `L-SOFT` | **Fast-Forward** |
| `R-SOFT` | **Rewind** / Back in menus |
| `#` | Toggle **Frameskip** |
| `*` | Pause & Save menu |

---

<a id="русский"></a>
## Русский

Нативный эмулятор Game Boy Advance для кнопочных телефонов **Nokia Series 40** на базе **gpSP (ARM dynarec)** и рантайма **s40homebrew**.

> **Проверено на:** Nokia X2-00 (`RM-618`, Series 40 6th Edition, Broadcom BCM21351 ARM9).  
> Другие модели S40 пока не тестировались и могут требовать адаптации под прошивку, экран и клавиатуру.

### Возможности (v0.8.1)

- **Нативное ядро gpSP** с поддержкой **ARM dynarec** (`s40_jit_mem`)
- **Звук** с регулировкой громкости
- **Файловый браузер `.gba`** прямо в мидлете (*Browse ROM*) + автосканирование `C:/predefgallery/gba/`, `C:/gba/`, `D:/gba/`
- **Сохранения (Saves & Savestates)** и автосохранение настроек (`gba_s40.cfg`)
- **Режимы экрана:** `1:1`, `FULL`, `ROT-R`, `ROT-L`
- **Ускорение (Fast-Forward)**, **перемотка (Rewind)**, **Frameskip** (`AUTO` / ручной), **Turbo**, **Night mode** и настраиваемый **ROM Cache**
- Выбор **HLE / файл BIOS**, переключатель языка (**RU / EN**) и 3D-интро при запуске

### Установка и запуск

1. Скачайте **`GBA-S40-0.8.1.jar`** (и `.jad`, если нужно) из раздела **[Releases](../../releases)**.
2. Скопируйте `.gba`-игры (и при желании свой `gba_bios.bin`) на телефон или карту памяти (например, в `C:/predefgallery/gba/`, `C:/gba/` или `D:/gba/`). *Репозиторий не содержит защищённых игр и BIOS.*
3. Запустите мидлет и выберите игру через **Browse ROM** или встроенный список.

### Управление в игре

| Кнопка | Действие |
| :--- | :--- |
| `2` / `4` / `6` / `8` | Крестовина (Вверх / Влево / Вправо / Вниз) |
| `5` | **A** |
| `0` | **B** |
| `1` / `3` | **L** / **R** |
| `7` / `9` | **Select** / **Start** |
| `Л. софт` (`L-SOFT`) | Ускорение (**Fast-Forward**) |
| `П. софт` (`R-SOFT`) | Перемотка (**Rewind**) / Назад в меню |
| `#` | Переключение **Frameskip** |
| `*` | Меню паузы и сохранений |

---

## Credits & License / Авторство и лицензия

- **Port Author / Автор порта:** Danil Kolesnik (Данил Колесник)
- **Emulator Core / Ядро:** [gpSP](https://github.com/libretro/gpsp) by Exophase / libretro (**GPLv2**)
- **S40 Native Runtime / Нативный рантайм:** [s40homebrew/s40](https://github.com/s40homebrew/s40) (**MIT**)
- **Project License / Лицензия проекта:** Distributed under **GPLv2** in accordance with the `gpSP` core license.
