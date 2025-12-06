# Gothic 3 Autosave Plugin

(Deutsche Version unten / German version below)

Ein Plugin für **Gothic 3**, das eine automatische, rotierende Speicherfunktion hinzufügt.  
Nie wieder stundenlangen Fortschritt verlieren, weil man vergessen hat, F5 zu drücken!

> **Hinweis zur Erstellung / Note on creation:** > Dieses Projekt wurde von **LostSaenna** mit Unterstützung von künstlicher Intelligenz (Google Gemini) entwickelt.

---

# 🇩🇪 DEUTSCH (German)

## 🎮 Für Spieler (Nutzer)

### Voraussetzungen
Damit die Mod funktioniert, benötigst du eine gepatchte Version von Gothic 3:
* ✅ **Pflicht:** Community Patch 1.75
* 👍 **Empfohlen:** UpdatePack (für Fehlerbehebungen)
* 🚀 **Sehr Empfohlen:** Parallel Universe Patch (für Stabilität und Performance)

### Installation
Die Installation ist sehr einfach ("Drag & Drop"):

1. Lade das Archiv herunter und entpacke es.
2. Du findest einen Ordner namens `Gothic 3`.
3. Kopiere diesen Ordner **direkt** in dein Gothic 3 Installationsverzeichnis (dort, wo auch die `Gothic3.exe` liegt).
4. Windows wird fragen, ob Ordner zusammengeführt werden sollen -> Bestätigen mit **"Ja"**.

> **Info:** Es werden keine Originaldateien überschrieben. Die Mod fügt lediglich eine `.dll` in den `Scripts`-Ordner und eine Konfigurationsdatei hinzu.

### Konfiguration
Nach der Installation (oder dem ersten Start) findest du eine Konfigurationsdatei unter:
`Gothic 3/Ini/Autosave.ini`

Du kannst diese Datei mit einem Texteditor öffnen, um das Verhalten anzupassen:

    [Settings]
    IntervalMinutes=10   ; Wie oft soll gespeichert werden? (in Minuten)
    MaxSlots=10          ; Wie viele Autosaves sollen behalten werden, bevor der älteste überschrieben wird?

### Wie es funktioniert
* Das Plugin läuft unauffällig im Hintergrund.
* Alle **X Minuten** prüft es, ob gespeichert werden kann (kein Kampf, keine Dialoge, Spiel im Vordergrund).
* Es nutzt technisch den Schnellspeicher-Slot (F5), benennt diesen aber sofort um (z.B. in `Autosave_Slot_001.g3sav`).
* So hast du immer eine Historie der letzten 10 Speicherstände, ohne deinen eigenen manuellen Schnellspeicherstand zu verlieren.

---

## 🛠️ Für Entwickler

Der Quellcode ist offen und darf (unter Berücksichtigung der Lizenz) gerne weiterentwickelt, geforkt oder verbessert werden!

### Projektstruktur
* `src/`: Enthält den C++ Quellcode.
* `CleanBuild.bat`: Ein One-Click-Build-Script für Windows.
* `CMakeLists.txt`: Die Build-Konfiguration.

### Build-Anleitung
Um das Projekt selbst zu kompilieren, benötigst du:
1.  **Visual Studio 2019 oder 2022** (mit "Desktop development with C++").
2.  **CMake** (wird meist mit Visual Studio installiert).

**Der einfache Weg:**
Führe einfach die `CleanBuild.bat` aus.
* Das Skript sucht automatisch deine Visual Studio Installation.
* Es setzt die Umgebung auf **x86** (wichtig, da Gothic 3 eine 32-Bit Anwendung ist).
* Es erstellt einen `build`-Ordner, kompiliert das Projekt und kopiert die fertige DLL in den lokalen `Gothic 3/Scripts` Ordner zum Testen.

**Wichtige technische Hinweise:**
* **Kein SDK nötig:** Das Projekt ist "Self-Contained". Alle nötigen Header-Definitionen sind in `G3Prerequists.h` enthalten, um Abhängigkeiten zu minimieren.
* **Architektur:** Gothic 3 ist strikt **32-Bit (x86)**. Ein 64-Bit Build wird nicht funktionieren.
* **Runtime:** Das Plugin linkt dynamisch gegen die MSVC Runtime.

---

## ⚖️ Lizenz

Dieses Projekt steht unter einer **angepassten MIT-Lizenz**.

* ✅ **Erlaubt:** Nutzung, Modifikation, Verbreitung, Forken.
* ❌ **Verboten:** Kommerzielle Nutzung (Verkauf der Mod oder davon abgeleiteter Werke).

Siehe `LICENSE.txt` für Details.

Copyright (c) 2025 LostSaenna

=============================================================================

# 🇺🇸 ENGLISH

## 🎮 For Players (Users)

### Requirements
To use this mod, you need a patched version of Gothic 3:
* ✅ **Mandatory:** Community Patch 1.75
* 👍 **Recommended:** UpdatePack (for bugfixes)
* 🚀 **Highly Recommended:** Parallel Universe Patch (for stability and performance)

### Installation
Installation is simple "Drag & Drop":

1. Download and extract the archive.
2. You will find a folder named `Gothic 3`.
3. Copy this folder **directly** into your Gothic 3 installation directory (where `Gothic3.exe` is located).
4. Windows will ask to merge folders -> Confirm with **"Yes"**.

> **Info:** No original files are overwritten. The mod only adds a `.dll` to the `Scripts` folder and a configuration file.

### Configuration
After installation (or first launch), you will find a configuration file at:
`Gothic 3/Ini/Autosave.ini`

You can open this file with a text editor to adjust behavior:

    [Settings]
    IntervalMinutes=10   ; How often should it save? (in minutes)
    MaxSlots=10          ; How many autosaves to keep before overwriting the oldest?

### How it works
* The plugin runs quietly in the background.
* Every **X minutes**, it checks if saving is possible (no combat, no dialogues, game is in foreground).
* Technically, it uses the QuickSave slot (F5), but immediately renames it (e.g., to `Autosave_Slot_001.g3sav`).
* This gives you a history of the last 10 savegames without losing your own manual QuickSave.

---

## 🛠️ For Developers

The source code is open and can be further developed, forked, or improved (respecting the license)!

### Project Structure
* `src/`: Contains C++ source code.
* `CleanBuild.bat`: A one-click build script for Windows.
* `CMakeLists.txt`: Build configuration.

### Build Instructions
To compile the project yourself, you need:
1.  **Visual Studio 2019 or 2022** (with "Desktop development with C++").
2.  **CMake** (usually installed with Visual Studio).

**The Easy Way:**
Simply run `CleanBuild.bat`.
* The script automatically detects your Visual Studio installation.
* It sets the environment to **x86** (crucial, as Gothic 3 is a 32-bit application).
* It creates a `build` folder, compiles the project, and copies the finished DLL to the local `Gothic 3/Scripts` folder for testing.

**Important Technical Notes:**
* **No SDK required:** The project is self-contained. All necessary header definitions are included in `G3Prerequists.h` to minimize dependencies.
* **Architecture:** Gothic 3 is strictly **32-bit (x86)**. A 64-bit build will not work.
* **Runtime:** The plugin links dynamically against the MSVC Runtime.

---

## ⚖️ License

This project is licensed under a **customized MIT License**.

* ✅ **Allowed:** Usage, modification, distribution, forking.
* ❌ **Prohibited:** Commercial use (selling the mod or derivative works).

See `LICENSE.txt` for details.

Copyright (c) 2025 LostSaenna