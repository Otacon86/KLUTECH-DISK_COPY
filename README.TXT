# KLUTECH DISK COPY (`KDSKCPY.EXE`)

**Version:** 0.2612  
**Autor:** Otacon86  
**Lizenz:** MIT-Lizenz (Open Source – frei nutzbar und veränderbar)

`KDSKCPY.EXE` ist ein schnelles, hardwarenahes 16-Bit-Disketten-Backup- und Kopierprogramm für klassische MS-DOS-Systeme im Stil von *VGACOPY*. Komplette Disketten (inklusive Bootsektor) werden über `HIMEM.SYS` in den XMS-Arbeitsspeicher gepuffert, sodass sie ohne erneutes Einlesen beliebig oft auf Zieldisketten kopiert oder als Image-Datei gespeichert werden können.

---

## Funktionen
- **VGACOPY-RAM-Engine (XMS):** Lädt komplette Disketten in einen 2,0 MB großen XMS-Puffer für rasend schnelle Mehrfach-Kopien.
- **Eigenes `.M86`-Format:** 32-Byte-Header (Magic-Bytes `"MK86"`), Disketten-Geometrie, Volume-Label (bis 11 Zeichen) und automatische **CRC32-Prüfsumme** zum Schutz vor beschädigten Archivdateien – inklusive komplettem Bootsektor ab Track 0, Head 0, Sektor 1.
- **Standard-Image-Support (`.IMG` / `.IMA`):** Liest und schreibt unkomprimierte Roh-Images mit automatischer Formaterkennung anhand der Dateigröße (kompatibel zu WinImage, 86Box, PCem und DOSBox).
- **Laufwerksauswahl `A:` und `B:`:** Unterstützt beide Diskettenlaufwerke direkt über das Menü.
- **Hardwarenaher BIOS-Zugriff (`INT 13h`):** Spurweises Lesen/Schreiben mit DMA-64KB-Boundary-sicherem Puffer, automatischem Einzel-Sektor-Fallback, 3x Retry und Verify-Prüfung.
- **VGA-Textmodus-Oberfläche (80x25):** Live-Fortschrittsanzeige (`0%`–`100%`), Spur-Matrix (`R`, `W`, `V`, `!`) sowie Dialogfenster für Dateipfad, Dateiname und Disketten-Label.

---

## Unterstützte Diskettenformate

| Format | Typ | Zylinder | Köpfe | Sektoren/Spur | Größe (Bytes) |
| :--- | :--- | :---: | :---: | :---: | :---: |
| **360 KB** | 5,25" DD | 40 | 2 | 9 | `368.640` |
| **720 KB** | 3,5" DD | 80 | 2 | 9 | `737.280` |
| **1,2 MB** | 5,25" HD | 80 | 2 | 15 | `1.228.800` |
| **1,44 MB** | 3,5" HD | 80 | 2 | 18 | `1.474.560` |
| **1,68 MB (DMF)** | 3,5" Überformat | 80 | 2 | 21 | `1.720.320` |

---

## Systemvoraussetzungen
- **CPU:** Intel 80386 (i386SX / i386DX) oder kompatibel (AMD Am386, 486, Pentium)
- **Arbeitsspeicher:** Mindestens 4 MB RAM (640 KB konventioneller Speicher + min. 2,0 MB freier XMS-Speicher)
- **Betriebssystem:** Ab MS-DOS 6.00 (inkl. MS-DOS 6.20 / 6.22), PC DOS 6.1+ oder FreeDOS
- **Speichermanager:** Aktiver XMS-Treiber in der `CONFIG.SYS` (z. B. `DEVICE=C:\DOS\HIMEM.SYS`)
- **Grafik:** VGA-kompatible Grafikkarte (80x25 Textmodus)
- **Laufwerke:** 3,5" (720 KB / 1,44 MB / 1,68 MB DMF) oder 5,25" (360 KB / 1,2 MB) Diskettenlaufwerk (`A:` oder `B:`)

---

## Kompilieren (Open Watcom V2)
Das Projekt wird mit **Open Watcom V2** (16-Bit DOS Target `-bt=dos`, Large Memory Model `-ml`, i386 `-3`) gebaut:

```bat
SET WATCOM=d:\watcom
build.bat
```
Die fertige ausführbare Datei wird unter `BIN\KDSKCPY.EXE` erzeugt.

---

## Lizenz
Dieses Projekt steht unter der **MIT-Lizenz** (siehe `LICENSE`). Jeder darf den Quellcode frei verwenden, anpassen und weitergeben.
