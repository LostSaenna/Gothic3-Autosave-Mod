# Changelog - Gothic 3 Autosave Plugin

Alle wichtigen Änderungen an der Savegame-Logik und Stabilitätsverbesserungen.

## [1.1.0] - 2025-12-18

### Hinzugefügt
- **Intelligente Dateierkennung:** Neue Funktion `FindQuickSaveFile` implementiert, die automatisch zwischen `.g3sav` (Vanilla), `.g3savcp` (Community Patch) und `.g3savcpx` (Alternative Balancing) unterscheidet.
- **Zeitstempel-Priorisierung:** Das Plugin erkennt nun die *neueste* Datei im Save-Ordner, anstatt starr nach einer Prioritätenliste vorzugehen. Dies verhindert Fehler, wenn Dateileichen verschiedener Installationen im Ordner liegen.
- **Detailliertes Debug-Logging:** Erweiterte Log-Ausgaben in der Konsole für Kopier- und Backup-Vorgänge inklusive Pfadangaben.
- **Sicherheits-Check für .dat-Dateien:** Explizite Prüfung auf Existenz der korrespondierenden `.dat` (bzw. `.g3savcpdat`) Dateien vor dem Kopiervorgang.

### Geändert
- **Backup-Strategie optimiert:** Die `SubclassProc` führt das Backup nun gezielt für das aktuell aktive Save-Set aus, anstatt alle möglichen Erweiterungen blind in einer Schleife zu überschreiben.
- **Robustheit der Zeitmessung:** `g_LastSaveTime` wird nun präzise von der Datei gesetzt, die tatsächlich als "aktiv" erkannt wurde. Dies behebt "Save ignoriert" Warnungen bei parallelen Dateiendungen.
- **Fehlerbehandlung (Filesystem):** `try-catch`-Blöcke um `fs::last_write_time` und `fs::copy` ergänzt, um Abstürze bei Dateizugriffskonflikten mit der Engine zu verhindern.

### Behandelte Probleme (Bugfixes)
- **Fix:** Race-Condition behoben, bei der `g_LastSaveTime` durch eine ältere Datei mit anderer Endung überschrieben wurde.
- **Fix:** Pfad-Logik für `.bak`-Dateien vereinheitlicht, sodass der Restore-Vorgang in `ProcessShadowSave` die Dateien findet, die in `SubclassProc` erstellt wurden.
- **Fix:** Möglicher Freeze beim Tabben durch Entfernung aktiver Engine-Anfragen während des Timer-Loops im Hintergrund-Thread.

## [1.0.0] - Initiales Release
- Grundfunktionalität für Autosaves via F5-Input.
- Slot-Rotation (1 bis MaxSlots).
- Combat-Mode-Erkennung via Game.dll Injection.
- Dokumenten-Ordner Erkennung via Shell API.