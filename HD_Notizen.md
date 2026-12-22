# !!! STAENDIGE REGEL 4 (User, 09.12.): Was an EINER Seite am Foto geklaert/umgesetzt wird (Hover, Status, Halten=Wiederholung, Farben, Rahmen), gilt fuer ALLE Seiten mit aehnlichem Aufbau - sofort mit umsetzen und im Antworttext nennen, auf welche Seiten es angewendet wurde. Nicht nachfragen, ob es dort auch so sein soll. (Ausnahme: das Foto/Handbuch zeigt eindeutig etwas anderes.) !!!

# !!! STAENDIGE REGEL 3 (User, 09.12.): WENN ETWAS UNBEKANNT IST, ZUERST INS HANDBUCH SCHAUEN (S-760-Handbuch, Docs/...; Seitenzahl + Zitat in die Notiz). Erst wenn auch das Handbuch nichts sagt, den User fragen (und Geratenes nach Regel 2 markieren). Nie den User fragen, was im Handbuch steht. !!!

# !!! STAENDIGE REGEL 2 (User, 09.12.): NICHT SCHAETZEN. Was ein Foto/Capture nicht zeigt, wird nicht gebaut, sondern erfragt. Muss etwas ausnahmsweise geraten werden, dann: (1) im Code mit "// GUESS dd.mm.: ..." markieren, (2) in Docs/TODO_Offene_Bedienung.md unter "Geraten - Antwort noetig" eintragen, (3) den User IM ANTWORTTEXT darauf hinweisen und um seine Antwort bitten. Kein Geratenes still lassen. (Suche im Code: grep "GUESS".) !!!

# !!! STAENDIGE REGEL (User, 09.12., mehrfach gesagt): Bei JEDEM Vergleich mit Foto/Capture ZUERST und IMMER auch die FARBEN vergleichen (Palettenfarbe jedes Elements: Hintergrund, Text, Balken, Rahmen, Hover-Zustand, Statuszeile) - nicht nur Geometrie/Text. Capture-Grau = Weiss (siehe Regel "Grau existiert nicht"). Farben, die der User nennt, gelten wortwoertlich: Gelb #e6f343, Gruen #78ff49, Blau und Cyan unveraendert (Palette). Das Ergebnis des Farbvergleichs im Antworttext kurz nennen. !!!

# HD-Menü – Stand 2026-11-05 (Notizen für morgen)

Material in /home/claude/HD_Material: CD5_manual.pdf (gescannt, Seitenzahl = PDF-Seite; HD-relevant S. 18-26, 28-33, 38-41, 45-48),
S550HD5.OUT (HD5-IF System Ver 1.03, 720KB-Image, Seiten-Tabelle ab 0x5480 / 0xfd00, Meldungen 0x9cf0-0x9fd0),
hdchk.cpp (Test-Tool für HdImage). HD-Image des Users: /tmp/hdz/HD1_512.img (aus HD1_512_img.zip; ggf. neu entpacken): 63/64 Slots lesbar, H11 hat keine Patch-Daten.

## Offen (Reihenfolge)
1. Setup-Seite (Disk-Menü "Setup" öffnet bisher fälschlich FUNC "Initialize"). Zeilen: S/Load I<-Area [H11-H88,Off], S/Load II<-Area, S/Load(P.CHG) ch [1-16,Off], S/Controller [Off,Mouse,RC-100], 2 Leerzeilen, *HD Capacity, [ID= ].
   Befehle (HD5-IF 1.03): HD Connection, HD Format, HD Backup SYS (CD-5-Handbuch: "HD Save SYS"), FD Save SYS, HD Park Heads, HD Restart. Format-Auswahl 20M/40M/60M/80M = Area 16/32/48/64.
   SCSI-Check-Anzeige: "*** IF - HD Connection Check ***", Interface/Harddisk (CD-5: "* SCSI Device Connection Check *", I/F check OK, ID=0..6 CD-5/Hard Disk/N.C.). User-Fotos der Setup-Seite fehlen noch.
2. HD Save Seite (bisher falsch = Disketten-Liste): Felder I<-HD Area, II<-HD Area, Select Chain, Wave Verify; Befehle HD Save Chain/Set I/Set II/Block I/Block II/Func I/MIDI I; Meldungen Now Verify / Verify Error. HdImage kann nur lesen -> saveBlock + Image schreiben nötig.
3. HD Load: Load Chain / Load Func / Load MIDI / HD INDEX fehlen ("not available yet").
4. HD Load P/T: Tones in Block der Ziel-Patchnummer (bisher immer Block I); Used Tone Only in HD-Version ignoriert; T.List-Anzeige (Org/Sub/---, ***/---) fehlt; Memory-Full-Liste der nicht geladenen Tones; Load Tone: Cannot Execute bei keinem Platz, bei wenig Platz teilweise laden.
5. Meldungen: HD Formatting, HD Initializing, HD Saving System, HD No System, HD Connection OK/Error, HD Unformatted, HD Util. ver. Error, HD Heads Parking, Working/Complete/Can't Execute/Now Loading/Now Saving, Memory Full.
Frage an User: läuft auf seinem Gerät HD5-IF 1.03 oder CD-5-System? (bei Konflikt zählt sein Gerät/Fotos)
Wave Loop: fertig, im Zip S5Sampler_stand.zip.

## 2026-11-07: Options > "Hard disk images (SCSI) ..." gebaut
- App: hdDev[7] (ID 0-6), cdId, hdActiveId (höchste ID bootet), hdAttach/hdDetach/hdActivate/setCdId, readPath/hdConfigChanged.
- Platform/HdOptions.{h,cpp}: Dialog + Settings-Datei (~/Library/Application Support/S5Sampler.hd.settings). ScreenEditor legt im Standalone einen "Options"-Knopf über den JUCE-Knopf (Menü: Hard disk images / Audio-MIDI-State).
- ID 7 = S-550 (fest, laut CD-5-Handbuch S.19), CD-5 bekommt eine ID 0-6 (User meinte ursprünglich: CD auf ID 7 -> mit User klären).
- VST3: kein Options-Knopf; Zugang später über Setup-Seite (SCSI Check).
- Nicht auf dem Mac getestet (nur Syntax-Check gegen JUCE-Header + ui_test).

## 2026-11-07 (2): Setup-Seite + HD-Load-Fotos eingebaut
- Gerät des Users: "S-550 CD-5 SYS V.1.00 22 Nov/88" -> CD-5-System (Frage geklärt, Namen "HD Save SYS" usw.).
- Neue Seite "DiskSetup" (Disk-Menü "Setup"): S/Load I/II<-Area, S/Load(P.CHG) ch, S/Controller (Off/MU1/RC-100), Hard Disk ID, CD-5 ID (an Options-Geräte gekoppelt), *HD Capacity, Systemzeile. COM: SCSI Check (Layout geschätzt), HD Format/Save SYS/FD Save SYS/Park Heads "not available yet", HD Restart = Image neu lesen.
- HD Load: Werte-Spalte 20.6875, Blockname 24.6875, Pfeil-Glyph, SUB-Menü "HD Area 1/2", COM-Menü "HD Load Chain/SetI/SetII/BlockI/BlockII/FuncI/MIDII" (Chain/Func/MIDI noch "not available yet"), Raster wie am Gerät (H1-H4 / H5-H8, Blocknamen, rote Cursorleiste, Kopf "HD Area 1  H11 > H12").
- Offen: HD Save-Seite, Load Chain/Func/MIDI, Fotos der COM-Menüs von Setup, Meldungen.
- 2026-11-07 (3): COM der Setup-Seite nach Fotos: Working (COM bleibt offen, ---- ----), SCSI-Check-Box mit ID 6-4 links, 3-0 rechts (CD-5/Hard Disk/N.C.), danach Complete.
- 2026-11-07 (4): HD Save-Seite (HdSave, hdAreaPage(save)), HdImage::saveBlock + App::hdSaveSlot + writeRange (schreibt direkt in die Image-Datei), Load Chain, COM-Auswahl startet auf Eintrag 1, Disk-Menü-Marken S S S S H C. Offen: Save/Load Func + MIDI, Chain-Kette über Disks, Verify ist nur Meldung.
- 2026-11-07 (5): HD Load/Save wie IMG: COM bleibt offen, ---- ----, Now Loading/Now Saving/Now Verify (Zähler 64>0), weisse Box, blinkender Pfeil, 5 s simuliert, Arbeit (Laden/Schreiben in Datei) erst am Ende; danach Complete.
- 2026-11-07 (6): gemeinsames Fortschrittsfenster drawXfer fuer IMG/FD/HD Load+Save (Popup x336 Zeile 4, Infobox buendig oben, Pfeil mittig zur Schrift).
- 2026-11-07 (7): Create Hard disk Image (Options-Menue + Dialog; HdImage::makeBlank 20/40/60/80 MB, Areas ab Sektor 5368, ohne Systembereich), leere Areas = valid=false, Save zeigt Label in der Infobox, Verzeichnis-Kurztext (e+0x18) = Blocklabel, Areas-Zaehler = formatierte Areas.

## (8) S-550 SysEx (vorbereitet)
- Source/Midi/SysEx.h/.cpp: Roland F0 41 DEV 1E, RQ1/DT1 + WSD/DAT/ACK/EOD, Adressen (Patch 0x0000+n*512, Func 0x4000, MIDI 0x8000, Tone 0xC000+n*256 x64, Wave A 0x200000 / B 0x280000, Segment 24576 Byte), Nibble-Kodierung, 12-Bit-Wellen.
- Platform/MidiLink: JUCE-Ports + Hintergrund-Thread. Noch KEINE UI, nicht an echter Hardware getestet. Tests/sysex_test.cpp (Fake-S-550).
- Offen: UI-Seite (Ports, Device-ID, Exclusive), Live-Panel-Bedienung, Hardware-Test (Annahmen: Disk-Record = Parameter-Reihenfolge 1:1; Block II = Tone 33-64/Patch 17-32).
(9) UI: Options > "S-550 MIDI link (SysEx) ..." (Platform/MidiLinkUi.*) und Disk-Setup COM "S-550 MIDI Link". Ports, Device-ID, One way/Handshake, Block I/II, Send/Receive, Abort, Live out/in (30 Hz Diff gegen Snapshot, 6 Msg/Tick, >400 Aenderungen = Set geladen, nicht senden). Nicht live: Function/MIDI-Parameter (setFuncParam/setMidiParam vorhanden).
(10) Handshake-Fix: Retry, RQD statt RQ1 im Handshake (Fallback beidseitig), Log (Copy log), Merge-Option.
(11) Log-Auswertung: S-550 sendet DAT je 128 Byte + EOD; naechste Anfrage vor EOD -> RJC. Fix: auf EOD warten, Inaktivitaets-Timeout (Wave 24576 B ~10 s), Handshake-Senden in 128-Byte-DAT.
(12) Function/MIDI-Parameter live (App::mpar/fpar, Seiten Master/Message/ProgNo), MIDI-Thru + Mute + Panic, Options: Display 1x/2x. Offen/zu pruefen: PC-Nummern-Adresse (Handbuch widerspruechlich: 01 46 vs 02 06; gewaehlt 01 46 = Index 99).
(13) Play-Seite: Part-Tabelle (Function-Block idx 0x10 VoiceMode, 0x11 RX-CH, 0x19 Patch, 0x2B Level) live per DT1 + Program Change (Nummer aus mpar 99+Patch). kFuncSize=1024.
(14) Disk-Menue: MIDI Load / MIDI Save (S-550 als Laufwerk, Seiten MidiLoad/MidiSave, App::midiXfer), Load Wave (wav/aiff/mp3 -> Tone, Data/WaveImport, 30/15 kHz, 12 Bit, First-fit im Bank). Wave-Banks: A,B = Block I, C,D = Block II (Adresse 0x200000 + bank*0x80000). MP3 per JUCE_USE_MP3AUDIOFORMAT=1.

(15) REGELN: Jede Load/Save-Seite öffnet das COM-Fenster sofort beim Betreten (UiState::render, Liste ids; DiskSetup/UTIL ausgenommen).
Römisch I/II in allen Befehlstexten explizit (\002 = I, \001 = II). Ladepfeil 4 px höher (raw wird mit setShift mitverschoben).
Load Wave: belegter Tone-Platz zeigt Namen neben der ID, leere nur die ID.
(16) Load Wave im Layout von FD Load T: File (Quelle, Finder öffnet beim Betreten) / Int T# (Ziel: belegt = Name+Info, leer = nur Nummer) / Wave Bank / Rate / Normalize; COM = roter Balken, Klick/EXE importiert; SUB = andere Datei. LivePage::onEnter.
(17) Load Wave: nach der Dateiwahl bleibt COM zu (Ziel wählen, dann COM -> Load Wave). REGEL Overlays: ein Menü/Balken verdeckt darunterliegenden Text komplett, nichts schaut daneben heraus (Quellzeile wird bei offenem Balken nicht gezeichnet).
(18) Load Wave: Dateiname ohne Endung in der Namensspalte (8 Zeichen), Länge rechtsbündig unter/über der Wave-Info; nach Klick 1 s "Now Loading" mit Zähler 64->0, dann Complete.
(19) IMG Load Tone: wie Load Wave - Finder beim Betreten, COM bleibt zu bis Ziel gewählt, Klick -> 1 s Now Loading (FD bleibt unverändert).
(20) FD/IMG Load T: SUB-Menü IMG/Internal (FD: Disk/Internal) -> Sel -> große Tone-Ansicht (Quelle 32 Disk-Tones, Ziel 64 Speicher), Klick wählt, Sel übernimmt. IMG Load P/T: 1 s Now Loading, COM nicht automatisch. Overlap: Quell-/Zielzeile bei offenem SUB-Menü nicht gezeichnet.
(21) Große Tone-Ansicht: SUB öffnet sie sofort mit Pull-down darüber (wie Foto); Name ohne Tone (nur Patch geschrieben) = ROT (N/T = Name/Tone); tightPopup wischt angeschnittene Texte komplett (eraseCut).
(22) Tone-Liste (Handbuch S.37-38): Original-Name weiss, Sub-Tone rot, gelöscht leer; [N/T] mouse-over rot, Klick schaltet auf Wave-Daten (A-0.8, A-0.8x2, Sub 11 rot, Sub -- rot). Gilt in FD/IMG Load T und allen Tone-Map-Seiten (addToneMap).
(23) Loop-/Truncate-Graph: keine erfundene Demo-Welle mehr; ohne echte Wave (leerer Tone / keine Disk) wird keine Welle gezeichnet (Regel: jede gezeigte Welle ist abspielbar).
(24) VST3: schmale Leiste (24 px) unter dem Screen mit Options-Button (gleiches Menü, ohne Audio/MIDI-Eintrag); MIDI-Ports öffnen automatisch beim Start, wenn sie beim letzten Beenden offen waren (Checkbox im Dialog, .midi.settings: auto/wasOpen).
(25) IMG-Seiten: alle IMG-Ladevorgänge/Saves 1 s; FD/IMG Load P: SUB -> große Patch-Ansicht (2 Spalten, 16 pro Block). IMG Load/Save/Backup öffnen COM sofort (kein Ziel zu wählen), IMG Load P/T erst nach Zielwahl.
(26) IMG Save/Backup: beim Betreten zuerst der Finder-Speicherdialog (Ort+Name, FileService::chooseSave/writeChosen), danach COM-Fenster; Datei wird nach dem Job in die gewählte Datei geschrieben; Save Chain fragt für Block II erneut ("Change Next Disk").

## Tag 2
- Wave Loop: MENU öffnet jetzt die UTIL-Liste (Seite fehlte in PageImages → Modus PLAY).
- Trig.Play und Convert aus dem UTIL-Menü entfernt.
- CD-Einträge (CD Load / Load P / Load T / Player): im Handbuch nicht vorhanden (nur "UTL. Backup"); noch nicht umgesetzt.
- CD Load / Load P / Load T / Player aus dem UTIL-Menü gestrichen (CD-5-Hardware; durch HD/IMG abgedeckt). Übrig: SYS.Backup.
- UTIL-SYS.Backup nach Fotos + CD-5/S-550-Handbuch gebaut (Seite SysBackup): S/Load I/II, P.CHG, S/Controller (gleiche Werte wie DiskSetup), Warnung, COM "SYS.Backup": Now Loading, Change disk, Formatting, Now Saving, Complete. Nur Ablauf simuliert, schreibt nichts und löscht den Speicher nicht.
- SYS.Backup erweitert: COM = SYS.Backup (FD lesen, Change disk/EXE, auf FD schreiben), SYS Load FD, SYS Load IMG (Finder, .OUT/.IMG 720K), SYS Save FD, SYS Save IMG (Finder), HD Save SYS (noch nicht: HD-Systembereich-Format unbekannt, CD-5-System auf deiner HD liegt anders als die HD5-IF-.OUT). System wird roh (737280 Byte) gehalten, Systemzeile erscheint in Zeile 10.
- HD Save SYS (Setup + SYS.Backup) gebaut: Finder fragt nach einem HD-Image, das schon das System enthält; kopiert Systemverzeichnis (Sektor 1) + Sektoren 256-5367 in das aktive HD-Image (App::hdSaveSys). Grund: HD-Systembereich ist kein Disketten-Abbild (4x1280-Sektor-Blöcke, ab ~Sektor 943 nicht aus FD ableitbar). Unterlagen: CD5.OUT des Users war durch Textmodus-Übertragung um 1059 0x0A-Bytes zu groß (repariert in /tmp/sysd, nicht im Projekt).
- HD Load SYS / HD Save SYS neu: SYS.Backup COM hat "HD Load SYS" (Liste der verlinkten HD-Images, liest Systemverzeichnis + Sektoren 256-5367 in den Speicher App::hdSysMem, Systemzeile erscheint) und "HD Save SYS" (schreibt den Speicher ins aktive HD-Image). Setup-"HD Save SYS" nutzt denselben Speicher. FD/IMG-System und HD-System sind getrennte Speicher.
- SYS.Backup: Einträge SYS Load/Save HD; SYS Save HD fragt das Ziel-HD-Image ab (App::hdSaveSys(id)); Listen ohne weisse Linie unter dem Balken, Breite angepasst (x325, max 18 Zellen); Warntext zentriert.
- SYS.Backup-Einzelbefehl (FD->FD) entfernt; COM: SYS Load FD/IMG/HD, SYS Save FD/IMG/HD.
- Wave Draw gebaut (Handbuch S.59-62): Belt (ganze Laenge, weisses Quadrat = Window Adrs, Klick/Ziehen setzt), 228 Adressen x 2 px, linke Maustaste zeichnet (rot, Linie zwischen Mauspositionen aufgefuellt), Randzonen scrollen 114, rechte Taste oberhalb/unterhalb der Mitte rollt (Zoom 2-7), Cursor Adrs/Data folgen der Maus und sind editierbar, COM: COPY / CLR WINDOW / CLR ALL. App::waveRev -> Engine laedt Wave neu. Nicht umgesetzt: Window Loop (Feld ohne Wirkung), Fotos vom Geraet fehlen (Geometrie nach Handbuch).
- Wave Draw nach Geraetefoto: Tone-Name + Bank-Zeit (B-0.8), Wave Length + Wert, Tasten Draw / Roll D|U (Maus ueber Wave), Cursor Adrs/Data cyan (Maus in Wave), Data-Label rechtsbuendig, Zeilen 11/12, cyan Linien bei Window, +114, +228, Gürtel-Marken Start/Loop/End (vermutet) + Window-Quadrat.

## Wave Draw – Window Loop + Zeitleiste
- Window Loop On: Start=0, Loop-Punkt=Window Adrs, End=Window Adrs+228, Vorwärts-Loop (Handbuch S.62). Off, Source-Wechsel oder Seite verlassen stellt die Original-Punkte wieder her.
- Cursor Adrs / Data (cyan) folgen der Maus auch auf der Zeitleiste (Adresse über die ganze Wave).
- Unbestätigt: Bedeutung der Zeitleisten-Marken (Start/Loop/End), Zoom-Faktoren.
- Fotos Wave Draw (Tag 2, Nachtrag): Zeile unter den Buttons zeigt nur den roten Titel, kein "Loaded..." (jetzt beim Betreten geleert). Cyan-Linien (Window, +114, +228) sitzen symmetrisch im Rahmen (~4 % Rand links/rechts). Zeitleiste geht über die ganze Rahmenbreite; Cursor Adrs auf der Wave = Window Adrs + Position zwischen den Linien. Links/rechts außerhalb der Linien (Scroll-Zone) zeigt das Gerät Window Adrs bzw. +229. Cursor-Felder bleiben bei offenem COM stehen, leer wenn die Maus nicht auf Wave/Zeitleiste ist (SUB offen).
- Wave Draw Cursor-Abgleich mit Fotos: Cursor Adrs = Window Adrs + (x - Linie0)/Pixel pro Adresse (Foto: 10496+21 ≈ 10515, 20992+90 ≈ 21083 ✓). Scroll-Zonen links/rechts der cyanen Linien (Buttons "Adrs"/"exit"): links = Window Adrs (10496), rechts = Window Adrs + 229 (10725). Data = Wavewert an dieser Adresse.
- Fix: SUB blieb nach dem Source-Wahlfenster rot/aktiv (popupButtons/subRed wurden nicht zurückgesetzt) → Malen war gesperrt. Betrifft alle Seiten mit Tone-Map-Auswahl; jetzt beim Schließen zurückgesetzt.
- Wave Draw gegen Owner's Manual S.59-62 geprüft: Source nur Original-Tones, Belt (weißes Quadrat = Window Adrs), Klick auf Belt/Randpfeile ±114, INC/DEC 114er-Schritte, Zoom 1-7 (Roll mit rechter Taste oben/unten, bei Zoom 1 nicht), gemalte Wave rot, Window Loop (Start 0, Loop = Window, End = Window+228; Off/Seitenwechsel stellt zurück), COM: Copy / CLR Window / CLR All. Marken auf der Zeitleiste: Start/End hoch, Loop kurz (nach Foto).
- HD Load P/T: SUB > "HD #" / "Internal" öffnet jetzt die große Ansicht (wie bei FD/IMG Load und den UTIL-Seiten): Quelle = Block der gewählten HD Area, Ziel = Speicher; Klick wählt, Sel übernimmt und fragt die nächste Zeile, exit schließt. [N/T]-Umschaltung bei Tones.
- HD Load / HD Save (Areas): COM öffnet sich beim Betreten nicht mehr (erst SUB > HD Area 1/2). In der großen Raster-Ansicht folgt der rote Cursor nicht mehr der Maus; nur ein Klick setzt den Platz (rot bleibt stehen, Anzeige oben + Wert), Sel übernimmt.

## Stand Ende Tag 2 / Morgen weiter
- Offen: HD Load/Save (Areas) prüfen, HD Load P/T Rest, HD Park Heads/Format, echtes Wave Verify, PC-Nummer-Adresse am Gerät prüfen, README, Zoom-Faktoren und Zeitleisten-Marken (Wave Draw) mit Gerät abgleichen.

## Tag 3
- HD Load/Save Chain: die Anzeige (Label, H-Nummer, cyan Pfeil + I/II) wechselt auf halber Strecke von Area I auf Area II; mit Wave Verify: Saving I, Saving II, Verify I, Verify II.
- HD Load P/T: die große Ansicht öffnet erst, wenn der Eintrag im SUB-Menü geklickt wird (kein Vorschau-Aufklappen beim Überfahren).
- HD Park Heads entfernt (DISK-Setup COM: SCSI Check, HD Format, HD Save SYS, FD Save SYS, HD Restart, S-550 MIDI Link).
- Echtes Wave Verify (HD Save, Wave Verify On): nach dem Schreiben wird die Image-Datei neu gelesen und die Wave-Daten aller Original-Tones des Blocks verglichen; Abweichung → "Verify Error".
- HD Load P/T: COM öffnet beim Betreten nicht mehr von selbst. Große Ansicht für Patches (Foto): eine Spalte je Block (I11-I28 links, II11-II28 rechts), Id gelb links vom Namen, roter Balken nur auf dem Namen; Kopfzeile "Internal / HD #" + Auswahl. FD Load P hat noch das alte Zwei-Spalten-Layout (ungeprüft).
- DISK-Setup COM: "HD Format" entfernt (könnte eine Partition löschen); neue Partitionen/Images kommen aus dem Options-Menü. COM jetzt: SCSI Check, HD Save SYS, FD Save SYS, HD Restart, S-550 MIDI Link.
- DISK-Setup COM: auch "HD Restart" entfernt (SCSI Check, HD Save SYS, FD Save SYS, S-550 MIDI Link).
- MIDI-Message / MIDI-Prog # nach Geräte-Fotos: Spalten rechtsbündig mit 62 px Abstand, Spaltenköpfe "A-*" gelb, Zeilen RX-CH/P.Chg/Bend/B.Rng/Mod/Hold/A.T/Vol, SUB-Taste leer, rechts neben Exclusive/Device ID "HD Load Set (P.Chg)" + "CH Off/n" (= S/Load(P.CHG) aus DISK-Setup); Prog #: Zeilen I1/I2/II1/II2 im Abstand von 3 Zeilen, Kopfzahlen gelb. Defaults (A.T/Vol Off, RX 3,10,1,2,5..8) stammen aus dem Handbuchbild, das Foto zeigt andere Gerätewerte.
- Offen (MIDI): Func/MIDI-Daten auf Disk/IMG/HD laden+speichern (Ablage der MIDI-Daten im Disk-Image noch nicht bekannt; Function-Daten vermutlich ab 0x10c00).
- Disk-seitiges Load/Save MIDI gestrichen: Einträge "MIDI" entfernt in DISK-Load/Save, FD/IMG Load + Save, HD Load + Save (Func bleibt, noch ohne Funktion). Die SysEx-Seiten DISK-MIDI Load/Save (S-550 als Laufwerk) bleiben unverändert.
- REGEL (neu): SUB / COM ohne Funktion bleiben weiß und leer (LivePage::frameNames: kein subHook/comHook → " "); die Maus darüber zeigt eine rote Linie, und die rechten Tasten zeigen "Sel" / "----" (Fotos MIDI-Monitor). Ausnahmen mit Beschriftung ohne Funktion: showSub/showCom (MIDI-Message und Prog # haben ein beschriftetes COM, Funktion unbekannt). Gilt für alle LivePages; Patch/Play-Seiten (nicht LivePage) unverändert.

## Patch-Seite: SUB / COM (Tag 3, nach Fotos)
- SUB: Pulldown "E.Source" / "C.Source" (x 240, Zeile 4). Sel übernimmt, Kopfzeile zeigt "E.Source"/"C.Source" + Patch-ID (gelb, anklickbar, Dec/Inc ändert: E = bearbeiteter Patch, C = Quellpatch).
- COM: Copy All / Copy Page / Init All / Init Page / Swap All / Swap Page PRM (x 336, Zeile 4), Buttons EXE/exit. Rechtsklick schließt.
- Copy/Swap brauchen C.Source (sonst nichts). All = alle 256 Bytes, Page = Name + bekannte Bytes (Key Mode, Unison Detune, V-Sw Thresh., P.Bend Range, Oct.Shift, Level).
- Init (Handbuch S.114): Key Mode Normal, Key Assign Rotary, Unison Detune 0, V-Sw Thresh. 64, V-Mix 0, P.Bend 2, A.T Assign P.Mod, A.T Sense 0, Oct.Shift 0, Output Out1, Level 127, Name leer. Init All = Init Page (restliche Bytes unbekannt, bleiben).
- UNSICHER: ob "Page" den Namen einschließt; Popup-x-Position; Key Assign/V-Mix/A.T/Output sind noch nicht im Block gespeichert (nur Anzeige). Split und Patch Map: SUB/COM noch offen (Handbuch S.105-108: Split nur Copy/Init/Swap Page).

## Split-Seite neu nach Foto (Tag 3)
- Info-Modus: Zeilen Type Select, 1st Tone, 2nd Tone, Key Mode (Reihenfolge wie Foto), Zeile 8 Köpfe I1-I4 (bei Block II II1-II4), Zeilen 9-16 Tonliste (4 Spalten x 8, Nummern 1-8 gelb). Weiß = vom Patch benutzt (1st-Map, 2nd-Map nur bei V-Sw/X-Fade/V-Mix), Schwarz = vorhanden aber unbenutzt, leer = leere Tones.
- Set-Modus unverändert (Type Select, Key Mode, Set Sw, 1st, 2nd, Oct.Shift + Information-Zeilen), keine Liste (kein Platz).
- UNSICHER: Foto zeigt bei Type Select rechts "1st" statt "Info" - wir zeigen weiter Info/Set; Oct.Shift/Set Sw nur im Set-Modus erreichbar; Spaltenpositionen aus Foto geschätzt; SUB/COM auf Split noch ohne Funktion.

## Split-Seite, 2. Fassung (Tag 3, nach 5 Fotos)
- Kein Info/Set mehr: Type Select = 1st&2nd / 1st / 2nd / Off (Off = nur anzeigen, sonst schreibt ein Tastendruck den gewählten Tone in die Map). Start: Off (Sicherheit, kein versehentliches Überschreiben).
- Zeilen: 4 Type Select, 5 1st Tone, 6 2nd Tone, 7 Key Mode, 8 Oct.Shift (auf Wunsch behalten), Liste: Kopf Zeile 9, Tones Zeilen 10-17. Information-Zeilen entfallen.
- SUB/COM wie Patch-Seite: E.Source/C.Source, Copy/Init/Swap Page PRM (Page = Key Mode, 1st-/2nd-Map, Oct.Shift; Init = Normal, Tone I11, Oct 0 nach Handbuch S.114). Header "E.Source I11".
- UNSICHER: rosa Rauten neben D50PB/BELL1 im Foto (nur bei offenem SUB) nicht umgesetzt; Popup-x geschätzt; ob Oct.Shift zur Seite zählt.

## Split: Type Select mit Info (Tag 3)
- Type Select = Info / 1st&2nd / 1st / 2nd / Off, Start: Info. Info und Off schreiben nichts; nur in Info erscheinen violette Pfeile (neue Palettenfarbe Violet 0xe64be6, nach Foto geschätzt) vor jedem Tone, der für eine gerade gehaltene Taste klingt (2nd-Map nur bei V-Sw/X-Fade/V-Mix).
- UNSICHER: Pfeilform (vorhandener Pfeil-Glyph), Farbwert, ob Pfeile auch bei den anderen Werten erscheinen.

- Header 'E.Source I11' (Zeile 2, Tone-Seiten + Split) ohne Seiten-Shift gezeichnet: liegt nun über dem blauen Feld, nicht mehr darauf.
- Kopfzeile E.Source/C.Source linksbündig zur MODE-Box (Spalte 3.5) auf Tone-, Split- und Patch-Seiten.

- README: bewusst erst GANZ AM ENDE neu schreiben (Entscheidung des Users), bis dahin nicht anfassen.

## Einzelausgänge / Output Assign (Tag 3)
- Bytes (aus MIDI-Tabelle + Disks abgeleitet): Tone Output Assign = Tone-Byte 8 (Tone.f1, 0-7 = Out 1-8; CLUB_EP: 6 Bass-Tones = 1). Patch Output Assign = Patch-Byte 243 (0-7 = Out 1-8, 8 = Tone; CLUB_EP "E.Piano/Bs", "8161/Bass" = 8).
- UI: Patch-Seite (Out1..Out8, Tone), Patch Map (1-8, Tone), Tone Edit (1-8) an die Bytes gebunden; Patch-COM Init/Copy/Swap Page nehmen Byte 243 mit (Init = Out1). Tone Map-Seite bleibt lokal (Platzhalter).
- Engine: Voice.out; render(l, r, n, outL[8], outR[8]); Ausgang aktiv -> Stimme nur dort; nicht aktiv (null) -> läuft im Haupt-Mix. Test in Tests/engine_test.cpp.
- Plugin: 8 zusätzliche Stereo-Ausgangsbusse "Out 1".."Out 8", standardmäßig aus (Host schaltet sie ein). NICHT gebaut/getestet (JUCE nur auf dem Mac).
- Offen: bei "Tone" sinkt laut Handbuch die max. Stimmenzahl (nicht nachgebildet); Floppy-Klick läuft nur im Mix; Mono-Variante der Ausgänge nicht vorgesehen.

## Knackser/Aussetzer im Cubase-Test (48 kHz) - Fixes ohne Messung am Mac
- Engine::setVoiceMode baute die Gruppen alle 25 ms neu (groupOf kurz auf -1 -> in dem Moment konnte eine Note keine Stimme bekommen). Jetzt nur bei Änderung, über Temp-Array.
- Snapshot (Tones/Patches) wurde 40x/s neu gebaut; jetzt nur bei Hash-Änderung (paramHash); alte Snapshots werden auf dem Message-Thread freigegeben (retired[]), nicht im Audio-Thread.
- Nicht behoben/vermutet: Voice-Stealing ohne Ausblendung, harter Notenstart, Imaging durch lineare Interpolation 30 kHz -> 48 kHz; Default-Voice-Mode V11 = Part A nur 8 Stimmen.
- Version: Source/Version.h (S5_BUILD) im Options-Menü (erste Zeile) und links im Streifen unter dem Bildschirm; vor jedem Zip aktualisieren. s5update.sh kopiert das Plugin jetzt immer frisch.
- Diagnose gegen Stottern: Streifen zeigt CPU-Last (Mittel/Spitze), Blöcke >50 %, geklaute und verworfene Noten (Options > Zähler zurücksetzen).

## Stand Ende Tag 3 (09.11.2026)
- Kratz-/Stotteraussetzer in Cubase kamen von Cubase selbst (Peak im Projekt), nicht vom Plugin. Messzeile im Streifen (CPU, geklaut, verworfen) bleibt vorerst; kann später entfernt werden.
- User testet weiter in Cubase (Einzelausgänge, Disk laden, Projekt speichern/öffnen) und meldet sich am 10.11.
- Offen: PC-Nummern-Adresse (später), Wave Draw Zoom/Gürtel am Gerät, README ganz am Ende, Voice-Steal-Ausblendung, Split/Patch weitere Fotos nach Bedarf, Tone Map Output Assign lokal.
- Workflow: Zip ~/Downloads -> ~/Projekte/s5update.sh (baut, signiert, kopiert), Cubase neu starten; Version im Streifen unter dem Bildschirm / Options-Menü prüfen.

## Tag 4 (10.11.2026)
- Load Wave: zu lange Samples werden auf die Bankgroesse gekuerzt (Meldung "Cut to bank size"), kein Fehler mehr.
- Disk Label: Seite neu nach Foto: Titel "DISK-Set Label", 2 Bloecke je 5 Zeilen x 12 Zeichen (=60 Buchstaben laut Handbuch S.132), Zeichentabelle rechts, Tasten rechts "Char."/"----" beim Editieren. Markieren wie Textverarbeitung: Maus ziehen, Shift+Klick, Shift+Pfeile, Pos1/Ende, Strg/Cmd+A/C/X/V (System-Zwischenablage), Entf/Backspace loescht Auswahl (Rest der Zeile rueckt nach links), Enter = naechste Zeile, Esc = Ende. Zeichentabelle ersetzt Auswahl. Backup-Fenster zeigt 5 Zeilen. Unsicher: Funktion der Tasten "Char."/"----" am Geraet (hier: wie Dec/Inc).
- HD Save: Set speichert inkl. Play/FUNC/MIDI-Parametern (Sektor 8), Block nur Sounddaten (Parameter der Area bleiben, nur Label wird geschrieben). Befehlsliste um "MIDI I" ergaenzt (7 Befehle wie im Handbuch S.33). Func/MIDI speichern/laden weiter "not available" (Ablage im Sektor unbekannt).
- 8 Key Disp: Teile mit CH OFF lasen Tastendaten mit Index -1 -> Zufallsmarkierungen; behoben.
- HD Save (Fotos 10.11.): Fenster "Now Saving"/"Now Verify" zeigt das Disk-Label als 5 Zeilen (z.B. "BEST OF JX10" ... "J.HOFMANN"); jetzt aus Set Label (Block I = Zeilen 1-5, II = 6-10), sonst Block-Label in Zeile 1. Befehlsliste mit 7 Eintraegen stimmt mit den Fotos.
- Set Label: Zeichentabelle eine Spalte nach links (x 448..608, Foto 447..609), klebt nicht mehr am rechten Rand.
- Set Label startet leer (kein Roland-Standardtext mehr).
- Sampling-Eingang: eigener Bus "Sidechain" (Stereo, aus bis der Host ihn einschaltet) zusaetzlich zum "Audio In"; Aufnahme/Scope nehmen den Sidechain (Mono-Mix L+R), sonst Audio In. In Cubase: Plugin-Fenster -> Sidechain aktivieren (Taste im Plugin-Kopf) und im Sidechain-Eingang eine Spur / einen Kanal waehlen (Spur: Sends "Sidechain"-Ziel, oder bei der Spur Send -> S5 Sampler). Ungetestet (kein JUCE hier).
- Wave Scope nach Foto: roter Balken/EXE startet den Eingang (Statuszeile 'Start', Tasten 'Stop' / '----'), Kurve und Mittelmarke in Cyan. Stop beendet, exit verlaesst.
- Leiste unter dem Bildschirm (nur im Plugin): REC LEVEL (Sidechain-/Eingangs-Pegel fuer Aufnahme und Scope, 0-127, 100 = 1.0) und VOLUME (Master auf Haupt- und Einzelausgaenge, mit Rampe), CPU nur "CPU x%"; Details + Version im Options-Menue. Ausgerichtet an linker/rechter Kante des blauen Bildschirms (x 16 / 624). Doppelklick = 100. Beide Werte werden im Projekt gespeichert. Ungetestet (kein JUCE hier). Standalone hat keine Leiste, also keine Regler.
- Naechster Schritt: .dmg mit VST3 + AU (AU-Format in CMake ergaenzen, Skript make_dmg.sh auf dem Mac).
- DMG-Installer: CMake baut auf macOS zusaetzlich AU (MusicDevice); Tools/make_dmg.sh baut Universal (arm64+x86_64), signiert ad hoc, erzeugt .pkg (VST3 -> /Library/Audio/Plug-Ins/VST3, AU -> .../Components, einzeln waehlbar) und packt ein .dmg auf den Schreibtisch. Nicht notarisiert (Rechtsklick > Oeffnen). Ungetestet (kein macOS hier).
- make_dmg.sh: ohne -G Xcode (Compiler wurde sonst nicht gefunden), Standard-Generator wie beim normalen Build.
- README neu (Englisch, kompakt).
- README: Hinweis experimentell / mit Claude erstellt / Nutzung auf eigene Gefahr.
- Veroeffentlichung: .gitignore (build, ppm, Web/disks, *.img/hfe), README-Abschnitt License (AGPL-3.0, JUCE), LICENSE-Datei muss auf GitHub per Vorlage angelegt werden (Sandbox kann den Text nicht laden). Web/disks/*.IMG sind fremde Sound-Disks: nicht veroeffentlichen!

## Tag 5 (28.11.2026) – Stimmenklau ohne Knacken
- Wird eine klingende Stimme übernommen, läuft eine Kopie davon als "Ghost" (8 Plätze) in ca. 4 ms auf 0 aus; die neue Note startet sofort. Vorher harter Schnitt = Klick.
- Test: Sprung nach Steal 0.073 (vorher) -> 0.025 (jetzt), Normalwert 0.014.
- Unsicher: echtes S-550-Verhalten beim Stimmenklau (Original schneidet vermutlich auch kurz ab).

## Tag 5 (28.11.2026) – S-760-System (Grundgerüst)
- Quelle: Handbuch (S-760 OM, Ver.2-Hinweise), GitHub Sound-Research/Roland-S-760 (OP-760-1: digitales RGB, 640x200, ~15,7 kHz, 8 Farben, Maus MSX) und 15 Grabber-Screenshots des Users (16:9 gestreckt, Farben blass).
- Bild: 640x200 = 40 Spalten x 25 Zeilen, Zelle 16x8 (8x8-Schrift, Pixelspalten verdoppelt). Anzeige im Fenster 640x400 (Hoehe x2), mittig im 640x450-Fenster.
- Palette (korrigiert, in S760Screen.h): Schwarz, Blau (Hintergrund), Gruen (Statuszeile, Menuetitel), Cyan, Rot (aktiver Reiter/aktueller Eintrag), Magenta (Tastaturrahmen unter der Maus), Gelb, Weiss(=hellgrau).
- Aufbau: Zeile 0 Statuszeile (gruen Sp.0-29, grau Sp.30-39 = Funktion linke/rechte Maustaste), Zeile 1 Reiter (Perform|Patch|Partial|Sample|Disk|System), Zeile 2 schwarz, Zeile 3 Titelzeile (Pform|Mark|Jump|Com), Zeile 24 fuenf Funktionstasten (je 7 Spalten).
- Gebaut: Source/Screen760/ (S760Screen, S760Ui): Perform Play 1, Module Monitor, Disk Load (leer), System LD/SV, Pulldown-Menues Patch/Disk/System (nach Foto), Jump-Liste (10 Eintraege, gepunkteter Hintergrund), Mausanzeige, Tastatur 88 Tasten mit Notenname. Rechte Maustaste schliesst Menues.
- Umschalten: S-550 Disk-Menue "Change SYS" -> Execute = S-760-Bildschirm; zurueck ueber Options > "System: S-550 screen". Wird im Plug-in-Projekt gespeichert (App::sys760).
- Vorlaeufig/geraten: Menues von Perform, Partial, Sample (aus Jump-Liste abgeleitet), Spaltenpositionen +-1, Disk-Load-Seite leer, Audio-Engine ist weiter die S-550-Engine.
- Test: Tests/s760_test.cpp (g++ -std=c++17 -I. -ISource Tests/s760_test.cpp Source/Screen760/*.cpp).
- Video Roland_S-760_sample_editing.mp4 (sauber, 1280x720): ECHTE Farben gemessen -> Blau #0000F8, Gruen #10EC10, Cyan #08D8DC, Rot #D80A10, Magenta #C814EC, Gelb #BECD08, Hellgrau #D0D6DC (die ersten Grabber-Fotos waren zu blass). Seitenverhaeltnis ~1,37:1 => 640x200 wird auf das 640x450-Fenster gestreckt (Faktor 2,25; Pixel nicht quadratisch).
- Sample MENU (komplett, 14 Eintraege ohne Leerzeile): Sampling, Loop&Smoothing, Auto Trun/Norm, Time Stretch, Digital Filter, Comp/Expand, Rate Convert, Bit Convert, Truncate, Cut & Splice, Area Erase, Insert, Mixing, Combine. Kurze Menues (<=9 Eintraege) haben eine Leerzeile zwischen den Eintraegen.
- Weitere Seiten im Video (noch nicht gebaut): Partial TVF, Partial LFO (Waveform/Rate/Detune/Delay/Key Sync, Tiefen mit Schiebern), Loop&Smoothing (Wellenform-Fenster, Zoom, Start/Loop/End), Patch Split (Partial-Liste, Sample-Tabelle, Tastatur mit Split-Balken). Statuszeile rechts: Point/---, Pitc/Half, Play/Hold, Dec/Inc, Exit/Exit.
- Farbregel (User, 28.11.): Alle S-550-Projektfarben gelten auch im S-760-Bild (Blau 1a3cff, Weiss, Gelb, Cyan, Rot, Violett als Magenta). Neu nur Gruen, bewusst ruhiger: #2fbf55 (statt des grellen Monitor-Gruens).

## Tag 5 (Nachtrag) – S-760 Menüfenster und Patch Split exakt nach Screenshots
- Menüfenster vermessen (Patch MENU): Rahmen aussen schwarz 1 px (seitlich 2), weiss 2 px (seitlich 4), schwarz 1 px (seitlich 2), dann blau; Innenraum in ganzen Zellen ab Zeile 3 (grüne Titelleiste); Schatten schwarz 8 px rechts / 4 px unten. Innenspalten: Patch 10–25, Sample 9–24, Disk 17–32, System 22–35 (Perform/Partial geraten).
- Rote Leiste (6 px, blauer Text, Punkt davor) = zuletzt gewählter Eintrag des Menüs (auf dem Screenshot stand die Seite Perform, trotzdem war Split rot). Maus über anderem Eintrag: weisser Balken 8 px (Textfarbe noch unbestätigt).
- Mark/Jump/Com und der geöffnete Tab werden cyan, solange irgendein Fenster offen ist.
- Zeiten mit Komma ("0,4sec"): das Komma braucht keine eigene Zelle, es sitzt rechts in der Zelle der vorigen Ziffer.
- Funktionstasten: lange Beschriftungen (8 Zeichen) 14 px Abstand; "Set" etwas nach rechts versetzt.
- Patch Split nach Screenshot (leer + geladen): Tastaturbereich x = 112 + (Note-21)*416/88, Klammer cyan über dem gewählten Bereich, Marker unter Note C_4.
- Vor den Part-/Patchzeilen steht kein D, sondern ein Dokument-Symbol (Rechteck mit abgeschnittener Ecke oben rechts): Glyph 4 in S760Screen.cpp.
- Play-Seite gegen Screenshot: Schrift ist nur 6 Pixelzeilen hoch (Zellzeilen 1–6, Zeile 0 und 7 leer, nur Unterlängen in Zeile 7) – Zeilen stoßen nicht mehr aneinander. Kopfzeile "PartCh | No. (Spalte 6) | Patch Name (Spalte 11)". Tastatur-Rahmen y144–183, Bereichsleiste wie bei Patch Split. Komma = kleines Zeichen im rechten Rand der vorigen Zelle.
- Grün heller (4fd873); Text 1 px vom linken Zellrand abgesetzt (V von Volume klebte); Trennstriche (Tabs, Felder, Jump-Liste) als eigenes durchgehendes Linienzeichen statt Font-'|' (sah wie Doppelpunkt aus). Doppelpunkt nur noch als echtes ':'.
- Textrand links 2 px (Perform in der roten Tab-Leiste klebte); Trennstrich 2 px dünn, zwischen den Tabs (wie Screenshot).
- Play-Seite geladen (Screenshot 28.11. 11:51): Demo-Daten (8 Parts), Part-Nummern "01-08" in fetten schmalen Ziffern (5x6 px), Programmnummer in kleinen Ziffern (4x6 px, Spalte 7), Part-/Ch-Zahlen weiß (nicht cyan), Dokument-Symbol cyan 11 px breit, Master-Level-Balken vermessen (x 448-639, y 41-46, 6 Zellen à 32 px), Splitbereiche in der Tastaturleiste (Lücken x 177/217/249/281/309/341/375/412), Komma größer.
- Klaviatur/Bereichsleiste vermessen: Trenner 2 px (x118-119 + 8k), schwarze Tasten 6x8 px (x116-121), Umriss y159/174, Leiste x111-527, Lücken 2 px bei x 176/216/248/280/308/340/374/411, Rahmen 1 px (x94-543).
- Linienregel: Pixel sind 2,25x höher als breit -> waagerechte Linie 1 px = senkrechte Linie 2 px (wirkt gleich dick). Gilt für alle Kästen.
- REGEL: Grau existiert auf dem S-760 nicht (Grabber-Bild ist flau). Helles Grau im Screenshot IMMER als Weiß umsetzen.
- Menüs aus dem MP4 (Roland_S-760_sample_editing): Partial MENU = Common, SMT, TVF, TVA, LFO, Quick Sampling (Fenster Spalten 17-32, 6 Einträge, Abstand 2 Zeilen). Aktueller (zuletzt gewählter) Eintrag = rote Schrift + roter Punkt; Maus über dem aktuellen Eintrag = roter Balken (8 px, volle Breite) mit blauer Schrift/Punkt; Maus über anderem Eintrag = weißer Balken mit schwarzer Schrift. Statuszeile rechts bei offenem Menü: "Open/---" über einem Eintrag, sonst "Exit/Exit". Perform-Menü weiterhin unbekannt.
- Schrift: E behält den Mittelstrich (Balken werden beim Zusammendrücken auf 6 Zeilen nie gestrichen); t hat breiten Querbalken ab Zellrand (Bit: i/t Abstand wie im Video).
- Schrift: I und i 1 Font-Pixel (2 px) weiter rechts in der Zelle (Bit, Insert, Digital, ID:01 gegen Video geprüft); J und O gegen Screenshot gemessen = stimmen.

## S-760 Stand 28.11. (Nachmittag)
- Dokument-Symbol: Ecke abgeschraegt (6 Spalten, Stufe 2 px).
- Komma: eigener 2-px-Abstand, nachfolgender Text rutscht +2 px; kein Schwanz mehr.
- Perform MENU nach Screenshot: Spalte 3, 17 breit, 7 Eintraege (Play, EQ, MIDI Filter, Listen Delete, Utility, Monitor, Quick Load).
- Neue Seiten: Listen Delete (Perform-Tab), MIDI Filter; EQ/Utility/Quick Load noch leer.
- Glyphen 26 (Ring) und 27 (Sonne); Master-Balken nur auf Play.
- Zeilenraster 200->450: jede Quellzeile 2 px, erste/letzte Zeile jeder Zeichenzelle 3 px (ScreenComponent), harte Pixel; Tastatur-Rahmen auf y145..182 verschoben.
- S-760 Klaviatur spielbar (Play, Listen Delete, Patch Split): Klick = Note an (Velocity 100) auf Kanal von Part 1, Loslassen = Note aus, Ziehen = Glissando; gedrueckte Taste rot. Ui::onNote -> App::soundOut (ScreenEditor). In JUCE ungetestet.
- Klaviatur: Markierung der Taste = 6x3-px-Box (weisse Taste y169-171, schwarze y163-165), cyan bei Mouse-over, rot bei Tastendruck (statt ganzer roter Taste). Zeile unter den Tasten: "[ Nr Patchname ] [Note]" gelb im Rahmen; Rahmen unten y183 (ueberdeckt Text nicht).
- Perform EQ nach OS-Diskette (0x92026) gebaut: [1]-[16] in 2 Bloecken, Kopfleiste H.F/H.G/L.F/L.G, "Ctrl Channel"; Werte noch Platzhalter "-" (Zahlenformate unbekannt). Perform-Menue "Monitor" -> Seite "MIDI Monitor" (Titel only).
- Programmcode der OS-Diskette: nicht x86/68k, nicht trivial verschluesselt (Entropie 6,4, Texte im Klartext) -> unbekannter Befehlssatz; nicht entschluesselt. Siehe Docs/S760_OS_Struktur.md
- Alle weiteren S-760-Seiten werden aus der OS-Diskette gezeichnet (Source/Screen760/OsPages.inc, erzeugt mit Tools/s760_os_export.py + s760_os_gen.py): Texte (Zeile+3 = Bildschirmzeile, Farbe aus Attribut b0 gelb/e0 cyan/f0 weiss, Bit0 = Balken), Rahmen (x=col*16-6..(col+w)*16+4, y=(row+3)*8-3..(row+h+3)*8+2), Funktionstasten. Werte-Felder/Hilfetexte (e0 "[Off,On]") nicht gezeichnet. Perform Utility = Channel Converter (vermutet), Copy MIDI/EQ ohne Menue-Eintrag. Handgebaut bleiben: Play 1, Listen Delete, MIDI Filter, Perform EQ, Patch Split, Disk Load, Module Monitor, LD/SV.
- Originalschrift des S-760 aus ROM v1.11 / OS v2.24 uebernommen (ASCII identisch in beiden): ersetzt die aus der S-550-Schrift abgeleiteten Glyphen samt Sonderkorrekturen (E, t, i, I, 6-Zeilen-Quetschung). Eigene Sonderzeichen 1-5, 6-15, 16-25, 26, 27 bleiben. CPU = Intel MCS-96; Disassembler Tools/mcs96_dis.py.

## Korrektur Schrift/Komma (S-760)
- Echte Schrift = fette Ebene der OS-Fonttabelle (0x89400, Zeilen rec[8+2r]); FontS760*.inc neu generiert.
- Komma: 2x2-Punkt, Zeilen 6-7, eigene 4 px Lücke, kein Schwanz, kein Doppel-Versatz mehr.
- Zeilenraster 200->450 gleichmäßig (2/3 px), keine weiche Skalierung.

## Sonderzeichen aus OS-Tabelle
- FontS760Lo.inc: OS-Zeichen 0x00-0x1F. Schmale Ziffern: Ziffer d = Code 0x0F+d (nicht 0x10+d), 10-16 = 0x19-0x1F.
- Noch eigene Zeichen: 4 (Dokument-Icon), 5 (Trenner), 6-15 (fette Partnummer). 
- Offen: Kopfzeile "Part Ch No." im Original in dünnerer Schrift (evtl. ROM 0x800 oder OS-Kombizeichen 2-8).
- Kopfzeile "PartCh" = OS-Glyphen 0x02-0x06 (Screen::textOs), No. ab Spalte 6. Passt zum Original.
- Checkbox vor Tastenbeschriftung (Code 1) = OS-Zeichen 0x0C.
- Perform Play 1: F1 schaltet KbdOn/KbdOff (16 Part-Zeilen ohne Klaviatur, Cursorbalken auf erster Off-Zeile im Demo). Schmale Zahlen 10-16 = OS-Codes 0x19-0x1F (smallNum).

## Disk Load (nach 4 Fotos)
- TG ab Spalte 1, ID Sp. 11, CD[ Sp. 20, Laufwerk Sp. 23-38, ] Sp. 39. Liste ab Zeile 8 (16 Zeilen): Nummer Sp. 2-3 (normale Ziffern), Trennbalken Sp. 4, Häkchen (OS 0x90) Sp. 5, ID Sp. 6-8, ':' , Name bis Sp. 21, Time Sp. 24-26, P# Sp. 28.
- Select Drive: Fenster x232 y52 352x120, grüne Titelzeile Zeile 7, Laufwerke Zeilen 9-17 ab Sp. 16, aktuelles Laufwerk rot mit Punkt (OS 0xC2) Sp. 15, [-] Sp. 32, Scan-Knopf. Status: "Sel/Name" über Zeile, sonst "Exit/Exit". Hover CD = "List/---", Liste = "Mark/Info".
- Klick CD -> Select Drive; Klick Zeile = markieren; F1 AllOn. Demo: HD1 (26 files, 16 bekannt), HD2 (17 files, 16 bekannt), übrige leer.

## Disk File Info (Rechtsklick auf Datei in Disk Load)
- Fenster x120 y28 400x136 (Menü-Rahmen, gedithertes Innere), Titelzeile Zeile 4 cyan "Disk File Info.", Zeile 5 gelb "[Volm]ID:Name", Zeilen 6-16 cyan (Volume Sp. 9, Performance Sp. 12, Patches Sp. 15), magenta Volume/Performance/Patch ab Zeile 17 (Werte rechtsbündig bis Sp. 24), Pfeilfeld x441 y141 60x14 "↓/↑".
- Pfeilfeld: linke Taste = runter, rechte = hoch (Status "↓ / ↑"). Ende der Liste = letzte 5 Zeilen sichtbar (Foto). Innen "---/---", außerhalb "Exit/Exit" (schließt).
- Platzhalter: 18 Patchnamen in der Mitte von "Best of Juno" (A45..B11) sind erfunden; Info anderer Dateien: nur Volume/Performance-Zeile.
- Tab-Zeile ist bei Select Drive und Info gedimmt (cyan). Int. im leeren Gerät = 363,8sec.

## S-760 Load IMG (Disk-Menü, 10. Eintrag)
- Datei (.IMG/.OUT) wird unverändert geladen (`IFiles::pickRaw`, kein Kürzen auf 737280 Byte), geparst in `Source/Screen760/S760Disk.cpp` (S770/S760-Kennung, Label @0x20, Zähler @0x108.., Volume-Namen @0x180, Perf-Namen @0x4e00, Patch-Namen @0x8e00).
- Diskette erscheint als Laufwerk FDD in Disk Load / Select Drive / File Info. Tasten: Open, SaveImg, Eject, ---, DiskLd.
- Unsicher: Time-Spalte ("--,-"), Patch-Anzahl aus Header (7), Sample-Record-Felder.
- JUCE-Teil (JuceFiles::pickRaw, ScreenEditor-Verdrahtung) nicht kompilierbar im Container -> ungetestet.

## Play-Seite mit geladener Diskette / roter Marker
- Rote Auswahl im Menü: Marker war OS-Glyphe 0x02 ("P" aus PartCh) -> jetzt Punkt 0xC2.
- Perform Play 1: Patches der geladenen Diskette -> Part 1.. (Patch i = Part i+1, MIDI-Kanal i+1, max 16). Klick auf Part wählt ihn (weißer Balken, Footer "Part n  nCh[Name]"); Bildschirm-Tastatur sendet auf dessen Kanal (ScreenEditor onNote). Ohne Diskette unverändert.
- Unsicher: echte Perform-Zuordnung (Part->Patch/Kanal) steht im Perf-Record, noch nicht gelesen; Klang kommt nur über externes MIDI, Sampledaten sind nicht auf der Diskette.

## Perform-Record der .OUT (Abgleich mit Foto der echten S-760)
- Perf-Record @0x4e00: +0x00 Name, +0x10 16 Bytes Patch-Index je Part (0xff = Off), +0x30 8 Bytes Kanal-Nibbles (Part1 = low nibble, +1). L701_1: Part1-6 -> Patch 1-6, Part 7 Off (Kanal 7), Part 8 -> Patch 7 auf Kanal 10 = Foto.
- Play-Seite: Volume-Zeile "Volume[MLT:Rock MLT Set]", Perf-Name in Zeile 4, Footer "Display OmniOn" bis ein Part angeklickt wird.
- Offen: "Used: 21,9sec" (Quelle im Record noch nicht gefunden, zeigt 0,0sec), Pegel/Pan/Out je Part (+0x50 = 127? +0x60 0x15, +0x80 0x6c noch unklar; Anzeige fest 127/0/A).

## S-760 Play-Seite: Maus-Bedienung + MIDI
- Part-Zeile: erster Klick wählt den Part, danach Feld unter der Maus: Linksklick = Dec, Rechtsklick = Inc, Mausrad = Inc/Dec. Felder: Ch (1-16), Patch (Off, 1..n der Diskette), Lev (0-127), Pan (-63..63), Out (A-H).
- MIDI aus: Patch -> Program Change (Patch-Index), Lev -> CC7, Pan -> CC10 (64+Pan), Kanalwechsel -> All Notes Off auf altem Kanal; nach Laden einer Diskette werden PC/Level/Pan aller Parts gesendet (sendAllParts). Bildschirm-Tastatur spielt auf dem Kanal des gewählten Parts (ohne Auswahl Kanal 1). Weg: App::midiFeed + midiOut (MIDI-Link/Thru zum Gerät) + soundOut (interne Engine).
- MIDI ein: Noten vom Host/Eingang leuchten als rote Markierung auf der Bildschirm-Tastatur (Kanal des gewählten Parts).
- Unsicher: Pan-Bereich/Out-Buchstaben der echten S-760, Ansprech-Spalten der Felder, kein Hold-Repeat, Program Change vom Host ändert den Part noch nicht.

## S-760 MIDI Implementation (PDF Docs/S760_MIDI_Implementation.pdf) -> Umsetzung
- Program Change: Patch hat eigene PC-Nummer (Patch-Record +0x10; L701_1: 0..6). Senden/Empfang über diese Nummer (nicht Index). Empfang: Part auf dem Kanal wählt Patch mit dieser PC#; CC7 = Part-Level, CC10 = Pan (Ui::midiIn, über App::midiHook).
- Perform Pan -32..+32 (L32..R32), CC10 = 64+2*Pan. Out Assign: -1 Patch, 0-3 A-D, 4-11 1-8 (Anzeige A-D, 1-8; Ext-Perf-Block der Diskette @0x5000 ist leer = 0x0f, Pan/Out daher Default 0/A).
- Perf-Record @0x4e00: +0x40+p Part-Level (Bit 7 = MIDI-Kanal an), +0x60+p Zone unten, +0x80+p Zone oben (21..108), +0xA0/+0xC0 Fade (noch nicht genutzt).
- Sample-Records: 10 pro 0x200-Sektor ab 0x18e00 (0x30 Byte): +0x10 Start, +0x14/+0x18 Sustain-Loop, +0x1c/+0x20 Release-Loop (je 4 Byte, Bytes 1-3 LE = Wortadresse), +0x24 Loop-Mode, +0x2c Frequenz-Code (0:48k 1:44.1k 2:24k 3:32.05k 4:30k 5:15k 6:32k 7:16k), +0x2d Original Key.
- "Used"/Time = Summe (Release-Ende - Start) aller Samples / 44100, auf 0,1 s abgeschnitten = 21,9 (Foto). Mit den Frequenz-Codes gerechnet wären es 25,2 s -> Zeit zählt offenbar mit 44,1k Referenz.
- Sample-Wave-Daten liegen laut Regionenkarte ab 0x5000.. (Dichtebereiche) wohl auf der Diskette -> Klangwiedergabe wäre prinzipiell möglich (offen).

## Video "S-760 Tutorial Part 2" (Loop&Smoothing, Sampling) -> Umsetzung
- Aus Video-Frames (abgefilmter CRT, nur Layout/Texte, nicht pixelgenau): Loop&Smoothing: Start (rot ● + cyan) r7 mit Wert, Loop/End/R-Loop/End r8-11, Loop-Smoothing r12, Length r13; rechts Mode/Fine/Tune/Fine/Tune/R-Loop-Smoothing/Length; Grafikflächen (Übersicht y112, Wellenform y136, Detail y156), rechtes Panel [Fast][Point][X][Y][L] + W.Graph; Tasten □Stereo □KeyStr □L.Unlk Recover Exec. Labels WEISS (nicht gelb), "Start" cyan.
- Sampling: Werte Mode Stereo, Orig Key C_4, Freq 44.1KHz, Time 150.5 (markiert), Pre-Trig ---, Normalize Off; Input Analog, Type OneWay, Trigger Level, Threshold 0, Digital ATT 0; EQ-Block 6.0K 0 120 0; LEFT/RIGHT Pegel; Tasten New □MonOn Ready --- Exit; alle Tabs cyan.
- Boot-Bild: "S-760 System Disk Ver. 2.24 / Copyright Roland / System Loading / Controller [Mouse+CRT] SCSI ID [7]", Seite "Wave Memory : 32Mbyte 147,6sec" (noch nicht gebaut), Disk-Delete-Dialog "Select Target" (Volume/Perform/Patch/Partial/Sample, Tasten AllOn Delete VolInfo; noch nicht gebaut).
- Offen: Wellenform/Marker-Zeichnung, Werte editierbar machen, echte Samplewerte (Diskette hat Sample-Records ab 0x18e00).

## Sampling-Zustände, ASCII-Keyboard, Boot (nach Tutorial-Videos)
- Sampling: New (Name "NEW:Unnamed" + ASCII-Dialog) -> Ready -> Start -> Working ("Now Working", Taste "Stop" = geraten) -> Done (Wellenfeld, noch ohne Audio) -> Exit -> "Sampling Loop". Tab-Leiste cyan, Titel "**Sampling**". Klick auf den Namen (Zeile 4) = umbenennen.
- ASCII Keyboard: 4 versetzte Tastenreihen (1234567890-^ / qwertyuiop@[ / asdfghjkl;:] / zxcvbnm,./_), [Space], [O.W] (noch ohne Funktion), [DEL] [BS] [CR] < >, Taste Blank. Linksklick = Kleinbuchstabe, RECHTSKLICK = Großbuchstabe (eigene Lösung), max 16 Zeichen. Klick außerhalb = Abbruch.
- Boot: Ui::startBoot() zeigt Splash (System Loading) und Wave-Memory-Text, Klick = weiter. Noch nicht automatisch beim Start verdrahtet.
- Offen: echte Aufnahme/Wellenform, [O.W]-Funktion, Tasten im Working/Done-Zustand (aus Video nur teilweise lesbar), Sortier-Taste SortABC.

## ASCII Keyboard + Select Sample (nach Screenshot des echten S-760, 29.11. 12:51)
- ASCII Keyboard exakt vermessen: Fenster x58-584, y77-163 (weißer Rahmen 6 px seitlich/2 px oben+unten, schwarzer Schatten rechts/unten, Innenfläche gedithert Schwarz/Blau, Titelleiste weiß Zeile 10 "ASCII Keyboard"); Namensfeld Zeile 12 Spalte 6-21 (Blau), roter Cursorblock; [O.W] Sp.24, [DEL] Sp.30 (Zeile 12); Tastenreihen Zeile 14-17, erste Spalte 5+Reihe, Abstand 2 Spalten: "1234567890-^\" / "qwertyuiop@[" / "asdfghjkl;:]" / "zxcvbnm,./_"; [BS] Zeile 14, [CR] Zeile 16 (Sp.31); Zeile 18: ↓↑ (Glyphen 0x94 0x92) Sp.5/6, [Space] Sp.14, ← (0x91) Sp.31, → (0x93) Sp.34.
- Bedienung: Maus (Linksklick klein, Rechtsklick GROSS), [O.W] = Überschreiben, Klick ins Namensfeld = Cursor; Computer-Tastatur (Zeichen, Return=CR, Backspace=BS, Entf=DEL, Pfeile, Pos1/Ende, Esc=Abbruch; ScreenEditor leitet bei S-760 an ui760.key weiter).
- Select Sample (Taste New): Fenster x106-631, y38-194, cyan Rahmen/Titel "Select Sample", "<Target> Sample", gelbe Kopfzeile No./Name/Time/Key (Sp. 8/17/30/35), Liste ab Zeile 8 (13 Zeilen, Mausrad scrollt) mit Nr., ¦, Name, Zeit (gerundet auf 0,1 s, bei 44,1 kHz) und Orig-Key (D#3); Blank = neues Sample (NEW:Unnamed), SortABC = nach Name sortieren, Klick auf Listeneintrag -> ASCII Keyboard mit dessen Namen. Sampling-Seite: Zeile 4 "D[ 35]" = nächste freie Samplenummer, Titel "Sampling"/"Samp1" bis ein Name existiert, dann "**Sampling**"/"Muted".
- Labels der Sampling-/Loop-Seite sind GELB (Screenshot), die frühere weiß-Annahme aus dem Video war falsch -> zurückgenommen.
- ↓↑ im ASCII-Keyboard (vermutlich Namen der Sampleliste durchblättern) noch ohne Funktion; Name kann auch nur 16 Zeichen.

## Sampling: ASCII-Keyboard / Select Sample – Feinabgleich (Screenshots Echtgerät)
- Tastatur: Label [O.W] (Standard beim Öffnen) / [INS]; Taste unter dem Mauszeiger wird invers (weiss/schwarz); Statusleiste "Type/Shft" über Tasten, sonst "Exit/Exit".
- Select Sample: aktuelle Zeile rot, Nummer = Listenposition, Kopf "D[ n]" = Nummer des gewählten Samples.
- Zeiten: Rate nach Code (0/4=48k, 1=44.1k, 2=32k, angepasst an Echtgerät), aufgerundet auf 0,1 s.
- Unsicher: Default [INS]/[O.W], Hover-Stil, Tastenbelegung im Done-Zustand.
- Fenster-Regel (wie 550): Select Sample und ASCII-Fenster blanken alle berührten Zellen (inkl. Schatten) vorher komplett auf Blau, nichts vom Hintergrund schaut heraus. Rahmen: schwarze Aussenlinie 1 px, Cyan/Weiss, bei Select Sample zusätzlich schwarze Innenlinie, Schatten schwarz rechts/unten.
- KORREKTUR Fenster (an 3 Echtgeraet-Screenshots exakt vermessen, ersetzt die Zeilen davor): Select Sample = x104-631, y36-195; Seiten schwarz 2 / cyan 4 / schwarz 2 px, oben+unten schwarz 1 / cyan 2 / schwarz 1; Innenflaeche x112-623, y40-191; Schatten +8 rechts / +4 unten. ASCII-Fenster = x56-583, y76-163; Seiten schwarz 2 / weiss 4 / schwarz 2, oben+unten 1/2/1; Innenflaeche x64-575, y80-159 (Zeilen 10-19, Titelzeile 10 weiss); Schatten +8/+4. Regel: TEXT-Zellen, die das Fenster (inkl. Schatten) beruehren, werden komplett ausgeblendet (z.B. "Pre-" statt "Pre-Trig", "F" statt "Freq"); Linien/Grafik bleiben. Zeile 24 (Funktionstasten) ab Spalte 7 verdeckt. Waehrend eines Dialogs ist kein Feld weiss markiert. Trenner in der Liste: 4 px breit, 3 an / 1 aus.
- Boxen (Echtgeraet gemessen): Blank x122-213, SortABC x234-357, beide y173-186; senkrechte Linien 2 px, waagerechte 1 px (= optisch gleich dick auf dem gestreckten Schirm). Screen::frame zeichnet jetzt IMMER 2 px senkrecht / 1 px waagerecht; auch graphBox und die handgezeichneten Cyan-/Gelb-Boxen (Wave-Fenster, W.Graph u.a.) auf 2 px senkrecht umgestellt.
- Texteingabe wie beim 550 (UiState::key): Name = festes 16-Zellen-Feld, [O.W] ueberschreibt die Zelle unter dem Cursor und rueckt weiter (Cursor bleibt auf der letzten Zelle), Backspace = eine Zelle zurueck + Leerzeichen, Entf = Leerzeichen unter dem Cursor, Pfeile/Pos1/Ende, Return = CR (Name uebernehmen, hinten getrimmt), Esc = Exit. [INS] schiebt ein/loescht mit Nachruecken. Sondertasten kommen mit Flag Ui::kSpecialKey (ScreenComponent::lastKeySpecial), damit die Zeichen . % ' $ # (Codes 46/37/39/36/35) getippt werden koennen und nicht als Entf/Pfeil gelten.

## Stand 29.11. abends / Offene Punkte fuer morgen
- Sampling-Seite: Echtes Aufnehmen/Wellenform per Audio-Eingang fehlt; editierbare Werte; "Stop"-Taste im Working-Zustand geraten; Done-Zustand-Tasten ungeprueft.
- ASCII-Keyboard: Pfeile abwaerts/aufwaerts ohne Funktion; [INS]-Verhalten und Hover-Stil geraten; Hold-Repeat fehlt.
- Weitere Seiten: Disk Delete ("Select Target"-Dialog), Wave Memory / Boot-Bilder noch nicht automatisch verdrahtet.
- Kleinigkeit: schwarzes Linienstueck links neben Select Sample (Box der Seite dahinter) fehlt.
- JUCE-seitiger Code (ScreenEditor, JuceFiles.h, PluginProcessor, ScreenComponent lastKeySpecial) wurde hier nicht kompiliert – beim naechsten Mac-Build auf Fehler achten.
- Test ohne JUCE: g++ ... Tests/s760_test.cpp Source/Screen760/*.cpp -> "s760: all checks passed".

## 30.11.
- Mauszeiger (Kreuz) nach Foto vermessen (Bildschirm-Foto 94f28a90, 1,7625 x 2,5 px je Logikpixel): durchgehendes Kreuz, 18 px breit x 9 Zeilen hoch, senkrechter Strich 2 px, waagerechter 1 Zeile, 1 dunkler Pixel in der Mitte (vorher 7x7 mit 1 px = gequetscht).
- Gruen: kraeftiger (#33e060, vorher #4fd873); Feinabstimmung durch Probieren mit dem User. Im ROM/OS gibt es keine Farbtabelle (nur Attribute b0 gelb, e0 cyan, f0 weiss, 01/03 dynamische Kopfzeilen); Attribut-Bits vermutlich b4=R b5=G b6=B (b0=011 gelb, e0=110 cyan, f0=111 weiss) -> Gruen waere 0xa0 (kommt in den Seiten nicht vor).
- Audio out (Annahme, User hat nicht praezisiert): Klang im 760-Modus kommt weiter aus der S-550-Engine (Maus-/MIDI-Tastatur -> App::noteSet -> soundOut). Die Disketten-Samples werden NICHT gespielt. Erste Befunde: L701_1.OUT enthaelt ab ca. 0x1a000 bis Ende glatte 16-Bit-LE-Wellenformen (~1,34 MB = 0,67 Mio Worte), die Sample-Tabelle summiert aber 1,04 Mio Worte (21,9 s @48k) -> nicht alle Waves auf der Diskette; Zuordnung Sample -> Dateioffset noch unbekannt (Startadresse +0x10 ist bei allen 0 = relativ). Partial-Record (0x10e00) nicht entschluesselt. Naechster Schritt: Wave-Offsets + Partial-Zuordnung (Patch -> Partial -> Sample/Keyrange) herausfinden, dann einfache Sample-Voices (16 Bit, Loop, Tonhoehe nach Orig-Key).

## 30.11. – S-760-Audio-Engine: Reverse-Engineering-Stand (Engine noch NICHT gebaut)
- Anforderung (User): im S-760-System soll NUR eine eigene S-760-Engine laufen, mit Einzelausgaengen (Out A-H) – S-550-Engine im 760-Modus stumm.
- Patch-Record (0x100): +0x00 Name, +0x10 PC#, +0x20..0x77 = Partial-Nr. je Taste (88 Tasten, Key 21..108, 0xff = keine) -> Keymap bestaetigt (Sax: Partial 0..4 mit Zonen um die Root-Keys 51/58/64/69/74).
- Partial-Record (0x80, ab 0x10e00): 4 Sample-Slots a 16 Byte ab +0x10/+0x20/+0x30/+0x40, je u16 Sample-Index (0xffff = leer); bei Rock BS 2 Slots (Velocity-Layer?). Level/Tune-Bytes ungeklaert.
- Sample-Record (0x30): +0x28 u16 Startblock, +0x2a u16 Blockanzahl (zusammenhaengend; Block = 4096 Byte); Wave-Bereich der Diskette = 0x20000..Ende (328 Bloecke). Samples 20+ liegen ab Block 257 (Block 147-257 sind bei den 34 Samples unbenutzt).
- Wave-Format UNGEKLAERT: bei Sample 0 (3 Bloecke = 12288 Byte) ist words(12263) ~ Bytes -> 1 Byte/"Wort"; Code-0-Samples 0,889 Byte/Wort (=8/9). Rohdaten sehen als 16-Bit-LE mit leerem unteren Nibble (12 Bit links ausgerichtet) glatt aus, aber Autokorrelation passt nicht zu den Root-Keys (Sax D#3 und A#3 gleiche Periode ~194). Vermutlich komprimiert/gepackt oder andere Block-Zuordnung. Hoerproben (WAV) an den User geschickt zur Beurteilung.
- Geplante Engine: Voice-Pool (Sample, Loop sustain/release, Tonhoehe nach Orig-Key+Rate, Level/Pan, Out A-H), eigener Prozess nur bei sys760, Plugin-Ausgaenge: Mix + 8 Einzel-Stereo/Mono-Busse.

## 30.11 – S-760 Audio-Engine (Source/Engine760)
- Wave-Daten der Diskette (an Referenz-WAVs verifiziert): Basis 0x3e800, 512-Byte-Blöcke (256 Frames), 16 Bit LE, hintereinander in Sample-Reihenfolge. Nach Sample 9 ("MLT:Rc RockBSF#3", 20 Blöcke) liegen 5 zusätzliche Blöcke (fest eincodiert, Ursache unbekannt).
- Die Diskette enthält nur kurze Einzelzyklen (Satzlänge ≈ 16–18× mehr Frames) -> Engine spielt sie als Loop pitch-normalisiert (Periode geschätzt). Echte Samples (nicht gekürzt) laufen mit Rate aus fcode (1=44.1k, 2=32k, sonst 48k – geraten).
- Patch +0x20..: Partial pro Taste 21..108 (0xff = keins); Partial +0x10.. 4 Slots à 16 B (u16 Sample, +7 Vel low, +9 Vel high).
- Engine: 24 Stimmen, Part -> Kanal/Patch/Level/Pan/Out (A–D = Mix, 1–8 = Einzelausgang). Einzelausgang nur wenn Host den Bus aktiviert hat, sonst Mix. System 760: S-550-Engine stumm. CC7/CC10 ignoriert (Perform Play steuert).
- Unbekannt: Hüllkurven/Filter/LFO der Partials (einfaches Attack 3 ms / Release 120 ms), Loop-Semantik, Tuning-/Level-Bytes der Partials.

## 30.11 (später) – Wellenspeicher KORRIGIERT (ersetzt die Aussagen weiter oben: "nur Einzelzyklen", Basis 0x3e800, +5-Quirk)
Die Referenz-WAVs waren nur Anfangsstücke einer falschen Zerlegung. Richtig (an Roland_S-7xx_Collection verifiziert):
- Wellenspeicher = Blöcke zu 4608 Wörtern (16 Bit LE, 9216 Byte). Die Sample-Records liegen lückenlos hintereinander: Startblock = Summe der Blockzahlen (+0x2a) der Samples davor (das Feld +0x28 ist NICHT verlässlich ab Sample 20). Summe = Header-Wert bei 0x110 (219 bei L701).
- Eine Diskette enthält 146 aufeinanderfolgende Blöcke ab Dateioffset 0x1f800 (bis 0x167fff). Byte 0x100 = Nummer der Diskette im Set (0-basiert), 0x101 = 1 bei Mehrdisketten-Set. Disk n deckt Blöcke 146n .. 146n+145. Füllmuster 0x0f0f = unbenutzt.
- Länge eines Samples = Wort-Adresse (+0x20, Bytes 1–3) + 1. Sustain-Loop +0x14..+0x18, Release-Loop-Start +0x1c. Summe der Längen = Set-Dauer laut Read_Me (L701_1/2: 968825 Wörter = 21,97 s).
- Rate (aus Tonhöhenmessung): Code 4 = 30 kHz (Sax/Vox/Dist exakt), Code 0 ≈ 44,1 kHz (Rhodes exakt; Nylon/Bass streuen ±1 Halbton), Codes 1/2/16 geraten.
- Mehrdisketten-Sets: zweite Diskette nacheinander laden (Load IMG) – die Blöcke werden zum Speicher ergänzt (mergeDisk). Samples auf der fehlenden Diskette bleiben stumm.
- Engine: Sustain-Loop bis Key-Off, danach Rest des Samples; Partials, die nur auf 1–2 Tasten liegen (Drums), laufen mit Originaltonhöhe.

## 30.11 (11:30) – Hüllkurven, Tuning, Split-Anzeige
- Quelle: Docs/S760_MIDI_Implementation.pdf (Bilder, Seiten 6–8: Patch-/Partial-/Sample-Parametertabellen). Sysex-Offset/2 = Byte im Disk-Record (Partial: Slot k bei 0x10+0x10k: +0/1 Sample, +3 Level, +4 Pan (int8), +5 Coarse, +6 Fine (int8), +7 Vel low, +9 Vel high; Partial-Level 0x1e; TVF-Block 0x4b..0x5f; TVA: 0x60 Kurventyp, 0x61 Ratio, 0x62 Time-Vel, 0x63..0x66 Level 0(=Start/Ende),1,2,3(Sustain), 0x67..0x6a Time 1,2,3,4(Release), 0x6c KF-Punkt, 0x6d Time-KF, 0x6f Level-KF; LFO 0x70..0x78; 0x7a/0x7b Release-Vel-Sens). Patch: 0x12 Pan, 0x13 Level, 0x18 Oktave, 0x19 Coarse, 0x1a Fine.
- Sample-Record +0x2c Frequenz: 0:48k 1:44,1k 2:24k 3:22,05k 4:30k 5:15k 6:32k 7:16k (Bit 4 = Flag). Loop-Modus +0x24: 0 vorwärts, 1 fwd+rev, 2 One-Shot, 3 fwd+one, 4 alt, 5 rev one, 6 rev.
- Tuning: Tonhöhenmessung der Library zeigt: Fehler ≈ -(Coarse*100+Fine) Cent (RMS 20 Cent) – so wird es angewendet. Nylon (≈ +40 Cent) und Rhodes (≈ +90 Cent) bleiben außerhalb.
- TVA-Engine: Level0 → L1 (T1) → L2 (T2) → L3 (T3), halten bis Key-Off, dann → Level0 in T4 (mind. 8 ms). Zeit 0..127 → 1,5 ms .. 40 s exponentiell (GERATEN), Pegel quadriert (GERATEN). Nicht umgesetzt: TVF (Filter), LFO, Velocity-/Key-Follow der Hüllkurve, Release-Loop.
- Split-Anzeige im Play-Modus: Patch der angezeigten Part: gelb = Taste hat Partial, schwarze 2-px-Trenner zwischen Partials; Punkte in der dünnen Linie bei Partials mit Velocity-Layern (Regel geraten: Referenz zeigt 5 Punkte bei Toms/Hats, meine Regel trifft 3 davon).
- Roter Punkt (8x4 px, x84-91, Zeile 7+p) hinter der Kanalnummer, solange auf dem MIDI-Kanal des Parts eine Note gehalten wird (MIDI-Eingang oder Bildschirm-Tastatur).
- Merke: Pixelverzerrung – 640x200 wird auf 640x450 gestreckt, eine Zeile ist 2,25x höher als eine Spalte breit. Runde Formen (roter Punkt: 8 px breit, 4 Zeilen: 6/8/8/6) in Anzeige-Koordinaten rund denken.
- Engine: Part auf Off / anderer Kanal beendet seine laufenden Stimmen sofort (setParts).
- Perform Play: gehaltene Maustaste auf Part-Wertefeld wiederholt (links senken, rechts erhöhen, schneller/größere Schritte wie 550; Ui::holdDir). Off-Problem Part1: in Simulation (Ui+Engine verdrahtet wie Editor) nicht reproduzierbar; Verdacht: weiterer Part auf Kanal 1 (bei KbdOn sind nur 8 von 16 Parts sichtbar; z.B. L705_1 hat 7 aktive versteckte Parts) oder alter Build.

## 30.11 (12:00) – TVF und LFO in der 760-Engine
- Disk-Offsets (Partial): TVF 0x4b Modus (int8: -1 aus, 0 LPF, 1 BPF, 2 HPF), 0x4c Cutoff, 0x4d Resonanz, 0x51 Cutoff-Vel-Sens, 0x52..0x55 Level 0,1,2,3, 0x56..0x59 Time 1..4, 0x5a Env-Tiefe (int8). LFO 0x70 Wellenform, 0x71 Rate, 0x72 Key-Sync, 0x73 Delay, 0x76 Pitch-Tiefe, 0x77 TVF-Tiefe, 0x78 TVA-Tiefe (int8). Patch 0x16 Cutoff-Offset.
- Engine: State-Variable-Filter (2 Pol) je Stimme; Cutoff = Basis + Patch-Offset + Vel-Anteil + Tiefe/63*127*TVF-Hüllkurve + LFO; Hz = 20*2^(Cutoff*10/127) (GERATEN); Resonanz → Q 0,7..9,7 (GERATEN). TVF-Hüllkurve wie TVA (L0→L1→L2→L3, Release → L0).
- LFO: sin/tri/saw+/saw-/square/random/bend+/bend-; Rate 0,1 Hz .. ~20 Hz; Delay mit 0,2 s Einblenden; Pitch ±6 Halbtöne bei Tiefe 63, TVF ±64 Cutoff-Einheiten, TVA ±50 % (alles GERATEN). In der L701-Library sind alle LFO-Tiefen 0, TVF nur bei einzelnen Partials aktiv (z.B. El GTR Pluck: LPF Cutoff 7 mit Env-Tiefe 63).
- Nicht umgesetzt: Key-Follow/Velocity-Kurven der Hüllkurven, LFO-Detune, Controller-Zuordnung (Bender/Aftertouch/Mod).

## Mauszeiger (Korrektur)
Fadenkreuz hat in der Mitte ein durchsichtiges Quadrat (nicht schwarz, Hintergrund scheint durch), Größe = Linienstärke (2 px x 1 Zeile). Vier Arme statt Kreuz + schwarzer Pixel.

## Partial TVF / TVA (nach Fotos der echten S-760)
- Kopf: Zeile 4 `D[ n]` + 16-Zeichen-Partialname (Dec/Inc: linke Taste zurück, rechte vor, Rad), Hover = weißer Balken; Zeile 5 `Used:` = Summe der (verschiedenen) Samples der 4 SMT-Slots, gerundet auf 0,1 s (0,255 -> 0,3; 0,672 -> 0,7 stimmt mit den Fotos).
- Werte rechtsbündig bis Spalte 19 (links) bzw. 38 (rechte Spalte), Schieberegler x 360-616, Linie y = Zeile*8+1, Endmarken 2 px, rotes Dreieck (3 Zeilen) darunter, bipolare mit Mittelmarke (x 488). Unipolar: x = 360 + v/127*256.
- Hilfstexte ([Off,LPF,BPF,HPF], [A_0~C_8], Kurvenliste) stehen immer da; Kommas belegen eine ganze Zelle.
- Tabelle Time/Level: Zeile k zeigt T[k] und L[k+1], Zeile 4 zeigt L[0] (TVA: `---`, Endpegel immer 0).
- Grafik: Kasten x 208-623, y 152-191 (schwarz; bei Mauszeiger Magenta-Rahmen, Status `Point/---`). Pegel 0 bei y 188, 127 bei y 157, Zeit 0,68 px je Einheit, Sustain 16 px grün + grüne Marke (Key-Off), danach Release nach L0 in T4. Quadrate 6x3 cyan. Gelbe Achse + Grundlinie. Die jeweils andere Hüllkurve (auf TVF: TVA, auf TVA: TVF) liegt dunkelblau dahinter (aus dem Foto abgeleitet: die blaue Linie entspricht genau den Zeiten der anderen Hüllkurve).
- Disk-Bytes: TVF 0x4e Kurve-1, 0x4f Curve Sens, 0x50 Time Vel Sens (sicher), 0x51 Env Vel Sens, 0x5a Depth, 0x5c KF-Punkt; TVA 0x60 Kurve-1, 0x62 Time Vel Sens, 0x6c KF-Punkt. GERATEN (in den Testdisketten fast immer 0): Cutoff KF 0x5d, Pitch Depth 0x5f, Key Follow 0x5b/0x6b, R.Velo 0x5e/0x6e, Curve Sens TVA 0x61, Level KF 0x6d.
- Noch nicht: Werte mit der Maus ändern, Punkte in der Grafik ziehen, Single-Taste.

## Partial TVF / TVA: Werte ändern
Alle Zahlenfelder (Werte links/rechts, Time/Level-Tabelle ohne TVA-Level 4) per linker Taste = Dec, rechter = Inc, gedrückt halten wiederholt (holdDir), Mausrad mehrere Schritte, Status `Dec/Inc`. Änderung geht sofort als Kopie des Volumes an die Engine (gilt ab der nächsten Note). Bereiche: Mode -1..2, Cutoff/Res/Zeiten/Level 0..127, Bipolare -63..63, KF-Punkt 21..108 (A_0..C_8), Kurve 1..4. Nicht auf Diskette zurückgeschrieben.

## STANDARD-BEDIENUNG (immer einbauen, vom Nutzer gewünscht)
Jedes neue editierbare Zahlen-/Listenfeld im 760-Bildschirm: linke Maustaste Dec, rechte Inc, Taste halten = Wiederholung (Ui::holdDir muss das Feld erkennen), Mausrad, Status `Dec/Inc` (statusButtons), Änderung sofort an die Engine. Neue Seiten also immer mit dieser Bedienung bauen.

## Hüllkurven-Punkte mit der Maus ziehen (TVF/TVA)
Linke Taste auf einem Punkt (±7 px / ±4 Zeilen) zieht ihn: Punkte 1-3 setzen Zeit (vom vorigen Punkt) und Level, der Endpunkt setzt T4 und bei TVF den Endlevel L0 (TVA: Endlevel bleibt 0). Liegen Punkte übereinander (Zeit 0), gewinnt der spätere; der frühere ist über die Zahlenfelder erreichbar. Loslassen beendet. Jede Änderung geht sofort an die Engine.

## Schieberegler mit der Maus (TVF/TVA)
Klick oder Ziehen (linke oder rechte Taste) auf der Reglerzeile x 352-623 setzt den Wert direkt aus der Mausposition (unipolar x=360..616 -> 0..127, bipolar Mitte 488, 2 px je Schritt -> -63..63); Status `Drag/---`. Wirkt sofort auf die Engine.

## Disk Save (nach 15 Fotos der echten S-760)
- Seite: TG[Volm] ID[Thr] CD[FDD:-FloppyDisk-]; Liste = Volumes im Speicher (alle vorgemerkt), Int. = 363,8 s minus belegte Zeit, Disk `****.sec`, Marked n; Tasten AllOn / --- / Save / OW Off / VolInfo; Hover-Balken läuft auch über leere Zeilen, Status `Mark/---`.
- Ablauf: Save -> Confirmation (Total n(HD) m(DD) = Blöcke/146 bzw. /72 aufgerundet; Zähler Volume/Performance/Patch/Partial/Sample der markierten Volumes) -> Yes -> Protokoll startet ("Save....- Marked Files -", "# File Scanning", "# Sample File") -> [CAUTION System Disk, nur wenn das Disklabel "system" enthält] -> [Current Drive is not formatted / Do you need to format ?, nur bei leerem Laufwerk bzw. jeder neuen Disk] -> "!!Now Formatting 0..79" -> "!!Now Working n" mit Protokoll (Samples dieser Disk, Zähler = noch zu schreibende Blöcke aller Disks; Annahme aus 219 Blöcken passt zu 2(HD)/4(DD) und den Zählern 192/149/41/0) -> Disk voll: "Saving to Floppy / Please Change Disk, and Continue ?" -> Yes speichert das Image dieser Disk (onSaveImage, Finder-Dialog) und beginnt die nächste Disk -> letzte Disk: Partial/Patch/Performance/Volume-Protokoll, dann Image speichern und zurück auf die Seite.
- Protokoll scrollt wie im Original (letzte 16 Zeilen ab Zeile 8); Namen ab Spalte 3, Überschriften ab Spalte 0 gelb.
- Dialog: Rahmen wie Disk File Info, Titelleiste weiß "Confirmation", Knöpfe Yes/No (Cyan-Rahmen, beim Überfahren cyan gefüllt, Status `Yes/---` bzw. `No/---`), Tabs/Mark/Jump/Com dunkel (cyan).
- Die gespeicherten Images sind die geladenen Disketten (alle Disks des Satzes, die geladen wurden) MIT den Änderungen aus TVF/TVA (nur geänderte Felder werden in die Records zurückgeschrieben: patchPartials). Fehlt eine Disk des Satzes, meldet das Load-IMG-Fenster "Disk n of the set is not loaded".
- GERATEN: Zählereinheit, Tempo der Animation, Verhalten bei "No", Text der Überschriften Patch/Performance/Volume File, Punkteanzahl der Überschriften.

## Disk Load (13 Screenshots des echten S-760)
- Load-Taste: Hover = Taste schwarz, Status "Execute/-". Nur mit >=1 markierter Datei.
- Confirmation (T=7, Box x120..520, unten y138): "[- Marked Files -]" cyan (Zeile 9), gelb "Clear Internal Memory" / "Before Loading ?" (Zeilen 11/12), Buttons Yes x171 w90, No x283 w75, Cancel x379 w106, y116 h14. Status Yes/---, No/---, Cancel/---.
- Yes = Speicher vorher leeren (Int. wieder 363,8), No = ohne Leeren, Cancel = Abbruch.
- Danach: Zeile 2 "!!Now Working" + Pfeil-Glyphen, Log "# File Scanning", "# Sample File", "# <[EXIT] for Cancel>"; Zeile 4 "Load....VOL" und "1/   1".
- Dann "!!Please, Disk No. n" (Status Cancel/-), geht weiter sobald die Diskette n geladen ist (diskImgs) und mind. 0,9 s vergangen.
- Dann "Now Working n": Samplenamen im Log, Zaehler, Int. sinkt um die Sekunden jedes Samples.
- GERATEN: Einheit des Zaehlers (hier: kumulierte Bloecke), Zeiten/Geschwindigkeit, Verhalten von Cancel in den spaeteren Phasen (Scan: Rechtsklick, Please: Klick), Textzeile "Load...." grau im Dialog.

## Load IMG (Bedienung, Vorgabe des Nutzers)
- Disk-Menü "Load IMG" öffnet sofort den Mac-Dateidialog und wechselt auf die Seite Disk Load (Laufwerk FDD). Das Image erscheint dort als Dateiliste.
- Haken setzen, Load drücken: Ablauf wie beim echten Gerät. Erst beim Load kommen die Sounds in den Speicher/Engine (vorher leer).
- Keine Tasten SaveImg / Eject / DiskLd auf dieser Seite; Tastenreihe = AllOn / --- / Load / OW Off / VolInfo (Screenshot).
- Mehr-Disketten-Satz: fehlt Diskette n, zeigt Load "Please, Disk No. n" und öffnet sofort den Mac-Dateidialog (einmal). Wird die Diskette gewählt, wird sie ergänzt und das Laden geht weiter. Cancel (Klick) bricht ab.

## Select Drive mit "IMG File"
- Disk-Menü: "Load IMG" entfernt. Im Disk Load > Select Drive stehen immer HD0-HD6, ME7, FDD und als letzte Zeile "IMG File". Auswahl von "IMG File" öffnet den Mac-Dateidialog; das Image erscheint als Dateiliste im Laufwerk FDD.
- GERATEN (Screenshot fehlte): Position der Zeile (unter FDD), Dialog 8 px höher (h=128), Scan-Taste 8 px tiefer (y157). Bitte gegen das Gerät/Screenshot prüfen.
- Laufwerkswahl bleibt erhalten: "IMG File" ändert die Auswahl nicht (nur wenn "No Drive" gewählt war, springt es nach dem Öffnen auf FDD). HD-Listen sind leer, solange nicht in den Options eingetragen.
- HD-Laufwerke heißen jetzt "HD0:------------" (kein "Chmielus" mehr); Eintrag "IMG:-File-" im Stil von "FDD:-FloppyDisk-". (Schreibweise von IMG geraten.)
- Fensterregel (wie Select Sample) jetzt auch für Select Drive und die Dialoge Disk Save / Disk Load (Confirmation): alle Textzellen, die Fenster oder Schatten (+8 rechts, +4 unten) berühren, werden komplett blau ausgeblendet (z.B. Dateiname endet bei "STR:Stri", gelber Kopfbalken endet an der Zellgrenze). Cyan-Rahmen von Select Drive oben/unten 2 px.
- "IMG:-File-" ist ein eigenes Laufwerk (Nr. 9) und bleibt nach Auswahl/Import aktiv (rot). Es zeigt die Dateien des importierten Images; FDD ist leer (kein echtes Diskettenlaufwerk). Load ohne Haken auf IMG öffnet wieder den Mac-Dialog (nächstes Image); mit Haken startet der Load-Ablauf.

## Interner Speicher (nach Handbuch: OM Advanced Operation Disk Load, Basic Operation 8-6/8-8)
- Load mit "Clear Internal Memory Before Loading?": Yes = Speicher vorher leeren, No = in den freien Bereich laden (Int. sinkt weiter), Cancel = Abbruch.
- Speicher = eigene Sound-Liste (memVol), unabhängig vom Image im Laufwerk. Mehrere Loads mit No werden angehängt (Samples/Partials/Patches neu nummeriert, appendVolume). Parts (Perform) = Zuordnung des zuletzt geladenen Volumes.
- Perform/Select Sample/Partial-Seiten arbeiten auf dem Speicher (mem()); vor dem ersten Load noch auf dem Image im Laufwerk.
- Wave Memory Full: reicht Int. nicht, steht "Error:Wave Memory Full" im Log, restliche Samples werden unvollständig (stumm) geladen. Grenzen laut Handbuch: 64 Performances, 128 Patches, 255 Partials, 512 Samples (Directory Full) – NOCH NICHT geprüft.
- OFFEN: "Same Name! Overwrite?" (Yes/No/Cancel) und OW-Taste (Overwrite Switch): gleiche Namen werden bisher doppelt angehängt. VolInfo-Taste (Anzahl Sounds im Speicher). Save schreibt Edits nur für die Partials des ersten Volumes zurück.

## Disk Save: Caution "Sound Data Disk" (2 Screenshots)
- Nach Confirmation (Yes) bei einer Diskette mit Sounddaten: Fenster "Confirmation" (T=6, Spalten 4..35, unten y154), rote Leiste "! CAUTION !" (Zeile 8, Sp. 5), weiss "This is Sound Data Disk." / "You will lose all the existing" / "in this Disk." (Zeilen 10-12, Sp. 5; "data" fehlt im Foto, so übernommen), gelb "Are you really sure ?" (Zeile 14, Sp. 9), Buttons Yes x218 / No x331, y132. Dahinter das Working-Bild mit "# File Scanning" usw.
- "Nfiles" im Listenkopf ist rechtsbündig (endet Spalte 8): "1files" beginnt Spalte 3, "26files" Spalte 2.
- Fehler behoben: Beim Öffnen der nächsten Diskette eines Satzes (Merge) wurde der Speicher in der Engine durch das Volume der Diskette ersetzt, dadurch waren die Patches des früher Geladenen weg. Jetzt bleibt der Speicher unverändert; neue Blöcke kommen erst mit dem nächsten Load. Test: Engine spielt Patches beider angehängter Volumes (Patch 0 und 7 / 3 und 10).

## Perform Play: Performance-Nummer (Handbuch Basic 2-6: Performance wechseln mit Value-Rad / Dec / Inc auf der Nummer)
- Performances aller geladenen Volumes werden fortlaufend durchgezählt ([  1], [  2] ...), PG# = Nummer. Jede Performance hat ihre eigene Part-Belegung (perfMaps, aus allen Performance-Records gelesen; beim Anhängen mit Patch-Offset).
- Bedienung wie Standard: linke Taste Dec, rechte Inc, gehalten wiederholt, Mausrad, Status "Dec/Inc", Wechsel geht sofort an die Engine (alte Noten werden abgeschaltet).
- Nach einem Load zeigt Perform Play die erste Performance des zuletzt geladenen Volumes.
- OFFEN: Select-Performance-Liste (Liste öffnen), PG# aus dem Performance-Record (derzeit = Listennummer), Master Level.
- Fehler behoben ("Performances springen hin und her"): Unsere eigenen MIDI-Meldungen (Program Change beim Performance-Wechsel) laufen im Host über midiFeed -> midiHook -> midiIn zurück und haben die Parts erneut umgestellt (gleiche Programmnummern in verschiedenen Volumes / mehrere Parts auf einem Kanal). Jetzt ignoriert midiIn Meldungen, die die Oberfläche selbst gerade sendet (emitMidi + inSend). Test mit simuliertem Rückkanal.

## Volume Information (Taste VolInfo, Screenshot Perform Play)
- Taste 5 (VolInfo) auf Perform Play, Disk Load und Disk Save öffnet das Fenster "Volume Information" (x40, y68, 560 x 68; Titelbalken Cyan Zeile 9 ab Sp. 4; Fensterregel: berührte Textzellen werden ausgeblendet; Schatten +8/+4). Inhalt: Files (gelb, Z.11) Performance/Patch/Partial/Sample (cyan, Z.12-15, Zahlen rechtsbündig bis Sp. 18); Wave Memory (gelb, Sp. 22): Total: 32Mbyte, 363,8sec, Free : x,xsec (= Int. des Speichers). Jeder Klick schliesst (Status Exit/Exit).
- BEOBACHTUNG im Foto (nicht gebaut): Die Statuszeile "Volume[...]" zeigt das zuletzt geladene Volume ("Funk MT Set"), während Performance 1 aus "Rock MLT Set" stammt. Bei uns steht dort noch immer das erste Volume.

## STAND 30.11.2026 (Pause, morgen weiter)
Fertig und getestet (Logik-Tests s760: "all checks passed"): Disk Save komplett (inkl. Sound-Data-Disk-Warnung), Disk Load komplett (Confirmation Yes/No/Cancel, Scanning, Please Disk n mit automatischem Mac-Dialog, Working-Log), IMG:-File- als Laufwerk, interner Speicher mit Anhängen, Wave Memory Full, Performance-Nummern fortlaufend (Dec/Inc/Rad/Halten), MIDI-Rückkanal-Fehler behoben, Volume Information, Fensterregel für Select Drive/Save/Load.
Offen / nächste Schritte:
1. Statuszeile "Volume[...]" soll das zuletzt geladene Volume zeigen (Foto: "Funk MT Set" bei Performance aus "Rock MLT Set").
2. "Same Name! Overwrite?" (Yes/No/Cancel) + OW-Taste; "Directory Full" (64 Perf / 128 Patch / 255 Partial / 512 Sample).
3. Select-Performance-Liste, PG# aus Performance-Record, Master Level.
4. Load-Zähler-Einheit, Cancel-Verhalten in späteren Load-Phasen, Geschwindigkeiten (geraten).
5. Früher offen: Tuning-Offsets Nylon/Rhodes, Bender/Aftertouch/Mod-Routing, Key-Follow/Velocity-Kurven, Disk Delete "Select Target", Boot-Anbindung, ↓↑ in ASCII-Tastatur, editierbare Sampling-Werte, schwarzer Rest links von Select Sample.
Hinweis: Die JUCE-Seite (ScreenEditor usw.) wurde hier nie kompiliert; nur die Logik/Bildschirm-Tests laufen ohne JUCE.

## Schwarzer Rand um den S-760-Bildschirm (Fadenkreuz über den Rand)
- Im S-760-Modus ist das Fenster 16 px (x Skalierung) rundum größer (ScreenComponent::kMargin). Der Mauszeiger (Fadenkreuz, Maße unverändert, transparente Mitte) wird jetzt vom Fenster gezeichnet (ScreenComponent::drawPointer, Ui::externalPointer) und darf in den schwarzen Rand ragen. Im Rand werden keine Klicks/Hover/Rad ausgewertet (Hover wird wie beim Verlassen gelöscht). Das System-Mauszeiger-Symbol ist im S-760-Modus ausgeblendet.
- Beim Wechsel S-550 <-> S-760 ändert sich die Fenstergröße (Editor::redraw setzt setSize). Der Streifen unten (Standalone: nicht vorhanden / im Host) wird um den Rand verschoben (lx(), R).
- NICHT KOMPILIERT (kein JUCE hier): nur die Zeilen-/Pixel-Umrechnung wurde separat geprüft (Rückrechnung stimmt für alle Zeilen -6..205). Bitte beim Build auf Fehler achten.
- Korrektur: Der Mauszeiger (Mitte des Fadenkreuzes) bleibt auf der eigentlichen Oberfläche (wird am Bildrand geklemmt, Klick/Hover/Rad wirken dort am Rand); nur die Arme des Kreuzes ragen in den schwarzen Rand, der reine Kosmetik ist.

## Patch Common (01.12.2026)
- Seite nach Screenshot der echten S-760: Kopfzeile (Patchnummer + Name, Used, PG#), Werte rechtsbündig bis Spalte 19, Slider und Wertelisten in der Information-Spalte, keine Tastenzeile.
- Bedienung wie Standard: links Dec / rechts Inc, gehaltene Taste wiederholt, Mausrad, Slider mit der Maus ziehbar, Patchnummer (Kopfzeile) und PG# ebenfalls per Dec/Inc/Rad. Änderungen gehen sofort in die Engine (Level, Pan, Oktave, Coarse/Fine, Cutoff-Offset); beim Speichern werden sie ins Disk-Image geschrieben (patchCommon).
- Felder (Patch-Record-Byte): PG# 0x10, Pan 0x12, Level 0x13, Priority 0x15, Cutoff 0x16, V-Sens 0x17, Oktave 0x18, Coarse 0x19, Fine 0x1a, Analog Feel 0x1e, Output 0x1f (0-3 = A-D, 4-11 = 1-8, 12 = -P-), Reso 0xef, Attack 0xf8, Release 0xf9, 1Shot 0xfd.
- GERATEN / OFFEN: Farben von Werten und Slidern (Foto gedimmt); die "1" in Zeile 4 (Spalte ~21) nicht dargestellt; Position von "PG#:"; Priority 0 = Off; Wertebereich Pan -31..32; Output Assign, Priority, Analog Feel, Reso/Attack/Release/V-Sens-Offset, 1Shot wirken noch nicht in der Engine; leerer Speicher: Werte nicht editierbar; JUCE-Seite nicht kompiliert.

## Patch Common korrigiert + Patch Control (01.12.2026)
- Nach Screenshots mit echten Daten (Patch 4 der Testdisk): Werte und Slider in Gelb, Slider-Mitte mit Strich, Pan als L15/R15 (0 = "0"), Wertelisten ohne Leerzeichen, Used = Summe der aufgerundeten Sample-Zeiten (1,0sec). Hover einer Zeile: Label+Wert invertiert.
- SMT Ctrl Sel ist signed (-1 = Off, 0 Bend, 1 A.T, 2 Mod, 3 Ctrl) - aus den Disk-Daten (0xff) abgeleitet.
- Patch Control: SMT Sel 0x1b, SMT Sens 0x1c, Ctrl Select 0xf0 (CC-Nummer, Namen nur fuer 2,4,5,7,8,10,11 bekannt), Bend Up/Down 0xe0/0xe1 (0..48, Slider), Matrix Bend/A.T/Mod/Ctrl x 8 Zeilen (Striche = nicht belegt).
- GERATEN: Zuordnung der Ctrl-Spalte (0xf1..0xf7 in Bildschirmreihenfolge, PAN 0xfa..0xfc), Bytes der A.T-Spalte LFO TVF/TVA (laut MIDI-Tabelle), Bereich Ctrl Select 1..95. Die Matrix wirkt noch nicht in der Engine. Patch Split wurde nicht veraendert.

## Patch Split (01.12.2026)
- Jetzt datengetrieben (vorher fester Demo-Inhalt): Kopf wie Patch Common (PG# jetzt Spalte 15), Zeile 7 = gewaehlte Note (Standard C_4) mit Partial-Nummer/-Name, L.P/U.P = zusammenhaengender Bereich dieses Partials, darunter die bis zu 4 Samples (Nummer, Name, aufgerundete Zeit, Key = Original-Key des Samples).
- Tastaturbalken: Gelb = Bereiche der Partials (schwarze Luecke dazwischen), Weiss = kein Partial, Rot + Klammer = Bereich der gewaehlten Note, Cyan-Marke unter der Note.
- Bedienung: Note# (Dec/Inc, Rad, halten), Patchnummer und PG# wie bei Common.
- GERATEN/OFFEN: Type immer "Poly" (Bytes 0x80.. nicht gedeutet); Auswahl der Note per Klick auf die Tastatur nicht umgesetzt; Mehrzeilige Liste, MIDISel/O.W./Set sind nur Anzeige.

## Patch Split: Tastatur (01.12.2026)
- Die Tastatur der Split-Seite ist jetzt dieselbe wie bei Perform/Listen (drawKeyboard): Magenta-Rahmen bei Hover, Cyan-Marke auf der Taste unter der Maus, gelbe Beschriftung "[ Nr Partialname ] [Note]" darunter (nach Screenshot), Klick spielt die Taste (Glissando beim Ziehen). Statuszeile "Point/Sel".
- GERATEN: Rechtsklick = "Sel" setzt die Note# der Seite; Linksklick = "Point" spielt nur die Taste (Bedeutung der echten Tasten nicht bekannt).

## Patch Split: Bedienung nach Handbuch (01.12.2026)
- Quelle: OM Advanced 3-16..3-18 und 6-21..6-23. Felder in Zeile 7: Note#, Partial Name (0 = Off, 1..n), L.P, U.P (L <= U), Type; alle Dec/Inc/Rad/halten. Aenderungen sind "pending" bis F3 Set (wie im Handbuch).
- F1 wechselt MIDISel / MIDISet / MIDIOff; F2 1Key / O.W / Move; F3 "Set" bzw. "SetOff" (wenn Partial = Off) schreibt das Partial in den Bereich. O.W ueberschreibt, Move gibt den alten Bereich des Partials frei, 1Key setzt nur die Note. MIDI-Eingabe: MIDISel = Note# setzen, MIDISet = Partial auf die gespielte Taste splitten, MIDIOff = ignorieren.
- Tastaturbalken: Gelb = Partial-Bereiche, Weiss = leer, Rot = Bereich der Note, Cyan-Klammer = eingestelltes L.P..U.P.
- Split und Assign Type werden beim Speichern ins Image geschrieben (Bytes 0x20.. / 0x80..).
- GERATEN: Zuordnung Assign Type (0 Poly, 1 Mono, 2.. Excl 1..); 1Key setzt nur die Note (Handbuch widerspricht sich: Schritt 5 sagt, L/U gelten auch bei 1Key); F5/F6 (Tastatur scrollen) nicht umgesetzt; Partial-Liste (S1/Dec "List") nicht umgesetzt.

## MIDI-Eingabe auf Split: kurzer Impuls (01.12.2026)
- Ursache: jede Aenderung am Sound (z. B. MIDISet -> Partial setzen) ruft setSound auf, und das hat bisher alle klingenden Noten abgeschnitten.
- Fix (Engine): bei gleichem Sound (gleiche Samplezahl) laufen klingende Noten weiter (alte Daten bleiben bis zum Ende erhalten); nur beim Laden einer anderen Disk werden sie gestoppt. Test ergaenzt.
- Nicht geprueft: ob es bei MIDISel (nur Note# setzen) einen weiteren Grund gibt; wenn der Impuls dort auch kurz ist, bitte melden.

## MIDISet: Note klingt sofort mit neuem Partial (01.12.2026)
- Nach dem Setzen wird die gespielte Note ueber den Bildschirm-Tastatur-Weg (onNote, Kanal des gewaehlten Parts) neu gestartet; das Note-off des Hosts beendet sie. Test ergaenzt.
- GERATEN/OFFEN: War die Taste schon belegt, klingt der erste Anschlag kurz doppelt (altes Partial + neues). Nicht auf dem Mac probiert.

## Partial Quick Sampling + Quick-Sampling-Display (01.12.2026)
- Partial Q-Sampling datengetrieben (Screenshot, Spaltenraster gemessen): Partialnummer/-name (Dec/Inc/Rad; eine Nummer mehr = neues Partial, Standard beim Oeffnen), Used, die 4 Samples (Nr, Name, Zeit, Key), Pitch/TVF/TVA-Werte: Coarse/Fine (Tune des 1. belegten Slots, wirkt auf alle belegten), Filter (tvfMode), Cutoff, Reso, Level, Release (TVA-Zeit 4), Velo (TVA-Kurve) - editierbar wie ueblich. Leeres Partial: alles "-".
- F1 Smpling oeffnet die Sampling-Seite im Quick-Modus: Titel **Sampling**, "Muted", Tabs gedimmt, Exit fuehrt zurueck. Time = laengste moegliche Zeit (freier Speicher / 2 bei Stereo), "Remaining" = Rest (".1sec/ 341.9sec" wie im Screenshot, ohne fuehrende 0).
- Sampling-Seite an den Screenshot angepasst: Werte eine Spalte weiter links (Stereo, C_4, Analog ...), EQ-Spalten, "6.0k", Nummer in Zeile 4 (Spalte 20), LEFT/RIGHT gelb mit Rahmen, Checkbox und 16 Punkte pro Kanal.
- GERATEN/OFFEN: K.F (Pitch Key Follow) und Start/Loop/End/Mode/E.Mode zeigen "-" (nicht in den Daten gedeutet); Quick Edit Display (F3) nicht vorhanden; ECHTES Aufnehmen ist nicht umgesetzt (Start/Ready bleiben Attrappe, keine Audio-Aufnahme, es entsteht kein Sample/Partial); Patch Q-Sampling noch nicht (kein Screenshot).

## S-760 Sampling mit Host-Audio (echte Aufnahme)
- Neu: Source/Screen760/S760Rec.h/.cpp (Recorder + renderChannel, ohne JUCE). Audio-Thread: PluginProcessor::processBlock fuettert `App::rec760` mit dem Stereo-Eingang (Sidechain-Bus, sonst Haupteingang, mit dem Aufnahmepegel-Regler); ohne Eingang Stille. Note-On vom Host = MIDI-Trigger. MonOn schaltet den Eingang auf den Hauptausgang. ScreenEditor setzt `ui760.rec` und `ui760.hostRateHz`; CMakeLists: S760Rec.cpp.
- Sampling-Seite, alle Felder editierbar wie die anderen 760-Seiten (links Dec / rechts Inc, Halten wiederholt, Mausrad): Mode Stereo/Mono, Orig Key A0-C8, Freq 48/44.1/32/24/22.05/16, Time (max. = freier Speicher, Stereo zaehlt doppelt, Rate ist eingerechnet), Pre-Trig .00-.10, Normalize, Input (nur Analog), Type OneWay/Auto/Manual/Prev, Trigger Level/MIDI, Threshold 0-127 (0 = sofort), Digital ATT -12..+24 dB (als Gain), EQ On/Bypass je Kanal H.F 750-18k / H.G +-12 / L.F 16-600 / L.G +-12 (RBJ-Shelving).
- Ablauf nach Handbuch: New (Name) -> Ready (ohne Namen "NEW:Unnamed") -> Start (Level: wartet "Wait Trigger") -> Mark (max. 2) / Stop -> Done: Wellenform (L oben, R unten), Retry (Take verwerfen, neu bereit), Next, FWD/1Shot, Loop (-> Loop&Smoothing). Exit/Seitenwechsel bricht die Aufnahme ab. Stereo = Samples "NAME-L"/"NAME-R".
- Das Sample landet im internen Speicher (Volume, auch ohne Diskette: leeres Volume `blankMem`; wird beim spaeteren Laden eines IMG zum Speicher). Used/Remaining/freie Zeit werden nachgefuehrt, die Engine bekommt es sofort (spielbar ueber ein Partial/Patch).
- Quick Sampling (Partial Q-Sampling, F1): legt zusaetzlich ein Partial an (Stereo: L Slot 1 Pan -32, R Slot 2 Pan +32); Next kehrt zur Seite zurueck und zeigt das neue Partial.
- Geraten / offen: Listen der EQ-Frequenzen, Farben der Pegelpunkte (gruen, letzter rot bei Clipping), Label MonOn/MonOff, Point (Marks werden gezaehlt, aber noch nicht benutzt), Digital-Eingang fehlt, Ready ohne Namen fragt nicht "How about this name?", Speichern der neuen Samples auf Disk (Save) fehlt, Patch-Q-Sampling fehlt, JUCE-Seite (PluginProcessor/ScreenEditor) hier nicht compiliert.
- Tests: s760_test.cpp (Recorder: OneWay/Auto/Manual/Prev/MIDI/Cancel/Marks, renderChannel, Ui-Ablauf, Retry, Quick Sampling) -> "s760: all checks passed".
- Pegelanzeige: leuchtende Punkte jetzt als gruene Bloecke (vorher 3x2 px, kaum von den dunklen zu unterscheiden).
- Pegelanzeige nach Foto: 17 Positionen, belegt = cyan Kaestchen mit dunklem Punkt, leer = nur Punkt, weisses Kaestchen = Spitzenwert (faellt alle 0,5 s um 1).
- Threshold: roter Pfeil ueber dem Pegelkasten (Position = Threshold*16/127), erscheint beim Einstellen, per Maus im Kasten verschiebbar (Ziehen).
- Nach Screenshots der echten 760: Ready ohne Namen -> Dialog "Confirmation / Please set name. / How about this name ? / [NEW:Unnamed] / Yes No" (Yes = Name uebernehmen und bereit, No = ASCII-Tastatur, Esc = zurueck). Armed/Working: Name cyan in Zeile 4 ohne D-Symbol, OneShot-Kasten x506-630 y37-51 (Text Zeile 5), "[ ------------------]" gelb in Zeile 15 (Spalte 9/11/29), Pegelkasten wie in Idle mit rotem Rahmen links (x100-116, y148-180) und rotem Threshold-Pfeil (bei Level-Trigger).
- Nach 6 Screenshots + Handbuch (Sampling Execute display): Wait Trigger: "[Wait Trigger(Level)]" (bzw. (MIDI)) Zeile 15, gruen "[ Mouse Button info ]" Zeile 8 / "Right: Cancel" Zeile 10, Tasten ---/---/Cancel, Titel **Sampling**. Aufnahme: "[ Now Working <animierte Pfeile>]" Zeile 15 (3 Frames), "Mark[--]" Zeile 16 (Stern je Marke, max 2), Titel "Sampling", alle Tasten ---; Mausknopf links = Mark, rechts = Stop (geraten, im Handbuch F2 Mark / F3 Stop). Roter Balken links im Pegelkasten = verstrichene Zeit (fuellt von unten, Handbuch: "time indicator"). Threshold-Pfeil: Position round(Thr*15/127) (127 -> Position 15), erscheint auch bei Hover auf Trigger. Stereo-Namen: Name auf 14 Zeichen aufgefuellt + "-L"/"-R" (im Namensfeld Spalte 20, wie auf dem Screenshot).
- Done-Anzeige nach Screenshot der echten 760: Titel "Sampling" (ohne Sterne), rotes Feld "Sampl" statt Muted, Wellenbox x30-607 y117-191 (gelber 1-px-Rahmen, schwarz innen), nur der L-Kanal (Label -L), Wellenform weiss gefuellt um die Mittellinie y153, gruener 3-px-Balken oben = gewaehlter Bereich [Start-End] (Anfang/Ende des Klangs, Schwelle -30 dB, geraten). Tasten: --- (ohne Marken), Retry, Next, Loop (-> Loop&Smoothing), End (zurueck auf die Sampling-Seite, Name = das gerade aufgenommene Sample). FWD/1Shot nur noch per Klick auf den OneShot-Kasten. Aussteuerung: 8x6-Kaestchen (auf dem gestreckten Schirm quadratisch), belegt = Rahmen ohne Punkt, leer = Punkt, uebersteuert = rotes letztes Kaestchen. Remaining = frei minus Time*Kanaele (stimmt mit dem Screenshot).
- Done: F1 Point (\001Point, Checkbox) nur wenn Marken gesetzt; schaltet gruenen Bereich: 1 Marke Start-End/Start-Mark/Mark-End, 2 Marken Start-End/Start-M1/M1-M2/M2-End (Handbuch). Ohne Marken: --- .
- Wellenform bei Vollaussteuerung: Zeilen 120..188 (Mitte 153, oben x33, unten x35), getestet.
- Aussteuerung: 8 px x 4 Zeilen (Host zeigt 1 x 2,25 -> 8x8 Bildschirm-px = quadratisch), Punkt 2x1. Fadenkreuz: senkrechte Arme 8 Bildschirm-px wie die waagerechten.
- Aussteuerung final: Kaestchen 12 px x 6 Zeilen (=12x12 Bildschirm-px), Fadenkreuz-Arme alle 2 px dick, 8 px lang.
- Kaestchen final 10x5 Zeilen (=10x10 px), Punkt 2x1 exakt mittig.
- Mouse-over: Reiter (oben) und Tasten F1-F5 (unten) werden invertiert (schwarz/weiss), solange kein Menue offen ist.
- Mouse-over nach 14 Screenshots der echten 760: Reiter, Titel-Knoepfe (Pform/Mark/Jump/Com) und Tasten F1-F5 = schwarzer Balken, weisse Schrift; das Fadenkreuz verschwindet dabei (ScreenComponent::hidePointer <- Ui::hidesPointer), auch ueber Eintraegen offener Menues. Pform-Knopf (rote Schrift auf Schwarz) geraten.
- Pform/Sampl-Knopf bei Hover: weisse Schrift auf Rot (invertiert wie Mark/Jump/Com). Aktiver Reiter (Perform) bei Hover: schwarz + weisse Schrift (Screenshot 14.01.40).
- Aktiver Reiter (Perform) bei Hover: rote Schrift auf weiss/grau (Screenshot 14.01.40) = Tausch von Schrift und Hintergrund; bestaetigt Pform-Knopf: weisse Schrift auf rot.
- Sampling Idle: Reiter schwarz (Screenshot 14.15.59); cyan nur ausserhalb von Idle (Armed/Working/Done).
- Armed-Screenshot 14.19: Mark/Jump/Com cyan (grau, ohne Hover) waehrend Sampling nicht Idle; Reiter cyan.
- Cyane/graue (---) Menueintraege, Tasten und Reiter: kein Mouse-over, Fadenkreuz bleibt sichtbar.
- Sampling Idle (Screenshots 14.27-14.30): Titel 'Sampling' ohne Sterne (Sterne nur in Wait Trigger); Nummer [37] weiss (nicht cyan); Dateisymbol (cyan): Hover = Rahmen + gefuellt, Status 'List/Name', Klick oeffnet Select Sample (wie Taste New); Hover ueber Namenszeile: grauer Balken, blaue Schrift, Status 'Dec/Inc' (Dec/Inc selbst noch ohne Funktion).
- Namenszeile (Sampling Idle): linke Taste = Dec, rechte = Inc, Mausrad und Halten wiederholen; steppt durch die Samples [1..n] bis zum freien Platz [n+1]; zeigt Nummer + Name des gewaehlten Samples. Klick auf den Namen oeffnet nicht mehr die ASCII-Tastatur. Aufnahme haengt weiterhin immer neu an (Ueberschreiben des gewaehlten Samples noch offen).
- Statuszeilen 'A/B' = linke/rechte Maustaste: List/Name auf dem Dateisymbol: links = Select Sample Liste, rechts = Name (ASCII-Tastatur).
- Leerer Name-Manager (Screenshots 14.43/14.44): alle 512 Positionen erreichbar (Dec/Inc und Select Sample Liste 1..512); leere Position: Nummer, '-', ':', Nummer rechtsbuendig Spalte 19-21, Time 0,0, Key C_4; rote Zeile = aktuelles Ziel. Klick auf leere Zeile waehlt Platz + ASCII-Tastatur 'NEW:Unnamed'. Idle-Tasten: New, MonOn, Ready, ---, --- (Exit nur bei Quick Sampling). Feld-Highlight nur bei Hover (nicht mehr 'zuletzt bearbeitet'). Aufnahme haengt weiterhin hinten an (Platz-Zuordnung offen).
- Aufnahme auf gewaehlte Position: Ziel = Dec/Inc-Position (sonst erste freie); Stereo belegt Position und die naechste (L/R). Luecken werden mit leeren Samples aufgefuellt (Engine ueberspringt sie). Belegte Position wird ueberschrieben (Speicher des alten Samples wird frei, Retry stellt das alte Sample wieder her). Retry nimmt wieder auf dieselbe Position auf; Next/End setzen das Ziel auf den freien Platz zurueck. Quick Sampling-Partial zeigt auf die gewaehlte Position. Overwrite-Rueckfrage der echten 760 unbekannt (keine).

## Perform Play: Patch-Manager (Select Patch)
- Cyan D-Symbol vor jeder Part-Zeile (Spalte 0, Zeilen 7..): Mouse over = Rahmen + gefuellte Symbolflaeche (Fadenkreuz weg), Status "List/Name". Linksklick oeffnet "Select Patch", Rechtsklick oeffnet die ASCII-Tastatur auf dem Patchnamen des Parts (Return benennt den Patch um).
- Fenster wie Select Sample: Titel "Select Patch", "<Target> Part # n", Spalten No. / Name / Time / PG#, 13 Zeilen, Buttons Off, SortABC, SortPG#, Renum. Oben rechts heisst der rote Titel-Button "Patch" (statt "Pform"), Tabs/Mark/Jump/Com cyan, Status "Exit/Exit" (ueber einer Zeile "Sel/Name", nach Handbuch).
- Linksklick auf eine belegte Zeile = Sel (Patch geht an den Part, Fenster zu), Rechtsklick = Name. Off = Part auf Off. SortABC / SortPG# sortieren (nochmal klicken = zurueck). Renum schreibt die Programmnummern = Listenposition. Klick ausserhalb / Esc schliesst.
- GERATEN: 128 Positionen (Platz im Disk-Image), Time = Summe der vom Patch benutzten Samples (jedes einmal), PG# = Programmnummer + 1, leere Zeilen wie im Screenshot (- / : / Nummer / 0,0 / Nummer), Symbol-Fuellung gruen (aus dem Foto), Verhalten von Renum / Klick auf leere Zeile.
- Symbol-Hover korrigiert: ganze Zelle 16x8 cyan (Rand 2 px / 1 Zeile), innen blau, gruener Kern 7x3 mit Ecke oben rechts.
- Symbol-Hover nach Foto (15:15): ganze Zelle cyan-Rahmen (2 px / 1 Zeile), schwarzes Feld, darin Dokument cyan mit gruenem Inneren und abgeschnittener Ecke; gilt fuer Part-Symbole und Sample-Symbol. Zeichensatz (OS-Tabelle 0x89400) enthaelt dieses Symbol nicht (nur Checkbox 0x0c/0x95-0x97), daher eigene Zeichnung.
- Symbol-Hover: Dokument innen cyan gefuellt (kein Gruen, Palette).
- Symbol-Hover: Ring = Hintergrundblau (nicht schwarz), abgeknabberte Ecke oben rechts am Dokument.
- Symbol-Hover: aussen rechts oben ein Block (4 px x 2 Zeilen) abgeschnitten.
- Symbol-Hover exakt nach Zeichnung des Users (15:33): Rahmen 2px/1 Zeile, blauer Ring, Dokument 8x4 cyan, Ecke oben rechts (2px,1 Zeile), Ring oben rechts mit 2px Rahmenfarbe angeknabbert.
- Hover-Symbol: Rahmenzeilen oben/unten 2 px statt 3 px (Screen::setThin, ScreenComponent zeichnet Randzeilen dann 2 px).
- Dokument-Symbol (Glyph 4) eine Spalte (2 px) nach links (x 2..13), damit es zum Hover-Rahmen (x 0..15) passt.
- Normales Dokument-Symbol = invertierte Hover-Zeichnung (Ring cyan x2..13, Zeilen 1-6, Ecke oben rechts angeknabbert).
- Dokument-Symbole fest im Zeichensatz: Source/Screen760/FontS760Sym.inc (Code 0x04 normal, 0x7f Mouse-over mit Rahmen/gefuelltem Dokument; Bild identisch zu vorher). Mouse-over: Zeilen oben/unten dünn (Screen::setThin).

## Perform Q-Sampling (F1 Q-Samp auf Perform Play 1)
- Neue Seite "PerfQS" (Titel "Perform Q-Sampling"): Texte/Rahmen aus dem OS-Record 0x98ea2 (Tools: s760_os_export.py erkennt jetzt auch den Header mit 0x03 statt 0xff, s760_os_gen.py hat PerfQS), dynamische Teile (Part/Ch, Note-Zeile, Werte "-", Tastatur mit cyan Linie, rotem Bereichsbalken und Note-Marker) nach Foto.
- Tasten: F1 Smpling (Sampling-Seite, Quick Sampling), F2 MoveSet (noch ohne Funktion), F3 MIDISel/MIDIOff (Haekchen), F4 ---, F5 Exit (zurueck zur Play-Seite). Statuszeile im neutralen Bereich "--/MIDISel" (Foto), lange Statustexte mit 14 px pro Zeichen.
- Noch NICHT: Part/Note/Partial/Key-Point/Typ aendern, MoveSet, automatisches Anlegen von Sample/Partial/Patch nach der Aufnahme, Split- und Quick-Edit-Seite (Screenshots fehlen).
- Perform Q-Sampling: Farben nach Foto gemessen: Werte, Part/Ch, Notenzeile, L.P/U.P/Type weiss (nicht gelb/cyan), Labels gelb, Start/Used/E.Mode cyan.
- REGEL (Foto 02.12.): Text auf gelben und cyan Baendern ist BLAU (Hintergrundfarbe, 'reversed'), nicht schwarz. Gilt fuer alle Baender/Kaesten (OS-Seiten, Play-Kopfzeile, Select Sample/Patch, Disk-Seiten, Perform EQ...). Weisse Balken (Titelzeile, Tasten) bleiben schwarz.
- PerfQS: Taste-Label "MIDISel" mit Einzelglyphen-Kerning nach Screenshot (Origins 0,14,26,40,50,64,80,96); MIDIOff nutzt dasselbe Raster (Schätzung).
- PerfQS: MIDISel (Taste + Kopfzeile --/MIDISel) proportional nach Foto-Messung, D 12 px schmal; Exit 17 px eingerückt.
- MIDISel-D ohne Serifen (12 px).
- PerfQS mit Disk-Daten: Patch des Parts, Partial unter der Note (Name, Range, Typ), Pitch/TVF/TVA, Start/Loop/End = susS/susE, Mode, Orig Key, Tastaturbalken gelb/rot, Used = je Sample auf 0,1 s aufgerundet (2,4sec wie Foto). Geraten: K.F 'Norm', Velo '<curve>,/', E.Mode 'Mono', Mode nur Forward/OneShot, Header 'Execute/-' nicht umgesetzt.
- PerfQS: Haupt-Tabs (Perform..System) cyan und nicht anwählbar (tabAt liefert -1).
- Sampling Loop (F4 'Loop' auf PerfQS): neue Seite drawQsLoop nach Foto (Sample-Name/Orig Key/Rate aus Disk, Start/Loop/End/R-Loop aus susS/susE/relS/words-1, Wellenform aus pcm, gelbe Graphrahmen, rechts Fast/Point/X/Y/L). Hauptmenü grau/nicht anwählbar, Exit -> PerfQS. Geraten: Fine/Tune=0, Trun/KeyStr/L.Unlk ohne Funktion, Werte-Bearbeitung fehlt. Bugfix: kurzer Status (z.B. Open/---) wurde nicht mehr gezeichnet (else lag im Kommentar).
- Sampling Loop (PerfQS F4) fertig nach Handbuch 3-48/3-66: Start/Loop/End/R-Loop/R-End editierbar (links Dec, rechts Inc, halten, Rad), ST&LP (Label Start klicken), L.Lock (F3), Key-On-Mode (F2), Trun (F1), Mode (7 Loop-Modi, Code=Listenposition geraten ausser Forward 0/OneShot 2), Fine/Tune, Graph Point/Loop/R-Loop, Zoom X/Y/Move.L, Klick auf Übersicht/Wellenstreifen setzt Punkt (Status Point/---), * = Nulldurchgangssuche (geraten). Nicht umgesetzt: Rückschreiben auf Disk-Image, Engine nutzt Start/Fine/Tune/Fwd+R/Alt/Rev nicht, Key-On-Mode ohne Klangwirkung.
- Engine: alle 7 Loop-Modi (Forward, Fwd+R, OneShot, Fwd+One, Alt, RevOne, Rev) nach Handbuch p.3-68, Start, Loop-Fine, Loop-/R-Loop-Tune, Key-On-Mode (KeyLp/KeyEnd/KeyR-L/KeyR-E) wirken auf den Klang. Aenderungen bleiben im Speicher, Disk nur ueber Save-Menue (nichts zurueckgeschrieben). Geraten: Modus-Codes 1,3,4,5,6; Verhalten bei Note-off von Alt/Rev/Fwd+R aus dem Handbuchtext gedeutet.

## Sampling Loop: Grafik nach Foto neu vermessen (02.12.)
- Rahmen/Linien sind 1 px: grau = White, oliv = Yellow. Uebersicht x30..494 / y113..125 (oben Yellow, sonst White; Hover = alles Magenta), Balken y114..116 Cyan (x33..442), Schleifen-Umriss y118..120, Release-Marke 2x3 bei relS, ab x443 schwarz.
- Wellenstreifen y127..152 (grau aussen, oliv Doppellinie y130-131), Mittellinie y141, Welle +-9 px; Markierung (Cyan, Welle Blau) = angezeigter Ausschnitt.
- Detail y158..190, Klammer y154..157 (x46..474), Balken x44..46 und x478..480, Linie x474; Welle als duenne Linie um y174.
- Pfeile jetzt aus dem ROM-Zeichensatz (Code 0x93).
- OFFEN/geraten: roter Strich im Streifen (Foto 2, x400), gruener Streifen x474..477 (nur bei qlSel==2 gezeichnet), Foto 1 zeigt X/Y/L als "---" und leeres Detail (Bedingung unbekannt), Mitte des Ausschnitts (Foto 2: bei Loop End, obwohl Start gewaehlt), Detail-Wellenform stimmt nicht mit den Daten ueberein (Massstab/Fenster unklar).
- Hover-Zonen Sampling Loop (aus 9 Fotos vermessen, Status + violetter Rahmen): Uebersicht x30-494/y113-125 "Point/---"; Streifen oben y127-130 "Play/Hold"; Streifen y131-152 "Mark/Area"; Streifen-Box x10-24 "Play/Hold"; Klammer x46-474/y154-157 "Play/Hold"; Detail x46-474/y158-190 "Mark/Set"; Seitenboxen x30-44 und x480-494 "<- / ->"; Detail-Box x10-24 "Play/---". Funktionen dahinter noch nicht belegt (nur Anzeige).
- Roter Strich = Mausposition im Detail-Graph (Foto): bleibt nach Verlassen stehen, im Streifen und im Detail (nur wenn im Fenster) gezeichnet (qlTime). Fensterbreite/-mitte des Streifens bleiben ungeklaert (Foto 3 zeigt anderes Fenster als Foto 2).
- Strip: rechte Maustaste ziehen markiert einen Bereich (cyan), der im Detail-Graph ueber die ganze Breite gezeigt wird (qlHas/qlAa/qlAb). Linke Taste im Streifen setzt weiter den Punkt (Mark: Funktion geraten). Zuruecksetzen beim Betreten der Seite.
- 02.12. Zip: Sampling Loop Grafik neu nach Foto, Hover-Zonen, roter Positionsstrich, Bereich mit rechter Maustaste (Welle rot beim Ziehen, blau danach).
- 02.12. spaeter: Uebersicht nach Foto: oberer Balken Start..R-Loop-Start, unterer Balken R-Loop-Start..R-End, dahinter schwarz (gleicher Massstab wie Streifen). Klick auf Uebersicht haengte (Engine bei jedem Schritt neu gesetzt) -> nur noch einmal am Ende. Hover Streifen markiert Uebersicht nicht mehr. Roter Strich 2 px. X-Symbol aus ROM-Pfeilen (0x91/0x93). Offen: Foto zeigt Schleifen-Umriss bis x198 bei End 6491 (erwartet 250).
- 02.12. X-Zoom: Symbol = zwei klickbare Pfeilpaare (links = raus, rechts = rein), Stufen 427/1152/2304/4608/Max (aus Fotos: 424, 1160, 2366 Samples). Offen: Zeile 'Fast' vs 'Norm1' und L '---' bei Max (Foto) nicht eingebaut.
- 02.12. EINSTELLUNG gemerkt: Rahmen der Wellenboxen (Sampling Loop) mit senkrechten Linien 2 px, keine Linie auf Randzeilen (y%8 = 0/7), alle Rahmen Yellow. Sicherung: /home/claude/S760Ui_rahmen2px.cpp.bak (Keyboard-Rahmen unten auf Zeile 182). Alternative (1 px) nur als Bild geprueft.

- Q-Samp/Sampling Loop: Rahmen der Wellenform-Boxen als Haarlinien (1 px Fenster-Höhe 2 px, Vertikale 1 logisch). Screen::setHair/hairSide, ScreenComponent::paint teilt die Zeile in zwei Hälften. Doppellinie y130/131 bleibt voll. (JUCE-Teil nicht kompiliert.)

- Q-Samp/Sampling Loop: endgültig die 2-px-Variante (alle Rahmenlinien im Fenster 4 px, Vertikale 2 logisch). Haarlinien-Funktion (Screen::setHair, ScreenComponent) bleibt im Code, wird aber nicht benutzt.

## REGELN für neue Boxen und Rahmen (S-760-Modus, Stand 02.12.2026)
- Maßstab: logischer Schirm 640x200; im App-Fenster x ×2, jede logische Zeile 4 px (6 px bei y%8 in {0,7}). Vorschau immer so rechnen (Gesamtbild 1280x900), nie verzerrt.
- Nur Palette: Black, Blue, Green, Cyan, Red, Magenta, Yellow, White. Fotos/Screenshots des Originals sind die Referenz.
- Rahmenfarbe ist NICHT überall Gelb: Gelb gilt nur für die Wellenform-Boxen im Sampling-Loop-Menü (Q-Samp > Loop). Alle anderen Boxen/Seiten: Farbe immer nach Foto/Original bestimmen, nicht verallgemeinern.
- Linienstärke: Horizontale = 1 logische Zeile (4 px im Fenster); Vertikale = 2 logische px (4 px im Fenster), damit alles gleich dick wirkt. Referenz: schwarzer Keyboard-Rahmen (oben/unten gleich dick, Unterkante auf Zeile 182).
- Keine Linien auf Randzeilen (y%8 in {0,7}); Rahmen so legen, dass sie auf normalen Zeilen liegen. Ausnahme-Doppellinie Strip y130/131 bleibt voll dick.
- Text darf Ränder/Rahmen nicht berühren.
- Pfeile/Symbole aus dem ROM-Zeichensatz (0x91 links, 0x93 rechts, 0x94 unten, 0x92 oben), nicht selbst zeichnen.
- Hover: Zonentabelle kQlZ (Zone + Rahmen + Statustext); Hover-Rahmen Magenta, gleiche Linienstärke; je Zone nur die eigene Box markieren (obere Box nicht mitmarkieren).
- Felder: STANDARD-Edit (links = Dec, rechts = Inc, Halten wiederholt, Mausrad). Bei Paaren wirkt die Maustaste, nicht die Position.
- Optional vorhanden: Screen::setHair (Haarlinien, 2 px im Fenster) + ScreenComponent-Unterstützung, derzeit ungenutzt.
- Nach jeder Änderung: Test (Tests/s760_test.cpp) muss "all checks passed" melden; Vorschau im App-Maßstab prüfen; geratene Dinge als Vermutung kennzeichnen.

## S-550 UTIL-Sampling: Aussteuerungsanzeige nach Fotos (03.12.)
- Vermessen an 2 Fotos (Bildschirm x1.40, y1.675 gegen logisch): Box x32-608/y360-419; "Level" 4 px weiter links, y-Mitte 389; 17 Ticks (x154+16i, y375, 1x5, ab i=13 rot); Blöcke 14x8 bei x156+16i, y386, max 16 Stück, ab 14. Block rot (3 rote, wie die roten Ticks; so vom User gewünscht 03.12.); Schwellen-Marker Haus-Form 10x12 nach Zeichnung des Users (2 Zeilen 2 breit, 2 Zeilen 6 breit, 8 Zeilen 10 breit) (x-Mitte 163+tx, y402); "over" rot bei x469 wenn Vollaussteuerung.
- GERATEN: einzelner roter Block im Foto 1 = Peak-Hold (hält 0,8 s, fällt dann blockweise); "over" = Level erreicht 16 Blöcke; Skala 48 dB über 16 Blöcke. Box-Farbe im Foto bläulich-hell (205,221,234), wir bleiben bei White.
- Schwellen-Ziehen: Mitte jetzt x163 (gx/gy angepasst). JUCE-Teil/Plugin nicht auf dem Mac getestet.
- Farben der Pegelanzeige bleiben wie festgelegt (Ink für Blöcke/Marker); KEINE Farbänderungen ohne Auftrag.

## S-760 Startscreen "System Initialize" (03.12., Foto 01.12. 14:42)
- Ui::drawBoot Stufe 1 neu nach Foto: Logo "Roland DIGITAL SAMPLER" + "S-760" (gelb, unterstrichen, Schatten) als Pixelbild aus dem Foto abgetastet (Source/Screen760/FontS760Boot.inc, x159-483, y9-51); leerer Fortschrittsrahmen Cyan x9-629/y68-114 (1 px); Magenta "System Initialize in progress" (Zeile 17, Spalte 6); Gelb "Controller [Mouse+CRT] SCSI ID [7]" (Zeile 20, Spalte 3).
- Boot-Stufen jetzt: 1 Initialize, 2 Splash (System Loading), 3 Wave Memory; Klick = weiter. Noch NICHT automatisch beim Start/bei Change SYS verdrahtet.
- Unsicher: Logo-Buchstaben aus unscharfem Videofoto (Kanten ca. +-1 px), Schattenform, Logo-Grau als White. Fortschrittsbalken im Rahmen (Aussehen waehrend des Ladens) unbekannt, Rahmen leer wie im Foto.
- 03.12.: Roland-DIGITAL-SAMPLER-Logo aus dem Startscreen entfernt (Zeilen y9-32 im Pixelbild leer), S-760-Logo bleibt; weiterer Umbau folgt.
- 03.12.: Startscreen-Titel jetzt S-MULATOR (ROM-Buchstaben 16x16, gelb, schwarzer Schatten, unterstrichen, mittig; Screen::glyphRows jetzt public). S-760-Logo entfernt.
- 03.12.: Startscreen: vier Auswahlzeilen in der Cyan-Box nach Vorlage des Users: '[' Leerzeichen 17 Striche Leerzeichen ']' (21 Zellen, Cyan), Zeilenabstand 8 px ab y75, waagerecht mittig (x152) - Position geraten.
- 03.12.: Startscreen Zeile 1 '[ S-550 S-MULATOR ]', Zeile 2 '[ S-760 S-MULATOR ]' (Software-Name = S-MULATOR angenommen), Zeilen 3/4 leer. Auswahl noch ohne Funktion.
- 03.12.: Startscreen-Zeilen: '[ S-550 Ver. 1.00 ]' (Nummer 1.00 GERATEN, wie 'S-550 System Ver. 1.00' auf der Disk-Seite) und '[ S-760 Ver. 2.24 ]' (System Disk v2.24 des echten S-760).
- 03.12.: Startscreen: Eintraege Gelb, Mouse-over Rot, Klick auf S-760 = sofort Perform-Play-Seite, Klick auf S-550 = Umschalten auf S-550-Bildschirm (Ui::onSystem, ScreenEditor: showSystem). Klick ausserhalb/leere Zeilen ohne Wirkung. Programmstart zeigt jetzt den Startscreen (ScreenEditor-Konstruktor: startBoot + sys760=true) - JUCE-Teil NICHT kompiliert. Alte Boot-Stufen 2/3 nur noch ueber startBoot-Klickfolge erreichbar (nicht mehr benutzt).
- 03.12.: Startscreen: nur der Eintragstext wird gelb/rot, die Klammern bleiben Cyan.
- 03.12.: Startscreen-Titel = Schriftzug S-MULATOR vom User (Pixelbild 76x16, je Pixel 4x1 logisch (Fenster 2:1 wie die Vorlage), 304 px breit, mittig x168/y32, Gelb mit schwarzem Schatten (Schatten geraten wie beim echten Logo), Unterstreichung ist im Bild enthalten). FontS760Boot.inc enthaelt jetzt dieses Bild.
- 03.12.: Titel S-MULATOR: nur das grosse S (Spalten 0-11) Gelb, restliche Schrift und Unterstreichung Weiss.

## 03.12.2026 – S-760 Sample > Truncate (Seite, leerer Zustand)
- drawTruncate nach Foto gebaut: Kopf wie Sampling, From/To-Zeilen mit Pfeilen und "---", [New Length: --- sec], Übersicht, Streifen mit Doppellinie, linke Boxen, Detailfenster mit Klammer/Balken, rechtes Panel (X/Y/L), W.Graph-Rahmen; Tasten: ---, ---, ---, Recover, Exec.
- Geraten/offen: Farben der "---" im rechten Panel, Marker in der Übersicht, Tastenbeschriftung mit geladenem Sample. Funktionen (From/To/Fade, Exec, Recover, New Length, Wellen) noch NICHT gebaut.
- 03.12.: Truncate-Boxen (Übersicht, Streifen+Doppellinie, Zoombox, Detailfenster, Klammer, Balken) jetzt identisch mit Sampling Loop (gleiche Koordinaten, Regel: Boxen immer gleich).
- 03.12.: Truncate W.Graph-Box = Screen::frame (wie Loop-Mode-Box der Sampling-Seite). REGEL: Sampling-Seite ist ab jetzt die Referenz fuer Boxen/Linienstaerken.
- 03.12.: Truncate Farben: Kopf '[ n]' komplett Weiss (Klammern+Zahl), Striche bei X/Y/L Weiss (nach User).
- 03.12.: Truncate: Striche in der gelben Klammer (Zeile 16) Weiss.
- 03.12.: Taste 'Exec' mittig im Softkey (Truncate; gilt fuer jede Seite mit Label Exec).

## 03.12.2026 – S-760 Sample > Loop&Smoothing (nach Foto, leerer Slot)
- Seite zeichnet jetzt mit drawQsLoop (gleiche Boxen wie Sampling Loop); Ui::drawQsLoop unterscheidet qsLoop (Perf Q-Sampling) und Sample-Menue. Leerer Slot: Kopf wie Sampling (D cyan, "[ n]" weiss, "-  : n"), Length/Rate/Orig Key mit Strichen cyan, Werte "-" (Mode "-------"), Zeilen Loop-Smoothing/R-Loop-Smoothing/Length gelb, rechts "---" in Klammern (cyan), W.Graph-Box (frame), Tasten ---,---,---,Recover,Exec. Keine Mittellinie/Balken im leeren Zustand.
- GERATEN/OFFEN: Darstellung mit geladenem Sample (Tastenbeschriftung, Smoothing-Werte "1"), Bearbeiten (Hover/Edit gilt nur im qsLoop-Modus) noch nicht fuer das Sample-Menue verdrahtet.
- 03.12.: Loop&Smoothing (Sample-Menue) Wellenboxen nach Foto anders als Sampling Loop: Uebersicht 113-124, dicke Linie (2 Zeilen) 125-126, leere Box 127-131 (unten Linie 132), Wellenstreifen Linie 134 .. 153 mit dicker Linie 138-139, Zoombox 139-153; Foto hatte Linien auf 135 und 152 (Randzeilen) -> nach Regel auf 134 bzw. 153 verschoben. Detail-Teil (Klammer 155/157, Rahmen 158-190) wie Sampling Loop. Nur bei !qsLoop; Wellen/Mittellinie im Streifen nur im qsLoop-Modus (Sample-Menue mit geladenem Sample: Streifeninhalt noch nicht gebaut).

## 03.12.2026 – Loop&Smoothing (Sample-Menue) Funktionen
- Handbuch (Advanced Operation p.3-48..3-50): Loop-Parameter Start/Loop/End/R-Loop/End + Mode/Fine/Tune, F1 Stereo/Mono, F2 Key On Mode (KeyStr/KeyLp/KeyEnd/KeyR-L/KeyR-E), F3 L.Lock/Unlk, "*" = Punkte automatisch suchen, Loop-/R-Loop-Smoothing Length (Ueberblendung von Loop Start/End). Recover (Handbuch p.3-?) = Zustand vor dem Befehl wiederherstellen.
- Eingebaut: Seite nutzt jetzt dieselbe Bearbeitung wie Sampling Loop (loopSample(): Sample-Menue = gewaehlter Slot, qsLoop = Q-Sampling-Note): Werte per Links=Dec/Rechts=Inc/Halten/Mausrad, Mode/Fine/Tune, "*"-Suche, L.Lock, Key On Mode (F2), Klick in Uebersicht/Streifen setzt Punkt, rechte Taste im Streifen markiert Bereich, Zoom/Graph-Felder rechts, Hover-Zonen (eigene Tabelle kQlZn fuer die neuen Boxen), Wellenform im neuen Streifen (Zeilen 140-152, Mitte 146), Smoothing-Length-Felder (Zeile 13, ids 60/61, Bereich 1..4095 GERATEN), F5 Exec = Smoothing (Crossfade Loop-Ende -> Daten vor Loop-Start, auch Release Loop; Algorithmus GERATEN), F4 Recover = Wave vor Exec zurueck. Sample-Symbol/Name: Select-Sample-Liste und Dec/Inc wie auf der Sampling-Seite. Beim Verlassen der Seite Key-On-Mode zurueck auf normal.
- Smp: neue Felder loopSm/relSm (nicht auf dem Disk-Image).
- OFFEN/GERATEN: F1 Stereo/Mono (keine Stereo-Info im Sample -> ohne Funktion), Smoothing-Bereich/-Einheit, Exec-Algorithmus, Tastenbelegung F4/F5 (nur Foto: Recover/Exec), "Mode"-Feld "-------" wird nur im leeren Zustand gezeigt; Werte werden nicht auf Disk geschrieben (nur Save-Menue).

## Stand 03.12.2026 Abend (Zip Build 15:46 + dieser Nachtrag)
- Heute fertig: S-550 Pegelanzeige, S-760 Startscreen (S-MULATOR), Truncate-Seite (nur Optik, leer), Loop&Smoothing (Optik + Funktionen).
- Morgen: Truncate-Funktionen (From/To/Fade, F1 Set, F2 Key On, Exec/Recover, New Length, Wellen); Loop&Smoothing am echten Geraet/Foto pruefen (Smoothing-Bereich, Exec, F1 Stereo/Mono); JUCE-Teil (ScreenEditor) auf dem Mac kompilieren; echte S-550-Versionsnummer fuer Startscreen.
- Regeln: Sampling-Seite = Referenz fuer Boxen/Linien; keine Farbaenderungen ohne Auftrag; Loop&Smoothing hat eigene Wellenboxen (nur dort).

## 05.12.2026 – Pixelraster-Vergleich mit S-750 Screenshots
- Zwei Screenshots S-750 ("Play Page1"): Dither-Hintergrund per FFT vermessen: Schachbrett Blau/Schwarz, Periode 8,90 x 8,36 Screenshot-Pixel = 2 Bildpunkte -> Bildpunkt 4,45 x 4,18 px; Inhalt ~1402 x 829 px = 315-320 x 198-200 Punkte, 40x25 Zeichen a 8x8 => S-750 natives Raster 320x200 (wie S-760: unser 640x200 = 320x200 mit verdoppelten Spalten).
- Echter S-760 Screenshot (cmp_s760_ascii.png, 29.11.) hat dieselbe Periode: horizontal 8 px (App-Raster) = 4 logische px, vertikal 2 Zeilen. Unser Dither (Screen::dither) war ((x+y)&1) auf logischen px = horizontal doppelt so fein. Korrigiert: (((x>>1)+y)&1) = Schachbrett auf nativen Bildpunkten (2 logische px breit). Gilt fuer alle gedither­ten Flaechen (Menues, ASCII Keyboard, Select Sample, Fenster). Phase (welcher Punkt zuerst) ungeprueft.
- 05.12.: S-760 Fenster jetzt 640x400 (x scale): JEDE Quellzeile exakt 2 px (vorher 2/3 px, 450 hoch), alle Bildpunkte gleich gross und quadratisch (natives Pixel 2x2 px), wie im S-750/S-760 Screenshot (4,45x4,18 ~ quadratisch). ScreenComponent: updateSize/toScreenPixel/rowTop/rowHeight/paint vereinfacht; Thin-/Hair-Zeilen-Zweige entfernt. Backup alt: /tmp/w/ScreenComponent_vor_gleichmaessig.cpp.bak. UNKOMPILIERT (JUCE). Vorschau-Regel nun: x*2, jede Zeile 4 px -> 1280x800. Die Regel "keine Linien auf Randzeilen y%8=0/7" ist damit hinfaellig (bleibt in Positionen stehen).
- 05.12.: Loop&Smoothing (Sample-Menue) Linien auf Foto-Positionen zurueck (quadratisches Raster, keine Randzeilen-Verschiebung): Box B unten 133, Streifen 135-152, Zoombox 139-152, Klammer oben 154; Zonen kQlZn angepasst; Wellenfeld 140-151. Truncate/Sampling Loop unveraendert.
- 05.12.: S-760 Blue (nur S-760!) von 0x1a3cff auf 0x3000fc (48/0/252, gemessen am S-750 Screenshot, flaches Blau im Tastaturfeld). S-550 unveraendert (auf Anweisung).
- 05.12.: S-760 Gelb 0xffe629 -> 0xfaff25 (250/255/37), Cyan 0x3de0ff -> 0x4efffe (78/255/254), gemessen an den S-750 Screenshots (Kern der Schriftstriche). Nur S-760.
- 05.12.: Ziffernpaare bei langen Zahlenwerten (Loop&Smoothing + Sampling Loop): Zeiger markiert von rechts je 2 Stellen (12066: 66 | 20 | 1), Klick links/rechts, Halten, Mausrad aendern um 1 / 100 / 10000 (Ui::qlGroup, qlEdit(id,dir,step)). Gilt fuer Start/Loop/End/R-Loop/End, Fine (3 Stellen) und Smoothing Length; Werte mit <= 2 Stellen wie bisher ganzes Feld.
- 05.12. REGEL Zahlenwerte: Lange Zahlenwerte (ab 3 Stellen, wo es Sinn macht) werden von rechts in 2er-Gruppen bedient: Zeiger markiert die Gruppe (66 | 20 | 1), Klick links = Dec, rechts = Inc, Halten, Mausrad; Schritt 1 / 100 / 10000. Umgesetzt: Loop-Punkte, Fine, Smoothing Length (Ui::qlGroup) und Samplenummer "[ n]" (Ui::smpNumGroup, Seiten Sampling / Loop&Smoothing / Truncate; Hover-Hervorhebung smpNumHover). Neue Seiten (Truncate From/To usw.) sollen dieselbe Bedienung nutzen. Nicht sinnvoll (nicht umgesetzt): Werte 0-127 (Lev, Cutoff ...), Tune/Pan, Listenwerte (EQ-Frequenzen).
- 05.12.: Mauszeiger-Kreuz wird ausgeblendet, solange ein Zahlenfeld / eine Ziffern-Gruppe (Loop-Seiten, Samplenummer) unter dem Zeiger markiert ist bzw. veraendert wird (Ui::hidesPointer).

## REGEL Bildpunkte (05.12.2026, ersetzt die Zeilen-/Randzeilen-Regeln oben)
- Natives Raster 320x200: 1 Bildpunkt = 2 logische Spalten x 1 Zeile. Fenster 1280x800 (x2), jede Zeile 4 px, alle Bildpunkte gleich gross. KEINE halben Bildpunkte: Screen::fill rundet Anfang/Ende auf gerade Spalten (ungerade Kante -> naechste gerade; min. 2 breit). Wellenformen, Hover-Felder, Diagonalen (Bresenham auf Bildpunkten), Dither (Schachbrett auf Bildpunkten) arbeiten in 2er-Spalten. Randzeilen-Regel (y%8) und 6-px-Zeilen entfallen.
- Pruefung: Spaltenpaare (2k,2k+1) muessen in jeder Zeile gleich sein (Python-Check ueber die Test-Dumps). Offen: s760_boot2/3 (alte Boot-Stufen, Logo-Pixelbild) und ein kleines Detail in diskmenu10 (8 px bei x576, y70-71) haben noch halbe Punkte.
- 05.12.: Play-Seite: Notenbereichs-Balken (gelb/weiss) mit duenner Linie sitzt direkt auf der Klaviatur, keine Freizeile (drawKeyboard dy=3, nur PerfPlay1/ListenDelete; Patch-Split/PerfQS unveraendert).
- 05.12.: Verschiebung des Notenbereichs-Balkens (Play-Seite) auf Wunsch zurueckgenommen (dy = 0).
- 05.12.: Play/ListenDelete/PatchSplit: Zeile unter der Klaviatur ([Part Name] [C_4]) per textPx 1 Pixelzeile hoeher (y175), Schrift endet direkt ueber dem Rahmen (y182), deckt ihn nicht mehr ab, keine Freizeile.
- 05.12.: Zeile unter der Klaviatur: '[Part-Nr Name]' erscheint erst wenn ein Patch angewaehlt ist (Play: Part mit Patch, PatchSplit: patchHave); sonst nur '[C_4]' an Spalte 29.
- 05.12.: Sol/Mut-Dialog (F3 auf Perform Play 1) nach Foto: Rahmen x56 y60 w528 h128, Titel 'Solo/Mute' Cyan Zeile 8, 'Perform' + Performance-Name Zeile 9, 'Part(--)[----------------]' Zeile 11 (zeigt bei Hover Teilnummer + Patchname, GERATEN), 32 Parts in 4 Bloecken (Zeilen 12-19, Spalten 4/12/20/28: Nr, ':', '.S.M'), 4 'All^'-Tasten (x122+128k, y165, 60x14). GERATEN: S/M aktiv = rot, Hover = weiss; Linke und rechte Taste schalten um; All^ = Solo+Mute der 8 Parts der Spalte aus; Statusfeld 'Chg/Chg'; Klick ausserhalb schliesst. Wirkung: Mute/Solo wirkt auf die Engine (PartCfg.mute, Parts 1-16; Solo/Mute bei Part 17-32 ohne Klang).
- 05.12.: Sol/Mut nach 2 weiteren Fotos: Schalter = Punkt+Buchstabe (S: Spalten c0+3/4, M: c0+5/6); AUS = kleiner Punkt, AN = rotes Hohlquadrat 12x6 (nur das Quadrat rot); Hover = beide Zellen weiss, Zeichen blau; 'Part( 5)[Patchname 16 Zeichen]' folgt der Maus (Nummer rechtsbuendig, Name mit Leerzeichen aufgefuellt); Statusfeld ueber Schalter 'Select/-', rechte Taste ohne Wirkung.
- 05.12.: Sol/Mut: Part ohne Patch zeigt bei Hover 'Part(10)[------Off-------]' (Foto); ohne Maus 'Part(--)[----------------]'.
- 05.12.: Zeigerkreuz wird auch im internen Render (Vorschau/Tests) bei hidesPointer() nicht gezeichnet; Sol/Mut: ueber Schalter und All-Tasten kein Zeiger.
- 05.12.: Sol/Mut nach Foto: All^ setzt Mute fuer die 8 Parts der Spalte (kein Umschalter, GERATEN); Hover auf All^: Cyan-Block mit blauem Ring, Text blau; Statusfeld 'Execute/-' ueber All^.
- 05.12.: Sol/Mut: All^ schaltet um (1. Klick Mute fuer die 8 Parts der Spalte, 2. Klick hebt alle wieder auf) - nach Foto.
- 05.12.: PartMap-Dialog (F4 auf Perform Play 1) nach Foto: Rahmen x56 y60 w528 h120, Titel 'Part Map' Zeile 8, 'Perform'+Name Zeile 9, 'Parameter [   Program Number ]' Zeile 11, 'Part(--)[...]' Zeile 12 (folgt der Maus), Parts 1-32 in 4 Bloecken Zeilen 13-20 (Nr, ':', 4-stellige Programmnummer rechtsbuendig oder '----'). GERATEN: Programmnummer = Patchnummer des Parts; nur Anzeige (keine Bearbeitung); Klick ausserhalb schliesst.
- 05.12.: PartMap Farben nach Foto: 'Parameter' Gelb; '[ Program Number ]' Weiss; Part(..)[..] Cyan; Parts-Nummern und ':' Gelb; Programmnummern und '----' Weiss.
- 05.12.: PartMap bearbeitbar (Foto): Maus ueber Programmnummer (4 Zellen) = weisses Feld, Text blau, Statusfeld 'Dec/Inc', Zeiger weg; linke Taste Dec, rechte Inc = Patch des Parts (unter dem ersten Patch = Off '----'). Parts 17-32 nur Anzeige.
- 05.12.: PartMap: Dauerklicken (holdDir) auf der Programmnummer von Part 1-16.
- 05.12.: Perform EQ nach Foto: beide Bloecke [1]-[8]; links H.F 6,0K / H.G 0 / L.F 120 / L.G 0 (feste Anzeige); rechts Controllernummern 77+n / 23+n / 69+n / 15+n (feste Anzeige); 'Ctrl Channel  Off' (Weiss); Tasten '[]Indivi', '[]EQ On', '---', '---', 'VolInfo'. Noch ohne Bedienung (Haekchen, Werte).
- 05.12.: Perform EQ linker Block: schmale fette Ziffern (Codes 6+Ziffer, wie die Part-Nummern der Play-Seite) statt der breiten; 'K' in '6,0K' als kleines K (5 Zeilen hoch) pixelweise gezeichnet. Rechter Block bleibt mit den normalen breiten Ziffern.
- 05.12.: Perform EQ bedienbar nach 2 Fotos: Werte per Maus (links Dec, rechts Inc, Dauerklick, Hover weiss/blau, Status 'Dec/Inc', Zeiger weg): H.F 2,0-18,0K (Schritt 0,5K, GERATEN), H.G/L.G -12..+12 als '+12'/'- 9'/'0', L.F 20-500 Hz (Schritt 1, GERATEN), rechts Controllernummern 0-127, Ctrl Channel Off,1-16; F1 wechselt Indivi/Stereo, F2 EQ On/Bypass (Beschriftung = Zustand). Kein Einfluss auf den Klang, keine Kopplung der Stereo-Paare.
- 05.12.: Perform EQ Stereo: Aenderung eines Wertes in H.F/H.G/L.F/L.G wird auf den Partner des Paares (1/2, 3/4, 5/6, 7/8) uebernommen (GERATEN); Indivi: einzeln.
- 05.12.: MIDI Filter nach 2 Fotos: bedienbar (links Dec, rechts Inc, Dauerklick, Hover weiss/blau, Status 'Dec/Inc', Zeiger weg): Prog/Bend/Mod/Hold/Vol Ring <-> '-', A.T '-'/C/P, Pan '-'/D/C, P.L Ring/'-' (Standard '-'), Vel '-'/1-8 (Bereich GERATEN); All-Spalte setzt die ganze Zeile auf den geaenderten Wert von Kanal 1 (GERATEN). Ring und Sonne pixelweise nach Foto (die ROM-Codes 26/27 sind von den schmalen Zahlen belegt, vorher falsch als '||' / '|2'). Kopfzeile Kanalnummern in fetten schmalen Ziffern. Filter wirkt noch nicht auf MIDI.
- 05.12.: MIDI Filter: Vel geht nur bis 7 (Korrektur durch Anwender).
- 05.12.: Werte/Bedienung gegen die MIDI Implementation (PDF, per OCR) geprueft und korrigiert: EQ H.F und L.F sind 25-Stufen-Tabellen (Standard Stufe 12 = 6,0K / 120 Hz), Controllernummern 1-95; MIDI Filter: Pan = '-'/C(ontinuous)/D(iscrete) (Standard D), Vel = Velocity Curve Type 0-7 ('-' = 0), P.L = Phase Lock, A.T = Aftertouch-Schalter + Mode C/P. Befunde in Docs/S760_Handbuch_Notizen.md.

## Listen Delete (Grundzustand, 05.12.)
- Tastatur: nur noch neutral (weisser Bereichsbalken, keine gelben Split-Bereiche), Rahmen schwarz; Split-/Patch-Anzeige bleibt der Play-Seite vorbehalten.
- Boxen "Ignore -Part" / "-MIDI Ch": Titellücken an Foto angepasst (Box 1 x96..320, Box 2 x448..608).
- Offen: Bedienung (AllOn, Start, Ignore-Part-/MIDI-Ch-Felder) - wartet auf Fotos der Zustände.

## Listen Delete: Bedienung (05.12., nach 4 Fotos)
- Item = Haken-Zelle + 2-stellige Nummer (3 Zellen). Haken = ROM-Glyph 0x90 (Hi-Font). Ignore-Part: Haken Spalte 1+3k, Nummern 2+3k; MIDI Ch: 27+3k / 28+3k.
- Linke Taste = Mark (Haken umschalten), rechte nichts; Hover = weisse Zellen, blauer Text, Status "Mark/---", kein Mauszeiger.
- F1 AllOn / AllOff (AllOff erst wenn alle 48 gesetzt), F3 Start / Stop, F5 VolInfo. Lauf: F1/F5 "---", F3 "Stop" (Status "Execute/-"), rote Meldung "!!Wait for Note On" in Zeile 2 (Spalte 2, die zwei "!" eng).
- GERATEN: Blinken der Meldung (Foto 2 zeigt sie nicht), Information-Zeile zeigt Part(nn)[Name] beim ersten Notenton auf nicht ignoriertem Part/Kanal, kein echtes Loeschen. Display-Zeile "Part 4 / Off" der Fotos haengt vom Zustand ab (leere Perform 4), nicht nachgebaut.
- Tasten-Beschriftung: Start/Stop mit 1 Zelle Einzug (7-Zeichen-Label ' Start '), AllOn/AllOff proportional (Ursprung 0,13,25,34,48,64,80); gilt fuer alle Seiten mit \001AllOn.

## STANDARDREGEL (05.12., Anwender)
Bei ALLEN weiteren Schritten: jeden Eintrag und jede Bedienung mit dem Handbuch und allen Referenzen abgleichen (Docs/Handbuch_OCR/*.txt, MIDI-Implementation, S760_Seiten_aus_OS.txt, Fotos, Tutorials). Volltexte der Handbuecher per OCR in Docs/Handbuch_OCR/ (README.md dort). Original-S-760-Owner's-Manual "Advanced Operation" fehlt noch.
- Listen Delete: Funktion laut Supplemental S.9 geklaert (siehe Docs/S760_Handbuch_Notizen.md); bisherige Rate (Part-Anzeige beim Notenton, kein Loeschen) ist damit zu ersetzen, sobald Fotos der Zustaende nach Stop / Exec vorliegen.
- Offene Bedienungs-Punkte gesammelt in Docs/TODO_Offene_Bedienung.md (am Ende gemeinsam abarbeiten).
- Original-S-760-Owner's-Manual (316 S.) per OCR in Docs/Handbuch_OCR/S760_Owners_Manual_Original.txt. Listen Delete: Information-Zeile folgt jetzt dem Hover ueber Ignore-Part (Part(nn)[Patchname]); Part-bei-Notenton-Raterei entfernt, stattdessen "Now logging" nach erster Note.

## Perform Utility 1 = Channel Converter (05.12., nach 5 Fotos, Handbuch Adv. p.5-6, Ver.2 p.1-4, OS-Seite @0x93b8e)
- Menue "Perform Utility" oeffnet jetzt Seite "ChannelConv". Layout: 4 Bloecke (Parts 1-8/9-16/17-24/25-32) Nummer gelb (Spalten 3-4/12-13/21-22/30-31), ':' gelb (Spalte 5/14/23/32), Kanalfeld weiss 4 breit "nnch"/"--ch" (Spalten 6/15/24/33), Zeilen 9-16; roter Punkt (Spalte 2) bei allen Parts, deren Kanal = Converter-Quelle; Zeile 18 "MIDI Control Channel [   n]" (Spalte 25-29), Zeile 19 "MIDI Channel Converter [  n] \x93 [  n]" (25-29 / 33-37, Pfeil Hi-Glyph 0x93 Spalte 31); Page-Rahmen cyan x10-149 y173-186, "Page< 1>" Zeile 22; Tasten ---, Ch Sort, Exec, ---, VolInfo.
- Bedienung: links Dec / rechts Inc (Hold-Repeat), Hover = weisse Zellen mit blauem Text, Status "Dec/Inc", Information zeigt Part( n)[Patchname]. Kanal 1-16 + Off (unter 1 = Off, Standard Parts 17-32 Off), Control Ch / Converter Quelle / Ziel: Off,1-16. F3 Exec: alle Parts auf Quellkanal -> Zielkanal. F2 Ch Sort: Parts 1-16 stabil nach Kanal aufsteigend (Off zuletzt).
- Kopfzeile ALLER Perform-Seiten korrigiert (alle 21 Fotos): "[ n]" 2 breit, Name ab Spalte 5 (vorher 3 breit, Spalte 6).
- GERATEN: Off-Text "Off" in den [ ]-Feldern, Hover-Ausdehnung der Control/Converter-Felder, Page-Feld (rechts Inc -> Seite Copy MIDI/EQ), Status "Execute/-" auf Ch Sort/Exec, Ch Sort nur Parts 1-16, Part auf Off = stumm. Seite 2 (Copy MIDI Filter/Equalizer) und leere Perform "[ 4]" nicht gebaut/ohne Foto.

## Perform Utility 2 = Copy MIDI Filter/Equalizer (05.12., 1 Foto, Handbuch Adv. p.5-6, OS @0x93e8e)
- Layout: gelbe Leiste Zeile 6 mit "[Mark Parameter]" blau; "1.MIDI Filter" / "2.EQ" Zeile 8/9 Spalte 3 gelb; "Copy to [" Zeile 12 Spalte 3, Wert weiss rechtsbuendig Spalten 12-14, "]" Spalte 15 gelb, Perform-Name ab Spalte 16 weiss; "Page< 2>" im Rahmen; Tasten AllOn, ---, " Copy", ---, VolInfo. Titelknopf "Com" cyan (gesperrt).
- Page-Feld (beide Seiten): Hover = ganze Zeile "Page< n>" (Spalten 1-8) cyan hinterlegt, Text blau, Status "Prev/Next" (links Prev, rechts Next).
- Roter Punkt = ROM-Glyph 0xc2 (Hinweis Anwender): Channel Converter und Perform Play (aktive Note) verwenden jetzt das Glyph statt selbst gezeichneter Form.
- GERATEN/OFFEN: Markierung der Parameter (Haken-Position/Farbe), Hover der Parameterzeilen, "All" bei Copy to, Wirkung von F3 Copy (kein Speicher pro Perform fuer MIDI Filter/EQ, daher noch ohne Effekt), Meldungen nach Copy. Fotos noetig: markiert, Copy to = All, nach Copy.
- Copy MIDI/EQ (2 Fotos nachgeliefert): Haken weiss, Spalte 1, Zeile 8/9; Taste F1 bleibt "AllOn" wenn die Eintraege einzeln markiert wurden -> Label = Umschalter (F1 schaltet AllOn <-> AllOff und markiert/loescht alles), nicht Zustand. Gilt auch fuer Listen Delete (dlAll).
- Copy MIDI/EQ (3 Hover-Fotos): Hover Parameterzeile = weisser Balken Spalten 3-16 (fest, unabhaengig vom Text), blauer Text, Status "Mark/---"; Hover Copy-to-Zeile = ganze Zeile Spalten 3-31 weiss, Text blau, Status "Dec/Inc" (links Dec, rechts Inc). Leere Ziel-Perform: Name "-" (Spalte 16), ":" Spalte 19, Perform-Nummer Spalte 31 (gleiche Form wie Kopfzeile leerer Perform).
- RC-760 (Gadget Factory) als Referenz abgelegt: Docs/Referenz_RC760/ (Tasten-SysEx, Tastenkuerzel, Layout). Fuer spaetere Fernsteuerung des echten S-760.
- Copy MIDI/EQ (3 Fotos nach F3): F3 Copy zeigt gelb "!!Complete" in Zeile 2 (wie Listen-Delete-Meldung: "!!" eng, Text ab Spalte 3); Marken bleiben gesetzt, Label AllOff bleibt. Status ueber F3 "Execute/-", ueber F1 "Select/-". Meldung verschwindet bei Aenderung/Seitenwechsel (GESCHAETZT, Foto fehlt).
- Module Monitor (Perform > Monitor, Seite 1 von 2, Foto): Layout war schon fast richtig; Korrektur: rechte Kanalbeschriftung 4 breit rechtsbuendig bis Spalte 25 ("10ch".."16ch" vollstaendig), Doppelpunkt Spalte 25, Balken ab 26. Keine Tastenleiste auf der Seite, Status "---/---". Page-Feld Spalte 1-8 (Hover wie sonst, Status "Prev/Next"), rechts -> MIDI Monitor (Seite 2). Menue "Monitor" oeffnet jetzt Module Monitor. Anzeige: Voice-Quadrate = belegte Stimmen aller Kanaele, Balken je Kanal (Handbuch Adv. 3-7); Live-Daten noch nicht angeschlossen.
- Module Monitor LIVE (Foto mit 12 Stimmen auf Kanal 1, pixelgenau gegen Foto geprueft, linker Block 0 Abweichungen): belegte Stimme = hohles Quadrat 12x6 (x=160+16i+2, y=49, Rand 2 px seitlich, 1 px oben/unten), freie Stimme = Punkt 4x2 (x+6, y=51); Kanalbalken: je Stimme hohles Kaestchen 6x6 (x=Spalte*16+8d+2, Zeilenanfang+1..+6), uebrige Positionen Strich 6x1 auf Zeilenanfang+6. Strichlage korrigiert (vorher +4 -> +6). Engine::voicesPerChannel -> App::voices760 -> Ui::voiceCount (JUCE-Seite nicht kompilierbar hier). Bar-Laenge max 24.
- MIDI Monitor (Perform > Monitor Seite 2, 3 Fotos): Zeile 5: "[Ch]" Sp.1 gelb, Wert Sp.5-7 rechtsbuendig weiss, "[Trigger]" Sp.9, Wert Sp.19 (weiss), "[RTM]" Sp.30 ROT, Wert Sp.36-38. Zeile 7: "Status:" Sp.6, Name Sp.13, "Data:" Sp.24, Bytes Sp.29 (hex, Leerzeichen). Rahmen cyan titledBox(10,628,61,162, Luecke 80..560). Datenfeld 11 Zeilen x 19 Bytes (Zeile 9-19), Byte x=18+32*Spalte, Hex-Ziffern fett schmal 5x6 (14 px Teilung, Screen::hexPx; Buchstaben A-F selbst gezeichnet = GERATEN). Status-Bytes (>=80) rot, Daten weiss. Wrap: nach der letzten Zeile geht es oben weiter, die Zeile wird beim Betreten geleert (Foto: Zeile 5 nur 9 Bytes, darunter aeltere Daten). Hover Trigger-Feld: weisser Balken Sp.9-28, Text blau, Status "Dec/Inc". Tasten: F1 "W.Trig", F3 "Clear" (Foto!, Handbuch OP-760-1 nennt F2 Clear/F3 RTM -> Foto gilt), F2/F4/F5 "---". Keine VolInfo-Taste.
- Quick Load + Q-Load Select (7 Fotos, Handbuch Adv. 3-8/3-9/6-2 abgeglichen): Quick Load: "Target:" gelb Sp.1, Wert weiss Sp.8 (Volume/Perform/Patch), Hover = weisser Balken Sp.1-18, Text blau, Status "Dec/Inc". Kopfbalken Zeile 7: Name Sp.4, Time Sp.21, ID Sp.26, Int.-Feld Sp.31-39. 16 sichtbare Zeilen (8-23): Nr. Sp.1-2 rechtsbuendig, Doppelstrich x=56, Name "ID:Name" ab Sp.4 (leer: "-" Sp.4 + ":" Sp.7), Zeit Sp.22-24 rechtsbuendig, "[n]" Sp.26-28 (leer "[-]"). Hover Zeile: weisser Balken Sp.4-19, Status "Mark/Sel" (links = Mark -> Haken \x90 in Sp.0, rechts = Sel -> Q-Load Select). Tasten: F1 "[]Volume/Perform/Patch" (Status Select/-, schaltet Target weiter), F2 "---", F3 " Load" (Execute/-), F4 "SortABC", F5 "Delete". Q-Load Select: Titel "Q-Load Select", Reiter + Mark/Jump/Com cyan (gesperrt), "TG[Pach]" "ID[All]" "CD[..]" wie Disk Load, Liste wie Disk Load (P# nur bei Volume), Tasten F1-F4 "---", F5 "Cancel"; Zeile anklicken (links, Status "Select/-") traegt den Eintrag in die Liste ein und geht zurueck. Foto gilt gegen Handbuch: F3 Select fehlt im Foto, Quick Load S1 = Mark.
- Marked-Zeile in Q-Load Select: Text ab Sp.33, Zahl Sp.36 (Foto). "131files" braucht 8 Zellen (Feld Sp.1-8, auch in Disk Load).
- Patch Common (Foto Grundzustand, Patch 1 "MLT:Rc Tn SAX"): Seite war bereits deckungsgleich (Parameterliste, Schieber, Dreiecke, Kopf). Einzige Korrektur: in den Information-Hilfetexten ("[A~D,1~8,-P-]", "[Off,On]", "[-2,-1,0,+1,+2]") belegt jedes Komma eine ganze Zelle (Foto), vorher zusammengezogen.

## Patch Common – Hover (Foto-Abgleich)
- Hover-Balken: Text Blue (nicht Black), Wert auf Spalte 15-19 ohne Hintergrund (Label "Offset" wird nicht mehr überschrieben); Mauszeiger über Feldern ausgeblendet.
- Slider: Marker und Mitten-Tick 2 logische px nach links (Foto-Messung, Zentrum 487).
- Output Assign (Fotos -P-, 7, D): Reihenfolge A,B,C,D,1..8,-P-, Rechtsklick Inc / Linksklick Dec, an den Enden begrenzt – geprüft; Anzeige rechtsbündig bis Spalte 19 wie im Foto.
- Slider-Dreieck Patch: im ROM-Zeichensatz (0x00-0xff) gibt es kein Dreieck (nur Diagonalen 0xc3/0xc4, Raute 0xc2) – die OS zeichnet es selbst. Neu gezeichnet: symmetrisch auf dem 2-px-Raster, 3 Zeilen mit 2/6/10 logischen px, mittig unter dem Tick (Foto-Zentrum 487). Partial-Slider unverändert.
- Patch Common: Unipolar-Slider-Marker auf Foto-Bereich 361,6..615,4 (Analog Feel/Patch Level); Farben/Cursor gegen Foto geprüft (Cursor über Hover ausgeblendet).
- Patch Common: Werte-Spalte (Zahlen/Off/On/-P-) ist im Foto Weiß, nicht Gelb – korrigiert (Labels bleiben Gelb).

## Stand 2026-12-05 (Abend)
Patch Common fertig abgeglichen (Hover, Werte weiß, Slider/Dreieck, Output Assign). Nächster Schritt: Patch Split, Control, Quick Sampling (Fotos abwarten, mit Handbuch/OsPages abgleichen).

## Referenz S-550 ROMs (2026-12-06)
Docs/Referenz_S550_ROM/: S-550 OS-ROM v2.0 (11 SEP/87) und v2.02 (01 FEB/89, IC3+IC6, 16 KB, i8096-Monitor "Ver 0.2"), EPROM-Label-Foto. S-760 v1.11 BIN/HEX aus dem Upload ist identisch mit Docs/Roland_S-760_v1.11.BIN (md5 d8744a3d...). Noch nicht disassembliert.

## S-550 ROM-Abgleich (2026-12-06)
- Zeichengenerator im S-550 OS-ROM (v2.0 und v2.02 identisch im Font): Offset 0x1000, 256 Zeichen x 10 Byte (8x10, MSB = links, Glyph liegt in Zeile 1..8, Zeile 9 = Unterlänge). Code 0x20 ist ein voller Block (Cursor), nicht leer. Dateien: Docs/Referenz_S550_ROM/S550_Font_8x10.inc, S550_Zeichensatz_256.png.
- Source/Screen/FontData.inc (ASCII 0x20-0x7E) jetzt aus dem ROM erzeugt (Zeilen 1..8, je 2x gedoppelt, wie bisher). Vorher: font8x8_basic; 72 von 95 Glyphen waren anders (54 in der Form). Alte Datei: Docs/Referenz_S550_ROM/FontData_vorher.inc (zum Zurücksetzen).
- Folge: Texte sind je nach Zeichen 1-2 px breiter (Proportionalabstand folgt der Tinte) – Seiten müssen mit den S-550-Fotos geprüft werden.
- ROM enthält außerdem: römische I/II (0x11/0x12), Noten (0x03-0x0C), Pfeile, Haken, "2nd/1st", C0-C9/A4 (Tastatur) – bisher sind I/II, Pfeile 3/4 und ± (127) von Hand gebaut → gegen ROM tauschen (offen, siehe TODO).
- S-760 v1.11 ROM ist identisch mit dem bereits vorhandenen.
- Sonderzeichen jetzt aus dem ROM (Source/Screen/FontRomSpecial.inc): I/II (0x11/0x12, eine Spalte nach links geschoben – Layout unverändert, pixelgleich zu vorher), ± (0x15, Search Mode: Combine/Loop/Truncate, 64 px je Seite anders), Pfeile code 3/4 = ROM-Dreieck 0xAA (gespiegelt für rechts, 7 Zeilen, höher/breiter als der alte Handbau; in den Standardseiten nicht sichtbar, nur A.Loop-Text/Split-Marker).

## S-550 Modul nach den Fotos PLAY-Standard / PLAY-8 Key Disp (2026-12-06) – Fotos sind maßgebend
- Schrift: ROM-Zeichensatz, FESTE 16-px-Zellen (Screen::mono = true, Source/Screen/PixelScreen.h; false = alte Proportionalschrift). Glyph-Ursprung = Zellenrand, rechtsbündig = Zellenende. Roman I/II unverschoben (ROM-Spalten 1..6).
- Frame (Pages.cpp): Panel x 0..640 (volle Breite), Höhe pro Seite (pages::panelH, LivePage::panelH; Standard 341, 8 Key 197, sonst 385 wie bisher); Tasten MODE/MENU/SUB/COM x 16/114/212/310 b 83, Dec 410 b 99, Inc 524 b 100, y 19..34; Titel links bei x 394 (alle Seiten).
- partTable (PLAY-Seiten): shift 0, bodyShift 0 (Kopf y 74, Zeilen ab y 92, Pitch 18); Spalten: Buchstaben x16, V11 (gelb) x32, Zähler Zellenende 80, CH-Kopf 132/Wert Ende 164, Patch/ID x196, Name x262, Out Kopf x492 / Wert Ende 540, Level Kopf x556 / Wert Ende 624. Display-Feld "I1_".
- Standard: Liste unten ID x48 / Name x112, zweite Spalte x328 / x392.
- 8 Key Disp: Tastaturfeld y 252..396 (weiß), 8 Streifen Pitch 18 ab y 254 (17 hoch, schwarz), 72 weiße Tasten Abstand 8,22 px ab x 51 (auf 2-px-Raster), weiße Teile unten 6x7, oben schmaler (C4 D2 E4 F4 G2 A2 B4 px) – NÄHERUNG nach Foto, nicht pixelgenau (Foto 2,5 Pixel pro logischem Pixel). Buchstaben A-H schwarz x16.
- Andere S-550-Seiten (Perform, Patch, Sample, ...) sind NOCH NICHT gegen Fotos geprüft; sie erben Schrift, Frame und Titel (vorher Proportionalschrift, Spalten dafür kalibriert → Spalten/Abstände prüfen).
- Vergleichswerkzeug: /tmp/fw/warp.py (Foto auf 640x450 entzerren, Skala 2,547 px je logischem Pixel).
- 8 Key Disp Tastatur neu aus dem Foto (Mittel über alle 8 Streifen): Streifen 18 Zeilen schwarz ab y 252+18k, x 48..640; weiße Tasten Zeilen 254+18k..+15 (oben 10 Zeilen schmaler, unten 6 Zeilen 6 px breit); 72 Tasten, Start x 51,04, Abstand 8,2118 (Taste 72 bei 634); oben: C 0/4, D 2/2, E 2/4, F 0/4, G 2/2, A 2/2, B 2/4 (Versatz/Breite). Buchstaben A-H Ursprung y 252+18k. Binärer Vergleich Foto/Modul im Streifenbereich: 14 % Pixel abweichend (Rest durch Foto-Unschärfe).

## KORREKTUR Skala S-550 (2026-12-06, gleicher Tag)
- Der Tastenabstand ist EXAKT 8 px (Taste 6 px + Linie 2 px = 1 native Pixel, immer gleich dick, keine halben Pixel). Damit ist die Fotoskala horizontal 2,6143 px je logischem Pixel (nicht 2,547): Panel = 624 px = 39 Zellen à 16 px, ganzzahlig. Vertikal bleibt 2,546 (Zeilenpitch 18).
- Alle Positionen aus dem vorigen Schritt neu auf diese Skala gerechnet; Panel jetzt x 8..632 (Canvas-Versatz 8): Tasten MODE/MENU/SUB/COM Panel-x 16/112/208/304 b 80, Dec 400 / Inc 512 b 96; Titel Panel-x 384; PLAY-Tabelle: Buchstaben x16, V11 x32, Zähler Ende 80, CH Ende 160, Patch/ID x192, Name x256, Out 480-528, Level Kopf 544-624, Werte Ende 608; Liste: IDs x48/x320, Namen x112/x384.
- 8 Key Disp: 72 Tasten Abstand 8 ab Panel-x 50 (letzte endet bei 624), Streifen x 48..624, gleiche Zeilenaufteilung (oben 10 Zeilen schmaler, unten 6).
- Werkzeug: /tmp/fw/warp.py (SX 2,6143, SY 2,546).
- 8 Key Disp rechts: die letzten zwei Tasten (Index 70/71) volle Breite 6 ohne schwarze Tasten, wie im Foto.
- Tasten oben (Foto-Analyse): beschriftete helle Tasten (MODE/MENU) haben einen Schatten in Panelblau: Flaeche 76x16, rechts 4 px, unten 2 px (Gesamt 80x18). Leere SUB/COM und Dec/Inc ohne Schatten. Umgesetzt in Pages.cpp.
- Farbanalyse Foto vs. Palette (NICHT geaendert, wartet auf Freigabe): Panel Foto (0,44,224)=#002CE0 vs unser #1A3CFF; Weiss Foto (235,254,255) vs #FFFFFF; Cyan-Namen (100,248,250) vs #3DE0FF; Gelb ca. (250,245,70) vs #FFE629; Rot (208,48,32) vs #E2262A; Text/Schatten der hellen Tasten = Panelblau (0,44,224) statt unser Ink.
- Texteintraege (Foto): Patch-Namen in der PLAY-Tabelle sind cyan (waren weiss); ID, CH, Out, Level weiss, Buchstaben/Labels gelb, Voice-Zaehler cyan = stimmt. 8 Key: Tastenbuchstaben A-H 2 px tiefer als zuvor (y = Streifen, je 2 px Luft oben und unten), damit sie nicht am oberen Rand des weissen Rasters kleben.
- 8 Key Disp rechts (Foto): nur 71 weisse Tasten, die letzte (C) voll breit und endet bei Panel-x 616; danach 2 px schwarz und ein 6 px breites weisses Band bis zum Rand (volle Hoehe, ohne Linien). Ersetzt die Eintraege 72 Tasten / letzte zwei Tasten voll breit.

## S-550 PLAY-Split Disp + MENU-Pulldown (Fotos 2026-12-06)
- Klick-/Hover-Bereiche der Tasten oben standen noch auf der alten Geometrie (40/136/232/328/424/520, 80 breit). Jetzt MODE 24, MENU 120, SUB 216, COM 312 (je 80), Dec/Sel 408, Inc/exit 520 (je 96), y 19..36. Pulldown-Positionen: MODE-Menue x 32, MENU-Menue x 128, SUB 224/196, COM 320.
- Pulldown (MODE/MENU) laut Foto: Box 12 Zellen breit (x 120..312), oben y 73 (= Zeile*18+1), genau n*18 hoch, Schatten rechts 8 px / unten 4 px, Text eine Zelle eingerueckt, rote Auswahlleiste ueber die ganze Zeile. Alle Zeichenzellen, die Box oder Schatten beruehren, werden geleert (JX-SOFT -> OFT). Geltung nur fuer die einspaltigen MODE-/MENU-Pulldowns (twoCols und SUB/COM-Menues noch nicht per Foto geprueft). Offene Taste: helle Flaeche, rote Schrift, roter Schatten; rechts Sel / exit.
- PLAY-Split Disp: Panelende y 396, helle Fläche y 307..396 ueber die volle Breite; Bereichslinie y 324..325 x 24..601 mit Endmarken (rot oben / blau unten, y 317..333); Tastenfeld x 24..601, y 341..378, 36 weisse Tasten Raster 16 (Linie 2 + Taste 14), schwarze Tasten 12x20 bei +8/+28/+56/+74/+92 je Oktave; Beschriftung C2..C7, A4 und 2nd/1st sind ROM-Zellen (0xE2.., 0xEC, 0xDC/DD, 0xFC/FD, Zeilen 1..8 je 2x2 px). Display-Feld Spalte 15.5. Gedrueckte Tasten-Markierungen und Klickbereich auf die neue Geometrie umgerechnet (Markierungen geraten, kein Foto).
- PLAY-Tabellen, spielender Part (Foto 11:05): roter Kasten x 24..39, y Zeilenanfang+1 .. +17, Buchstabe in Panelblau (nicht weiss). Split-Tastatur: gedrueckte schwarze Taste = weisser Balken 4 x 12 px, 4 px von links und oben in der 12 x 20 px Taste; gedrueckte weisse Taste = blaues Kaestchen 6 x 11 px, 4 px von Rand links/rechts/unten (bestaetigt).

## 12-Screenshot-Runde: EDIT-Split + Patch PRM (Stand)
- EDIT-Split: Layout auf Foto-Raster (Zellen 2.5/6.5/15/20.5), SUB-Popup 12 Zellen breit, Header E.Source Zelle 1/12, Oct.Shift nicht mehr auf dem Split-Display (Wert bleibt, Bearbeitung auf Patch PRM) – Annahme.
- keyboard() einheitlich (keyboardPlay), pianoKey(), Key-Map-Ticks.
- Zeilenversatz `shift` jetzt 0 (Panel beginnt bei y 55 auf 18-px-Raster).
- Patch PRM: ID-Box Zelle 1..3, Name Zelle 5, Labels Zelle 5, Werte enden Zelle 25, Zeichentabelle x 440 / y 90, Namensfeld ab Zelle 15.5 (Breite exakt Zellen), Panelhöhe 341 mit Tastatur.
- Annahme: A4-Label bei verschobenen Oktaven geraten.
- OFFEN: Truncate, Sampling (+MENU-Zweispalten-Popup), Set Label, MODE-Popup, COM-Popups.

## UTIL-Truncate + Pulldowns (5 Fotos)
- Truncate: Zeilen Source 3 / Start 4 / End 5 / Shift 6 / Search 7, Werte Zellen 16..21 (Source 19..21, ±-Wert 19..21), Wave Length Label Zeile 5 Zelle 24, Wert Zeile 6 Zelle 26, "End   Point" mit 3 Leerzeichen (Point in Zelle 9), Remaining Time ab Zeile 10.
- Wellenfenster (waveBox, alle UTIL-Seiten): helle Fläche y 252..396, Rahmen x 70..569 / y 256..392, 2-px-Rand, 9 Zeilen hoher Balken; Segmentlinien 2 px cyan, Start 0 bei x 96, Ende x 527 (431 px), Nulllinie y 328.
- COM-Pulldown 16 Zellen (x 312..567), SUB-Pulldown 12 Zellen (x 216..407), beide ab Zeile 4 (comBar und Split/weitere Seiten angeglichen, Treffer-Flächen gleich).
- MENU-Pulldown zweispaltig: 2 x 12 Zellen (x 120..503), Zeilen 18 px ab y 73, Schatten 8/4, roter Balken nur über die eigene Spalte. UTIL jetzt 15 Einträge (Trig.Play, Convert, SYS.Backup, CD Load, CD Load P, CD Load T, CD Player in Spalte 2; Seiten dazu fehlen noch – Eintrag schließt nur das Menü). EDIT-Menü ebenfalls 2 x 12 (vorher 11, korrigiert).
- Pulldown löscht die Zelle links neben der Box mit (Zeilen der Box), die Zeile darunter nur unter dem Schatten.
- UNGEPRÜFT: DISK-Menü Spaltenbreite 12 angenommen; Popups der Xfer-Seiten (kXferPop) und Master/weitere Seiten noch nicht gegen Fotos; COM-Breite 16 auf allen Seiten angenommen.
- Korrektur (Wunsch): UTIL-Menü ohne Convert und ohne CD-Einträge (CD Load / P / T / Player); bleibt: 8 Einträge Spalte 1, Trig.Play (nur Anzeige) und SYS.Backup in Spalte 2.
- Sampling an Foto angepasst: Werte Zellen 19..21, Einheiten Zelle 22, Remaining Time ab Zelle 21/29, Level-Kasten x 24..615 / y 325..378 (Ticks x 150+16i, Blöcke x 152+16i, Dreieck Basis 161), Panel 341; COM-Pulldown (Auto/Manual/Previous) wie Truncate.
- Set Label: Labels Zelle 1 (Zeilen 5 / 13), Textkästen x 152 (Zelle 9), 12 Zeichen x 5 Zeilen, Oberkante y row*18+1, Zeichentabelle x 440 / y 90 (tableDx 0), Panel 341. Rechte Tasten "Char." / "----" nur beim Bearbeiten.
- MODE-Popup: Text in der ganzen Box (96 px) zentriert statt ab Zelle 1.
- Zeichentabelle (Patch PRM / Set Label): die zwei Pfeile in der letzten Zeile sind jetzt die ROM-Glyphen 0xB6 (links) und 0xB7 (rechts) mit "Öhrchen" statt selbst gezeichneter Dreiecke (Codes 5 / 6 in PixelScreen, FontRomSpecial.inc). Ebenfalls im ROM: 0xB9 / 0xBA (Pfeil nach unten / oben).
- Schachbrett-Symbol der Zeichentabelle = ROM-Glyph 0x7F (Code 7), 10 x 14 px statt 8 x 8 Punkte.
- Sampling Level-Anzeige (3 Fotos): bis zu 16 Blöcke (Block i bei x 152+16i), ab i=13 rot, ein getrennter Spitzenwert-Block (Peak Hold); "over" (rot, Zelle 29) solange der Spitzenblock bei Vollaussteuerung steht. Foto-Zustand mit rotem SUB + Sel/---- zeigt diese Live-Anzeige; Auslöser unbekannt.
- Sampling SUB (Fotos): SUB zeigt zuerst das kleine Pulldown "Source" (x 216, 12 Zellen, Zeile 4, Kopfzeile "Source I15"), Sel öffnet die große Tonliste (Header "Source I15 > I15"). Gilt jetzt für alle Seiten mit Tonauswahl (auch bei nur einem Eintrag). Tonliste: Namen ab Zelle 3, Abstand 9 Zellen, Nummern Zelle 1, N/T bei Zelle 28, Panel y 55..396.
- Obere Reiter (MODE/MENU/SUB/COM): bei Mouse-over wird auch der Schatten rot (Block 80x18 ab y 19).
- Menüzeile (Zeile 2): Tonkennung I15 mit dem kleinen ROM-I 0x13 (5 Zeilen hoch, Code 8) statt dem großen römischen I.
- Kopfzeile der Tonliste (I15 > I15): dicker Zeiger = ROM 0x1A (Code 9) statt Dreieck aus Linien.
- Zeichentabelle (Set Label / Patch): Pfeile jetzt der dicke ROM-Zeiger 0x1A (rechts), links gespiegelt (Annahme: im ROM gibt es keinen eigenen linken).
- FUNC-Master (Fotos): Master Tune in Zeile 4, Label Zelle 5, Wertfeld Zellen 19..25; MENU-Pulldown Master/Initialize passt. EXT CTRL (COM-Pulldown, Kopfzeile 'EXT CTRL = Mouse', EXE-Zustand) entfällt bewusst (Plug-in ist verbunden), COM bleibt leer.
- EDIT-Tone PRM (Foto): Labels Zelle 5, Werte Zellen 19..21 (w3), Shift-Label Zelle 11, Kopf wie LFO/TVF (id Zelle 1..3, Name 5, Info 14), Name-Label Zelle 5, Namenfeld ab Zelle 14. Tonauswahl-Feld (id) überall bei Spalte 2.5.
- Zeichenblock (S-550): immer sichtbar auf allen Seiten mit Namensfeld (Patch PRM, Tone PRM, Set Label), auch ohne Texteingabe. Klick auf ein Zeichen startet die Eingabe (Patch: Cursor ans Ende, Tone: erstes Feld, Label: Block I).
- Kopfzeile Tone/LFO/TVF/TVA (Fotos): Name/Info-Text 1 px tiefer (Abstand zum Panelrand), Tonkennung als cyanes Feld ab Panelkante (y 55, 19 px hoch) mit kleinem ROM-I und Ink-Text, auch ohne Maus.
- Korrektur: Tonkennung ist in Ruhe weiß; das cyane Feld (ab Panelkante, kleines I) erscheint nur bei Mouse-over/Änderung.
- Leere (weiße) Reiter: Mouse-over = roter Balken wie bisher, die beiden cyanen Felder rechts bleiben unverändert (kein Sel/---- mehr).

## Stand 06.12. abends
- Erledigt heute: Sampling-SUB-Ablauf, Kopfzeile I15 (kleines ROM-I 0x13, dicker Zeiger 0x1A auch in der Zeichentabelle), Hover-Schatten der Reiter, FUNC-Master (ohne EXT CTRL), EDIT-Tone PRM ans Foto, Zeichenblock immer sichtbar, Tonkennung cyan nur bei Mouse-over, leere Reiter ohne Sel/----.
- Morgen: restliche S-550-Seiten ohne Foto, COM/SUB-Pulldowns Message/Disk, DISK-Menü, JUCE-Build auf dem Mac prüfen, Trig.Play erst einmal ignorieren, S-760 wartet auf Fotos.
- LFO/TVF/TVA (Fotos 07.12.): Standard-Panelhöhe aller LivePages jetzt 341 (Panel endet y 396, vorher 385). Label-Spalte 2.5 (TVF/TVA) bzw. 6.5 (LFO/Tone), Werte-Spalte 14.5 / 30.5 (w3), rechte Labels 19.5, Sus 10.5 / End 26.5, Tabelle Spalten 8.5 + 4*i. Info im Kopf bei 15.5.
- Hüllkurven-Grafik neu aus Fotos: blaues Panel bis y 252, hellbereich y 252..396, Rahmen (80,266,473x118), Zeitachse x 86, Nullpegel y 383, 0.894 px/Level, Startpunkt x 87. RATEN-SKALA (Annahme): Modell x 1.08 (ein Foto: TVA Rate 76 = 39.5 px, Modell 36.5 px) – bitte mit weiteren Fotos (andere Raten/Zoom) prüfen; die Engine-Zeiten bleiben unverändert.
- LFO: SUB-Pulldown (E./C.Source) und COM-Pulldown (Copy/Init/Swap Page PRM) passen zum Foto.
- Mauszeiger in einer Grafik (TVA/TVF/Loop/…, Seiten mit graphAt): rechte Felder zeigen 'Get' / '----' (Foto: Ankerpunkte greifen).
- Zeiger in Grafikboxen: ROM-Zeichen 0xA9 (7 Zeilen, Spitze rechts, linker Balken) in Violett statt des weißen Kreuzes (nur innerhalb der Grafik; Hotspot = oberstes linkes Pixel des Zeigers). Tonkennung (Zeile 3) auch in Ruhe mit kleinem ROM-I.
- Reiter-Hover (Korrektur): MODE/MENU/SUB/COM bei Mouse-over = weiße Fläche, rote Schrift, roter Schatten (wie offen); der rote Vollblock von heute früh entfällt.
- Zeiger korrigiert: Dreieck des ROM-Zeichens 0xAA gespiegelt (7 Zeilen, Spitze rechts, bündig links), ohne Balken/Lücke von 0xA9; Hotspot = oberstes linkes Pixel.
- ROM hat hinter den 256 Zeichen (Offset 0x1000..0x19FF) weitere 153 Glyphen ab 0x1A00 (10 Byte): Tastenbeschriftungen MODE/MENU/SUB/COM, Hände, Symbole, Dreiecke, Transport-Zeichen (Übersicht: Docs/Referenz_S550_ROM/S550_Zusatzzeichen_0x1A00.png, Nr. = Index). Mauszeiger in Grafikboxen = Nr. 109 (ROM 0x1E42, Dreieck nach rechts, 7 Zeilen).
- Zeiger folgt beim Ziehen eines Punkts der Maus (auch außerhalb der Box). Tonkennung: das große römische I unter dem kleinen entfällt (Kopf-Text hat Breite 0). TVF/TVA: schwarze Linie 2 px (y 252..253) zwischen blauem Panel und hellem Grafikblock (Foto, pixelgenau gemessen). Zeigerform noch offen (Nutzer zeichnet sie nach).

## Nachtrag 07.12. – kleines I in der Tone-ID
- Ursache: toneHeader zeichnete die ID zusätzlich statisch (Breite 3) und überdeckte das kleine ROM-I mit dem großen. Jetzt Breite 0 → nur noch das Feld zeichnet (kleines I, Code 8).
- Cursor folgt beim Ziehen (UiState drag), schwarze Linie 2 px bei y 252–253 in TVF/TVA.
- Zeigersymbol: wartet auf die Zeichnung des Users (Hotspot = oberstes linkes Pixel).
- Zeiger: Symbol des Users (5x7, Hotspot oben links) eingebaut (FontRomSpecial.inc, Code 11).
- Zeiger: oberste Zeile fehlte (fromRom first=1), jetzt 0; Form exakt wie Vorlage.
- Reiter (MODE/MENU/SUB/COM, Ruhe + Hover): an ROM-Proportionen (Tabelle 0x1A00, Kacheln 0..19) angepasst: Flaeche y17..34 (18 px), Text 2 px hoeher, Schattenbalken y17..36, Linie y35..36 ab linkem Flaechenrand. Foto = Wahrheit, ROM = pixelgenaue Quelle der Proportionen (User-Entscheid 07.12.).
- Reiter-Text korrigiert: Text y19..32 in Flaeche y17..34 (je 2 px Luft oben/unten).
- Mouse-over-Sprung behoben: Hover-Text war auf 4,75 statt 5 Zellen zentriert (2 px Versatz) -> 5. Dec/Inc/Sel/exit/Get/---- jetzt y17..34 (18 px) mit Text auf derselben Zeile (y19..32) wie die Reiter.
- Zeiger in der Grafik bewegt sich jetzt bei jeder Mausbewegung mit (LivePage::mouseMove meldete nur Aenderungen von Feld/Punkt, nicht der Position).
- macOS-Mauszeiger (S-550) wird in der Grafikbox ausgeblendet (ScreenComponent::updateOsCursor, NoCursor wenn hidePointer), ausserhalb normal; S-760 unveraendert. NICHT kompiliert (JUCE nur auf dem Mac) – bitte beim Bauen pruefen.
- Alle Seiten geprueft (Kopfband): Disk-Seite zeichnete MENU-Reiter an Spalte 9.5 (x 136) statt 8.5 (x 120) mit alter Geometrie -> korrigiert (ROM-Proportionen). Leere helle Buttons jetzt ebenfalls y17..34 (Annahme, kein Foto). OFFEN: Seite Initialize ist noch ein altes Bitmap (PageImages) mit verschobenen Reitern -> braucht Foto. LabelSet: Dec/Inc leer (Seite-Eigenheit, pruefen).

## Wave Draw neu nach 9 Geraetefotos (07.12.)
- Zeilen: Source 3, Window Adrs 4, Zoom 5, Loop 6, Cursor Adrs 10, Data 11 (Labels ab x 56, Werte rechtsbuendig bis x 360, 6 Ziffern ab x 264); Tone-Name x 376, Bank-Zeit x 520 (Zeile 3); Wave Length Zeile 5 x 392, Wert Zeile 6 x 424; "Data" rechtsbuendig bis x 232. Tone-ID mit kleinem ROM-I (Field.smallI).
- Grafik wie waveBox: Rahmen x 70..569 / y 256..392, Belt (obere Rahmenleiste) y 256..264, cyane Linien x 92 / 320 / 548 (2 px), 228 Adressen x 2 px; Nachbar-Samples links/rechts (k = -10..237). Samples sind einzelne 2x2-Punkte (keine Verbindungslinie), gezeichnete rot.
- Belt-Marken 2x6 px (Start/Loop/End + Window Adrs); Belt-Massstab 434 px = ganze Welle (GESCHAETZT aus Foto, Tick 1016 = n/2). Maus auf dem Belt = magenta Balken 2x7, Buttons Adrs/exit.
- Zeiger: Mitte = Pfeil (Draw / Roll D|U), Randzonen = dicker Pfeil links/rechts (ROM 0x1A) mit Adrs/exit; kein Get/----. Roll D/U-Grenze y 339 (GESCHAETZT aus 2 Fotos: Zeiger y 329 -> D, y 349 -> U).
- Data vorzeichenbehaftet, 4 Stellen ("-0006", "0506"); Cursor Adrs/Data leer solange die Maus nicht in der Welle ist.
- COM-Popup: Copy / CLR Window / CLR All (gemischte Schreibweise), SUB und COM beim COM-Menue wie im Foto (SUB sichtbar). Vergleich Foto/Ruhe/COM/SUB/Mitte per cmp.sh sehr gut.
- OFFEN: Zero-Linie (y 328) und Amplitude 58 px je 2048 aus Foto-Mittelpunkt geschaetzt; Zoom-Faktoren.

## Kleines II + Edit-Loop nach Fotos (07.12.)
- Tone-ID Block II mit dem kleinen ROM-II (ROM 0x14, Code 12; Helfer smallToneId in PixelScreen.h): Kopfzeile Zeile 2, Tone-ID-Feld (Ruhe + Hover), Wave Draw.
- Edit-Loop: Zeilen 4..13, Labels x 88 (col 6.5), Werte rechtsbuendig bis x 424 (Feldbreite 7 Zellen), "Loop  Point"/"End   Point" gepolstert (Field.lshow), Loop/Wave Length rechts (Label x 440, Wert x 472), Kopf wie TVF (Name x 88, "A-0.4" x 232; leerer Tone: "Sub --", ohne Name).
- Grafik wie waveBox: Welle x 96..528 mit cyanen Linien an den 0,4-s-Grenzen, Belt-Ticks 2x6 px (Massstab 94 + Wort*436/Laenge, aus 2 Fotos), Mittellinie y 328, Amplitude 58 px/2048. Screen Type 2/3 ohne Welle: kein Kreuz.
- SUB/COM sind auf der Loop-Seite beschriftet (Foto), Menues unbekannt (noch ohne Funktion). WaveLoop teilt die Grafik (Geometrie mitgezogen), Texte dort noch alt.

## UTIL-Combine nach 5 Fotos (07.12.)
- Zeilen 3..11 (Source 1/2, Destination, Wave Bank, S1/S2 Start/End, Search Mode), Labels x 56, Werte rechtsbuendig bis x 360, Tonnamen x 376, Bank-Zeit/"Sub --" x 520, Wave Length x 392/424; Tone-IDs mit kleinen ROM-Zahlen (I / II); Info-Zeile "S1 R.T IA.. IB.. IIA.. IIB.." jetzt Zeile 13 (x 8, 56, 120, 248, 376, 504) und nicht mehr unter dem Grafikblock verdeckt.
- Grafik: Welle x 96..528 (5 cyane Segmentlinien bei 5 Segmenten), Belt-Marken 2x6 px bei 94 + Wort*432/Laenge (Foto: 114 -> 94,6; 57062 von 61440 -> 494,6). Belt-Massstab fuer Loop/Wave Draw auf 432 vereinheitlicht. Leere waveBox ohne Mittellinie.
- SUB-Popup: "Destin" auch bei Combine; N/T in der Gross-Ansicht im Ruhezustand weiss (vorher cyan; Foto).
- Combine: leerer Quell-/Ziel-Ton zeigt in der ID-Spalte "---" (neues Field::dash) und "Sub --" in der eigenen Zeile (Foto 271457b3). Nur per Test geprueft, nicht optisch.
- Grossansicht-Kopf "Source 1  I14 > I14" mit Pfeil-Glyph vorhanden; violett/rote Namens-Markierung (Foto 27008136/b44cd5db) noch nicht nachgebaut.
- Tabs: dreibuchstabige helle Tabs (SUB/COM) 20 px Buchstabenabstand (x+8/28/48), rote Tabs mit rotem Schatten; Dec/Inc/Sel starten eine Zelle (16 px) in der Box (Foto 11:47). Neuer Helfer pages::tabText.
- Palette: es gibt nur noch EIN dunkles Blau (Ink = Panel = Blue = 1a3cff): Tab-Schrift, Schatten, Wellenform-Kasten/Belt und Tasten identisch (Anweisung 11:50).
- FD/IMG Load (Foto 12:06, "Now Loading 47"): Kommandofenster x 320 (vorher 336), 7. Eintrag "Load MIDI II" (noch ohne Funktion: "Not available yet"), Info-Box x 40..264, bündig mit Fenster-Oberkante, Schatten 8/4, Text schwarz; Kopf "Now Loading" Spalte 3.5, Zähler rechtsbündig bis x 280; Quelle->Ziel mit ROM-Pfeil (Glyph 9/10) statt gezeichnetem Dreieck; Systemzeile ohne Disk-System: "S-550 Ver 1.xx Sound/No System" (Spalte 3.5). Gilt auch für HD-Load/Save (gleiche Hilfsfunktion drawXfer). Offen: 5 Label-Zeilen der Disk (Foto Zeile 5 "J.HOFMANN") - Disk-Image liefert nur 12 Zeichen.
- Lade-Pfeil (Glyph 9/10) 1 px höher (dy -1): Oberkante bündig mit den Buchstaben wie im Foto; Abstände Name-Pfeil-ID identisch zum Foto (9 Bildpunkte).
- Lade-Anzeige "FD>I": Zeile 9 -> 10 (Abstand zur Info-Box wie Foto: Oberkante Text 109 px unter Box-Oberkante).
- Gelbe Zeile beim Laden = Systemtext der gerade gelesenen Disk (Datenformat/Version); kein erfundener Platzhalter mehr, leer = keine Zeile.
- IMG/FD Save + Backup: gleiche Lade-Geometrie wie FD Load uebernommen (VERMUTUNG, kein Foto): Kommandofenster x 320 / Photo-Popup, Info-Box x40 y73, Kopf Spalte 3.5, Zaehler bis x 280, Name-Pfeil-ID per drawXfer (Save: Pfeil nach links zur Disk, Backup ohne Pfeil), Systemzeile nur aus Disk. Tests ok. Zum Pruefen: Fotos von Save/Backup.

## FD Load P / FD Save nach 8 Fotos (07.12., 12:44)
- Load P: Feldlayout (Label x 88, P# x 152, "(Del #)" x 202, Werte x 312, Namen x 376); COM-Fenster = Photo-Popup x 320 (wie Load, 16 Zellen); SUB-Popup x 224 / min. Textbreite 160 (12 Zellen), dabei Kopfzeile "Disk  I11" und die normale Seite (keine Grossansicht unter dem Popup, nur nach Sel). Grossansicht Disk: EINE Liste mit 16 Patches (ID x 56, Name x 136, 12 Zellen, gewaehlt = rot mit blauer Schrift), Kopf "Disk I11 > I11" mit normalem grossem I (CellOpts::bigI) statt kleinem ROM-I; Panelhoehe der Grossansicht auf 342 begrenzt. Interne Ansicht (Int) bleibt wie vorher (2 Spalten, keine Fotos).
- Save: Liste um "Save MIDI" ergaenzt (Format jetzt Index 7), "FD Formatting 65" als eine Zeile + Systemzeile (Platzhalter "S-550 Ver 1.xx Sound/No System" nur bei leerem Speicher, Vermutung nach Foto), Kopf-/Meldungsspalte 3.5.
- Offen: FD Load T und Wave-Bank-Zeile (keine Fotos), Load P "Load Patch"/"Delete Patch" Ablaeufe, Save MIDI hat keine Funktion.

## HD Load / DISK-Setup (nach Fotos)
- HdSet: Spalten 3 px nach links (Labels 6.5, Werte 20.5, Namen 24.5, Kopf 2.5/13.5), Pfeile = dicke ROM-Zeiger, Zeile ".IMG" entfernt (nicht im Foto).
- HdLoad Großansicht: Raster 4.5/Abstand 9, Namen weiß, gewählter Slot blau auf rot, Kopf mit ROM-Pfeil, Panelhöhe 342, SUB/COM nur Beschriftung.
- DiskSetup: alle Spalten 3 px links, Systemzeile 7 px links.
- Vermutung: SUB/COM in der HdLoad-Großansicht ohne Funktion.

## S-760 Disk Load (nach Fotos, 07.12.)
- Neu: Overlay "Select Target" (TG[Volm]; 8 Einträge Volume…Perform PRM, Rahmen cyan, x40 y52 w336 h96) und "Select Volume ID" (ID[All]; 66 IDs in 5 Spalten, Rahmen weiß, x104 y36 w416 h152, Tasten ↓/↑, Sort, All, Make). Aufruf per Klick auf TG[..] bzw. ID[..].
- Select Drive: Titel eine Zelle nach links (Spalte 16 wie die Namen).
- ID wählen filtert die Dateiliste der HD-Laufwerke (Floppy/IMG bleibt ungefiltert); "All" hebt den Filter auf.
- Geraten: Target ändert bisher nur die Anzeige TG[..] (Liste bleibt Volume); Sort / Make / ↓↑ ohne Funktion; Statuszeile über Einträgen "Select/-".
- Nicht übernommen: Laufwerksnamen "Chmielus 0x" der Fotos (Gerätedaten des Users); Disk MENU stimmt mit Foto überein.

## S-760 Disk Save (nach 11 Fotos, 07.12.)
- Vergleich Idle, Confirmation (Save: Marked Files / not formatted), Now Formatting, Now Working mit Zähler: stimmt mit den Fotos überein (frühere Messung).
- Neu: Unter der Confirmation steht das Scan-Log "# File Scanning ........" / "#  <[EXIT] for Cancel>" (zwei Leerzeichen, wie Foto), nicht die leere Dateiliste. Gleiche Schreibweise im Disk Load Scan.
- Nicht gebaut: eigene Scan-Phase vor der Confirmation (Pfeil-Animation "⇦⇨⇧⇧⇧" in der Now-Working-Zeile, EXIT bricht ab); Foto 72ef9a94. Log-Abschluss "# Performance File", "# Volume File", "# Disk Number Setting" nach den Samples (Fotos 4ada7ab3) nur teils geprüft.
- Disk Save, Scan-Phase gebaut (SvSt::Scan): Save-Klick -> "!!Now Working" + Pfeile (links, rechts, 3x hoch) + Log "# File Scanning" / "#  <[EXIT] for Cancel>" ca. 1,2 s, dann Confirmation. Rechte Maustaste (EXIT) bricht ab. Dauer 1,2 s geraten.

## S-760 Disk Utility (Foto, 07.12.)
- Seite zeigt jetzt den Körper von Disk Load (TG/ID/CD-Zeile, Dateiliste, Int./Disk ohne "Marked", keine Markierungen) mit den Tasten ParkHds, Restart, Format, ---, VolInfo. TG/ID/CD sind klickbar wie bei Load.
- Ohne Funktion: ParkHds, Restart, Format (gehen auf echte SCSI-Platten, im Plug-in nicht sinnvoll); Dialoge dazu unbekannt (Fotos nötig).

## S-760 Patch-Seiten (4 Fotos, 07.12.)
- Patch Q-Sampling (PatchQS) war nur das OS-Gerüst: jetzt Körper von Perform Q-Sampling (Note-Zeile, Pitch/TVF/TVA, Start/Loop/End, Mode/Orig Key/Length/E.Mode, Klaviatur mit Bereichsbalken), aber für den gewählten Patch (curPatch); ohne "[Part/Ch]"-Klammer, Haupt-Reiter nicht grau, F5 "---". F4 Loop kehrt zur Ausgangsseite zurück (qsFrom).
- Patch Common: Hover auf der Namenszeile: weißer Balken ab Spalte 1 (Dokument-Symbol bleibt cyan), Text dunkelblau (Foto). Patch Common Layout und Patch Control stimmten schon.
- Geraten: F2 MoveSet, F1 Smpling, MIDISel wie bei Perform QS; F3-Schreibweisen; Hover-Look der Namenszeile auf Partial-Seiten nicht angepasst (kein Foto).

## S-760 Partial Common / SMT / LFO / Q-Sampling (07.12., 4 Fotos)
- Common, LFO, SMT waren leere Gerüste, jetzt mit Kopf (Nummer/Name/Used), Werten (Spalte 14-19), Slidern (Rail 360-616, wie Patch-Seiten), Hover-Zeile invertiert (wie Patch Common, für Partial nicht belegt = Annahme).
- Common: Level, Panning, Output (A-D,1-8), Coarse, Fine, SMT Vel Ctrl; Info "[A~D,1~8]" (Foto), Tastatur ohne Bereichsbalken.
- LFO: Waveform, Rate, Detune, Delay, Key Follow, Key Sync, 4 Depths. SMT: Zeilen 8-11 (K.F/C.T/F.T), 14-17 (Pan/Lev/Vel.L/Vel.H/Fade.L/Fade.H), Velocity-Graph (Kasten 176,152,288x40; 2 px je Stufe; Linie voll = Sample, gepunktet = leer), F2 "Mono" (ohne Funktion).
- Q-Sampling gefüllt: leere Slots "-- ------Off-------", K.F, Start/Loop/End, Mode, E.Mode [ Mono ], F4 Loop (öffnet Loop&Smoothing, Exit zurück).
- Neu gelesen von Disk: K.F (+2), Fade L/H (+8/+10) der SMT-Slots (aus Testdisketten geraten). NICHT auf Disk (Default, nicht gespeichert): Common Pan/Out/Coarse/Fine/SMT-Vel, LFO Detune/KeyFollow/Pan.
- Geraten: Slider-Skalen (Delay 127, Key Follow 63), Pan-Sonderwerte Rnd/Ky+/Ky-/Alt (33-36), K.F in 1/8 (8 = Norm, 0 = Off), SMT-Sample-Namensklick ohne Funktion.
- Slider (alle Partial/Patch-Seiten): ein gemeinsamer Zeichenweg (partSlider), Marker wie auf den Patch-Seiten optimiert (flaches Dreieck, 2-px-Raster); Partial-Schienen weiß (Korrektur des Nutzers), beim Ziehen färbt sich die Schiene rot (Annahme: ganze Schiene).
- Kopfzeile: Klammern und Nummer neben dem Dokument-Symbol sind weiß (Partial-Seiten, Patch-Seiten, Sampling, Patch Split-Notenzeile); nur das Symbol bleibt cyan. Partial-QS-Werte weiß (Foto).
- Velo "2,/" (Partial QS, Perform/Patch QS): Komma belegt eine ganze Zelle (textPx), Zeichen 35-37 wie die Zahlen darüber.
- Slider-Schienen überall gelb (Korrektur des Nutzers, ersetzt "weiß").
- Partial SMT nach 3 weiteren Fotos: Name-Zeile beim Überfahren = weißer Balken (Spalte 6-24, dunkler Text, Dec/Inc ändert die Sample-Nummer, -1 = Off); Velocity-Graph: Linie je Slot (Zeilen 165/170/175/180), voller Pegel 3 px, Fade-Bereiche als zwei dünne Linien, Slot unter dem Zeiger rot (Annahme: jedes Feld des Slots), leere Slots gepunktet; gelber Pfeil (10 px breit, Zeilen 160-162) bei der Velocity der letzten Note (Host-MIDI, Ui::lastVel; ohne Note kein Pfeil). Used = je Sample auf 0,1 s aufgerundet (4 Samples = 0,5sec).
- Fade-Bytes (+8/+10) im Slot weiter geraten: die Testdiskette hat nur Nullen, Foto-Disk (MOO:G) fehlt zum Prüfen.
- Mit 3 Fotos der Rock-MLT-Diskette (Partial 14/13/6) geprüft: Pan, Level, Tune (C.T/F.T), Vel, Fade L/H stimmen mit den gelesenen Bytes überein (Fade +8/+10 damit bestätigt). Used = Blöcke der Samples * 0,1 s (34 Blöcke = 3,4sec, 10 = 1,0, 14 = 1,4): gilt jetzt für Partial-Kopf, Partial-QS, Patch-Kopf, Perform-/Patch-QS. Sample-Nummern in SMT und QS in schmalen OS-Ziffern (textOs, Nummer rechtsbündig in 3 Zellen).

## System Parameter 1/2 (Foto-Abgleich)
- Neue Seite SysPRM2 ("System Parameter2", OsPages.inc ergänzt), Titel "System Parameter1/2". Wave-Memory-Zeile (Zeile 4) und Information-Zeile (Zeile 5, Werteliste des Feldes unter dem Zeiger, rechtsbündig, Kommas = volle Zelle).
- Hover = ganze Zeile weiße Leiste Spalte 3-36, Text blau (wie Patch Common); Preview Note#/Velocity: nur die 3-Zellen-Zahl. Status "Dec/Inc", Page-Box "Prev/Next" (links zurück, rechts weiter). Werte per Klick/Rad (ids 200-229 in envFieldAt/envRef), Zeiger über Feldern versteckt.
- Geraten (nicht im Foto): Info-Texte von Frequency, Tune, Level, LCD, Assign, Time Display, Recover, Analog Monitor, Note# (A_0~C_8); Wertebereiche aus dem Handbuch.
- Master Tune/Level/Booster/Frequency, LCD Contrast, Output Mode, Preview und Controller (Exec) wirken noch nicht auf Engine/Bedienung.
- Exec (Seite 2): bleibt ohne Funktion, nur Initialisierung eines angeschlossenen Controllers (Hinweis des Nutzers).

## System SCSI (Foto-Abgleich)
- Seite SysSCSI: Werte (ID 7, Initial Drive SCSI:2, Initial Volume Off, Boot Drive SCSI:2, Fast Delete/Overwrite/CDP Off), Hover-Leiste, Info '0~7' (Foto). SCSI-Information-Kasten = statische Kopie des Fotos (HD0-HD6 Chmielus, ME7 S-760 Self, FDD); Punkt bei dem im Disk-Menü aktiven Laufwerk (diskCd; Nutzerangabe). Info-Texte der übrigen Felder geraten; Werte nur Anzeige.
- SCSI-Info-Texte gegen Handbuch (S.3-93..3-96) geprüft: Boot Drive hat Default/Floppy/SCSI:0-7 (Anzeige im Foto SCSI:2); Fast Delete/Overwrite [Off][On] bestätigt (Handbuch führt Overwrite als [On],[Off]); CDP Driver Type steht nicht im Handbuch (Off im Foto, Werte geraten).
- Wirkung von Fast Delete Mode / Overwrite Switch aus dem Handbuch (Adv. 3-95/3-96, Basic 8-12) in TODO eingetragen.

## Overwrite Switch / "Same Name! Overwrite?" (nach Handbuch, Bild folgt)
- Disk Load ohne Löschen ("Clear Internal Memory: No") prüft jetzt gleiche Namen (Perf/Patch/Partial/Sample) gegen den Speicher: Overwrite Switch Off (Werkseinstellung) -> Dialog "Same Name! Overwrite?" (Yes = gleichnamige Sounds im Speicher ersetzen, No = nur anders benannte laden, Cancel); On -> ohne Frage überschreiben. Layout wie der Clear-Dialog, Text geraten (Handbuch nennt nur den Wortlaut).
- appendVolume(d, s, policy): 0 alles anhängen, 1 ersetzen, 2 überspringen (Referenzen der neuen oberen Sounds zeigen auf die vorhandenen). Bei "No" werden gleichnamige Samples auch nicht im Load-Log gezählt.
- Save/Disk Copy: Handbuch nennt die Frage nur für SCSI-Ziele; unser Save geht nur auf Disk-Image, daher dort keine Abfrage.

## System MIDI (Foto-Abgleich, 9 Fotos)
- Seite SysMIDI: Control Channel, Control Mode, MIDI Out/Thru, Device ID, Exclusive RX, Interval, Sample Dump Source (Sample-Symbol + Nummer + Name, Hover-Leiste Spalte 16-36, Information = Rate + Länge des Samples, Titelknopf wird "Sampl"), EQ-Tabelle H.F/H.G/L.F/L.G für EQ 1-8 (Control-Nummern 78../24../70../16.. wie im Foto, editierbar). Info-Zeile: Control Mode "Perf Only,Perf/Vol" und Interval "Total  32Kbyte" nach Foto, Rest aus dem Handbuch geraten.
- F2 SmpDump / F3 SysDump / F4 VolDump: Dialog "Volume/System/Sample Dump - Now Transmitting" mit Zähler, Meldezeile "!!Now Transmitting" (Tabs/Mark/Jump/Com cyan, Titelknopf Muted bzw. Pform bei Sample Dump), danach "!!Complete". Sample-Dump-Zähler = Pakete zu 40 Wörtern (Foto: 228 bei 0,3 s / 30 kHz). Volume-Dump-Zähler-Einheit geraten.
- Es wird noch KEIN MIDI-SysEx gesendet (nur Anzeige); Interval-Stufen (16..128 in 16er-Schritten, All) und EQ-Control-Bereich 1-95 sind geraten; "Continue Volume Dump?" bei Interval fehlt.

## System Volume ID (Fotos 07.12.)
- Seite gebaut: Wave-Zeile, Volume Name [ID:Name] (Klick -> ASCII-Tastatur mit ganzem Namen, Return setzt ID+Name), Volume ID [XXX] for: (Klick -> Select Volume ID, Status Sel/Del, F2 "---" laut Handbuch; Make -> ASCII-Tastatur ueber der Liste (Foto), Puffer = ID unter dem Listen-Cursor + ":" (Zahlen rechtsbuendig, Foto " 60:"), Cursor Zelle 0, Return legt die neue ID an und waehlt sie; Liste zeigt nur 65 Eintraege, neue IDs ggf. unsichtbar - geraten), 5 Haekchen-Punkte (Volume/Performance links, Patch/Partial/Sample rechts), Status "Mark/---", F1 AllOn/AllOff, F3 Exec.
- Exec ersetzt die 3 Buchstaben vor dem ':' der markierten Arten; nichts markiert = Art unter dem Cursor (geraten).
- Geraten: Hover von Volume Name/ID-Feld, Status "List/---"/"Open/---", Exec-Details. Bildschirmrest (Dialog hinter der ASCII-Tastatur) im Foto nicht nachgebildet.

## LD/SV System PRM (Foto 07.12.)
- Ruhezustand nach Foto angepasst: Wave-Zeile (Spalten wie bei System PRM), Titel "S-760 System Parameter" Zeile 9 Spalte 8, Klammerzeile Zeile 11 ("[" Sp. 9, 17 Striche ab Sp. 11, "]" Sp. 29), Status "---/---", Tasten LoadPRM/---/SavePRM/---/VolInfo.
- Offen: Load/Save-Ablauf (Dialoge, Dateiname) noch ohne Fotos, ohne Funktion.

## Sample-Menue, leere Grundeinstellung (15 Fotos 08.12.)
- Gebaut nach Fotos: Combine, Mixing, Insert, Area Erase, Cut & Splice, Bit Convert, Time Stretch, Rate Convert, Comp/Expand, D.Filter, Auto Trun/Norm (drawSampleOp, Labels aus OS-Skelett, Werte/Pfeile/Fenster/Tasten ergaenzt), gemeinsame Funktionen drawSampHead + sampleGraphs (3 Fenster-Varianten: Truncate/Cut/Area; Bit/TimeStretch mit kuerzerer Uebersicht; Combine/Mixing/Insert mit zwei Gruppen im Abstand 40).
- Aus Fotos korrigiert: "Exec"-Taste beginnt 17 px im Tastenfeld (Sample-Seiten, inkl. Truncate/Loop&Smoothing), Sampling-Tab zeigt im Ruhezustand "Muted", EQ-Frequenz "6,0k" (Komma = schmales Zeichen), Pegelkasten 436 px breit.
- Gemessen, nicht geraten: Positionen aller Texte/Rahmen (Zellraster-Diff gegen Foto, Mauszeiger im Foto ignoriert). Geraten: Farben der Strich-Werte (weiss/cyan nach Truncate), Zeitstreifen in Time Stretch (cyan Balken 42 px, statisch).
- Nur leerer Zustand: keine Funktion, kein Sample gewaehlt (Felder, Werte, Exec, Search, Recover, W.Graph).
- Pegelanzeige (Sampling, Foto 08.12., 4-fach ueberabgetastet vermessen): Positionsrahmen geschlossen, 12 px breit (x 227-238), 6 Zeilen hoch, Seiten 2 px, Innenraum = Hintergrund, Punkt 4x1 (Rahmen y+3, ungelit x+3); Abstand 16 px / 8 Zeilen. Foto-Rahmenfarbe ist gedimmt, wir bleiben bei Palette-Cyan.

- Pegelanzeige Punkte (exakt vermessen, Foto 4afcde6b, Kalibrierung ox 165.55/oy 165.89, Skala 2.6453/3.834 aus Tastenkanten): schwarzer Punkt 4 breit x 2 hoch, x+2..x+5, Zeilen y+2..y+3 (Fit 30 Punkte, Fehler 170 vs. 4x1 ~460). Gilt für leer und im Rahmen.
- Pegelanzeige Punkt auf Wunsch 4x4 (quadratisch, y+1..y+4); Messung ergab 4x2 – bewusst vom Messwert abweichend.
- Pegelanzeige Punkt: 6x2, gleicher Abstand (1 px) zum cyan Rahmen oben/unten/links/rechts (Wunsch, ersetzt 4x4).
- Sampling Taste F1 'New' zentriert (Ursprung 32 px, Foto-Tinte 34,2..79,9), F3 'Ready' Ursprung 17 (Foto 275,8..351,4); gemessen an Foto 4afcde6b.
- Sampling Input-Left/Right Werte: eigene kleine Schrift (2 px/Spalte, 6 Zeilen, Glyphen 0 1 2 6 . k aus Foto 4afcde6b gemessen; Abstände Ziffer-Ziffer 6, Ziffer-Punkt 4, Punkt-Ziffer 2, Ziffer-k 4; Ziffern enden 4 px vor Feldende, k bündig). Glyphen 3 4 5 7 8 9 - + noch NICHT gemessen (Fallback ROM) -> Foto mit anderen EQ-Werten nötig.
- KORREKTUR Input-EQ-Schrift: die kleinen Ziffern sind die schmalen OS-Ziffern (FontS760Lo, Code 0x0F+Ziffer) mit je Spalte v|v>>1 (1 Spalte nach rechts verschmiert), 6 Zeilen; Punkt und k bleiben nach Foto. Alle Ziffern 0-9 jetzt aus dem ROM (nicht mehr nur 0 1 2 6); '-'/'+' weiter Platzhalter (ROM-Normalglyph). Abstände Ziffer-Ziffer 6 nur an 1-2-0 gemessen.
- FINAL Input-EQ-Schrift: Zeichensatz-Ebene 0x80-0xFF (FontS760Hi): Ziffer = 0xE0+d, '.d' = 0xD0+d (Punkt+Ziffer in EINER Zelle), k = 0xDC, '-' 0xDA, '+' 0xDB; normale 16-px-Zellen, rechtsbündig im Feld. '6.0k' = E6 D0 DC (Zellen 17-19), '120' = E1 E2 E0. Ersetzt die verschmierten Ziffern (Foto 4afcde6b, alle 9 Tintenpositionen +-1 px identisch). Vom User bestätigt.

## REGEL (User 08.12., gilt IMMER)
- Bei JEDER Schrift/Zeichen/Symbol/Ziffer ZUERST in ALLEN Zeichensatz-Quellen des ROM/OS suchen, bevor etwas gezeichnet, vermessen oder geschätzt wird: OS-Tabelle 0x89400 (Dünn- und Fett-Ebene, 24 Byte/Zeichen), ROM 0x800, FontS760.inc / Lo (0x00-0x1F) / Hi (0x80-0xFF) / Sym, Zeichensatz-Tafel (fontsheet). Die Hi-Ebene hat u.a. kleine Ziffern (0xE0+d, 0xD0+d mit Punkt, 0xF0+d), k = 0xDC, Quader/Rahmen und dicken Punkt (z.B. Pegelanzeige). Erst wenn dort nichts passt: Foto vermessen (und als Annahme kennzeichnen).
- Zusätzlich: exakte Vermessung der Vorlage ist Pflicht, keine Schätzung.
- Pegelanzeige jetzt aus ROM-Zeichen: Quader = Hi 0x95 (12x6 px), Punkt = Hi 0x9f (4x2 px), Zellraster x 224+16k / y 160+8r (Spalte 14+k, Zeile 20+r). Bild pixelgleich zur vorher vermessenen Version -> Vermessung bestätigt die ROM-Glyphen.
- Datei-Icon (Dokument mit abgeschnittener Ecke) = ROM-Glyph Hi 0xAB (Bytes 7C 46 42 42 42 7E), exakt identisch mit unserem Code 0x04 (vorher nach Foto gezeichnet). Die Mouse-over-Variante (Code 0x7F, Rahmen + gefülltes Dokument) ist NICHT im ROM gefunden, bleibt Foto-Nachbau. Quader Pegel = 0x95, Punkt = 0x9f.
- REGEL (User 08.12.): NIEMALS ein verzerrtes Bild zeigen. Jedes Ausgabebild (Screenshots der Emulation, Vergleiche, Zooms) im echten Seitenverhältnis des Geräts: ein Canvas-Pixel ist 2,645 : 3,83 (Breite : Höhe = 1 : 1,448) groß, d.h. 640x200 wird 1280x580 (nicht 1280x400). Nur cmp8.sh bzw. dieses Verhältnis benutzen; bei reinen Pixel-Zooms (Glyph-Tabellen) ganzzahlig gleich skalieren und das dazusagen.

## Foto-Archiv (08.12.)
- Docs/Fotos/: Alle_Uploads (alle bisher gesendeten Fotos, Originalnamen), Sampling/ (benannt), INDEX.md (Kalibrierung + Stand je Foto). Neue Fotos sofort ablegen und in INDEX.md eintragen; bei jedem Befund in den Notizen den Foto-Namen angeben. Größe egal (User lädt am Sitzungsende). Zip "alles sichern" enthält das Archiv.
- Sampling-Seite 08.12. (Tagesbilanz): Pegel Quader 0x95 / Punkt 0x9f (ROM), Taste New (Ursprung 32) und Ready (Ursprung 17), Input-EQ-Werte aus Hi-Ebene (0xE0+d Ziffer, 0xD0+d ".d", 0xDC k, 0xDA -, 0xDB +), Datei-Icon = Hi 0xAB. Regeln: ROM-Zeichensätze zuerst, exakte Vermessung, nie verzerrte Bilder.

## Loop&Smoothing mit Sample (Sample-Menü, Foto bd493bcc, 08.12.)
- Wellenstreifen: 208 Spalten à 2 logische px, px(pos)=32+2*floor(pos*208/words); Amplitude floor(x*6) oben und unten; Bin-Grenzen +4 Wörter verschoben (Fit: 196/205 oben, 194/205 unten identisch). Bin-Versatz ist ein FIT, keine ROM-Regel.
- Übersicht Ende x=448, Marker-Box x 440..447 Zeilen 118-120, Mittellinie 145, rote Start-Pfeil, "Mono" Taste, leerer Zoom.
- Hover über Wertfeld (Mode/Fine/Tune rechts): ganze rechte Hälfte der Zeile (Spalte 22-39) graue Leiste (=White), Label+Wert blau; Status oben rechts "Dec/Inc".
- GERATEN (markiert): lsGraph/W.Graph-Auslöser, "Mono" immer angezeigt (alle Samples mono; Stereo = -L/-R).
- Offene Abweichungen: Spalten-Einzelzeilen (Foto-Bloom K/B in Zeilen 112/124/191 ignorieren).
- Cyan-Balken der Übersicht (erste gelbe Box) beginnt jetzt direkt am Rahmen (x=32), Lücke von 2 px entfernt (a0=max(32,..)).

## Auto Trun/Norm mit Samples (Foto 5e0dfbce, 08.12.)
- Liste: Nr. rechtsbündig Sp. 5-7, ':' Sp. 8, Häkchen Sp. 9 = ROM Hi 0x90 (Bytes identisch zum Foto), Name Sp. 10-25 (16 Zeichen, ':' gehört zum Namen), Zeit Sp. 28-31 rechtsbündig + 's' Sp. 32; Format ".3s" (Punkt statt Komma, ohne führende 0), "1.1s".
- Remaining = freie Zeit abgerundet (341,9sec).
- Hover über Mode: graue Leiste Sp. 1-24, "Mode"/"Truncate-Normalize" blau, Status oben rechts "Dec/Inc".
- Zeile 7 (Kopfleiste) im Fotovergleich zeigt nur Foto-Bloom (Scanlinien-Lücken Zeile 47/56), kein Fehler.
- GERATEN: Häkchen (4 und 7 im Foto) = Markierung per Klick auf die Zeile, AllOn markiert alle/keine; die Liste zeigt die ersten 16 Samples (Scrollen unbekannt); Label AllOn wechselt nicht.
- Auto Trun/Norm Markierung vereinheitlicht mit Copy MIDI/EQ / Listen Delete / Disk Save: Klick auf Zeile = Mark (Status "Mark/---"), F1 AllOn/AllOff schaltet alle und das Label wechselt nur über F1 (Haken = ROM 0x90, wie auf den anderen Seiten).

## OFFEN: Disk-Seiten Markierung kontrollieren (08.12.)
- Disk Load / Disk Save: Verhalten von F1 AllOn/AllOff und Label noch gegen Fotos/Handbuch prüfen (aktuell: Label bleibt AllOn, F1 = markAll(diskMarks != 0xFFFF)). Vergleich mit Copy MIDI/EQ, Listen Delete, Auto Trun/Norm (dort: Label wechselt über F1) und Sys Vol ID (Label wechselt, wenn alle markiert). Vereinheitlichen, sobald Fotos vorliegen.

## Auto Trun/Norm gescrollt (Foto 03799cfe: Samples 23-38, 08.12.)
- Leere Slots (35-38): Nr. Sp. 5-7, '-' Sp. 10, ':' Sp. 13, Nr. nochmal Sp. 23-25, "---" Sp. 28-30, 's' Sp. 32 = der bisherige Leerseiten-Platzhalter ist damit am Foto bestätigt.
- Zeit der Liste = Anzahl Speicherblöcke / 10 (blocks, Offset +0x2a): passt auf alle 28 Fotowerte. Die exakte Länge (Wörter/Rate) ergäbe bei 24/25 ".5s" statt ".4s" und bei 26 ".3s" statt ".4s". OFFEN: prüfen, ob "Length" auf Loop&Smoothing/Sampling ebenfalls blocks/10 ist (Foto eines Samples mit ceil(sec) != blocks/10, z. B. Sample 24 oder 26).
- Namen: Byte 0x7F im Namen (Stereo-Paare "Gate K1<7F>R", "Ind Sn <7F>L") = ROM-Glyph 0x7F, dicker Strich (Zeilen 3+4 = 0x3F, OS-Tabelle 0x89400; im Foto als "K1-R" / "-L"). Parser (S760Disk.cpp) hat 0x7F bisher zu Leerzeichen gemacht -> jetzt erhalten; Screen::glyphRows 0x7F = ROM-Glyph. Das Maus-Symbol (Sym, Foto-Rekonstruktion) liegt jetzt auf Code 28 statt 0x7F.
- Nummernfeld: Hover = beide Ziffern der Zifferngruppe invers (wie Sampling-Nummer, Gruppen zu 2 Ziffern von rechts, Schritt 1 / 100), Status "Dec/Inc". BESTÄTIGT (User): Links-/Rechtsklick bzw. Maustaste gedrückt halten verringert/erhöht den Wert und scrollt so durch die Liste (Wiederholung über holdDir; Listenanfang 0..496, Schritt = Gruppenschritt 1/100; Mausrad ebenso).
- Markierungen jetzt pro Sample (512 Bits), nicht pro sichtbarer Zeile.

## Auto Trun/Norm: Modus + Zeilen-Hover (Foto 65ed3f0f, 08.12.)
- Mode hat 3 Werte (OS-Tabelle 0xc07cb, Reihenfolge): "Truncate-Normalize", "Truncate", "Normalize". Foto: Mode = "Truncate" (Text endet nach Spalte 13). Dec/Inc (Klick links/rechts, Halten, Rad) stuft ohne Umlauf durch die 3 Werte.
- Zeilen-Hover (Samples): grauer Balken nur über den Namen Sp. 10-25 (Rahmen 1 px Zeile 72-79 bei Zeile 9), Name blau, Status oben rechts "Mark/---". Klick markiert (Häkchen Sp. 9 bleibt).
- GERATEN: Verhalten der Seite bei Mode "Normalize" (Fade-Anzeige etc. unverändert gelassen); Fade On/Off per Dec/Inc umschaltbar mit invertierter Hover-Darstellung; Markier-Klick nur auf Sp. 9-25 (nicht auf der Zeitspalte).
- Zeile 7 im dc-Vergleich = Foto-Bloom der Kopfleiste (kein Fehler); Zeile 9 Sp. 16/20/23: Einzelpixel-Klassifizierung.

## Auto Trun/Norm: Exec-Meldungen + Normalize (Foto b719c6ae, 08.12.)
- Nach Exec: Meldungszeile (Zeile 2, gelb): erst "!!Now Working" (OS-Meldungstabelle 0xb9213, Optik wie Disk Save), danach "!!Complete" (Foto, "!!" Zeilen 17-20 + 22 wie auf Copy MIDI/EQ). Simulation 1,2 s (GERATEN). Die Meldung verschwindet bei Mode-/Fade-Änderung und Seitenwechsel (GERATEN).
- Mode "Normalize" (Foto, Hover-Balken Sp. 1-24, Text blau); Fade bleibt "On" und sichtbar, Remaining 341,9sec; Liste 1-16 ohne Häkchen.
- GERATEN: Exec läuft auch ohne Markierung durch; die eigentliche Funktion (Truncate/Normalize der markierten Samples) ist noch nicht gebaut -> TODO_Offene_Bedienung.

## Time Stretch mit Sample 1 (Foto f27fb15c, 08.12.) – Pixel für Pixel nach Foto
- Grafik (alle Linien 1 px, Gelb, schwarzes Feld): Overview Zeilen 113-119 (Cyan-Balken 115-117, x 32..447 = 208 Bildschirmpixel wie Loop-Seite, schwarz danach), Strip 121-152 mit dicker Linie 124-125, Zoom-Box links 125-152 (x 10-25), Mittellinie Zeile 138 (weiss, ganze Breite), Detail wie Loop-Seite (Klammer 154..157, Rahmen 158-190). Frühere "kind 1"-Geometrie (Overview 113-120, Strip 122-153) war nur zellgenau gemessen und ist ersetzt.
- Welle: Spalten wie Loop-Seite (Bin-Versatz +4 Wörter, 4 = bester Fit), Amplitude floor(x*22) oben und unten (Zeilen 126-151); 5303 von 5408 Strip-Pixeln identisch.
- Werte: From 0 / To 12259 (Spalte 14-18 rechtsbündig), [ST ] / [End] (Brackets gelb, ST/End cyan), Length 12259, -Time 0.408s (= Wörter / Samplerate, auf ms abgeschnitten; 30 kHz = Frequenzcode 4), Ratio 100%, Fade 20, Mode Manual, Cor 0 / Fin 0, Length 12259 + 0.408s, Total 13824 + 0.460s.
- Total = auf 4608-Wort-Blöcke aufgerundete Gesamtlänge (3 Blöcke = 13824 passt zu blocks=3); Rate-Tabelle für die Zeit: 48/44.1/24/22.05/30/15/32/16 kHz nach Frequenzcode.
- Pfeil From rot = bearbeiteter Punkt, To cyan. Hover über From/To-Wert: Zweier-Ziffern-Gruppe invers (Foto: "59" bei To), Status "Dec/Inc"; Dec/Inc (Klick links/rechts, Halten, Rad) verändert From/To um 1 / 100 / 10000 (GERATEN, wie Sampling-Nummer / Auto Trun/Norm-Liste).
- Tasten: Search | □KeyStr (nur mit Sample, sonst ---) | --- | Recover | Exec.
- GERATEN: To-Vorgabe = Ende der Sustain-Loop (susE = 12259), "End"/"ST" = Punktnamen, Total-Formel, Ratio/Fade/Mode/Cor/Fin noch nicht editierbar, Exec/Search ohne Funktion, "Fast" im Geschwindigkeits-Feld (Foto).
- OFFEN (alle Sample-Seiten): Kopfzeile "Length: 0,3sec/341,9sec" ist im Foto ca. 1 Zelle schmaler als bei uns (Zelle Zeile 5 Spalte 23 weicht ab, auch auf der Loop-Seite). Ursache unbekannt (Komma-Glyph?), ROM-Zeichensätze prüfen.
- OFFEN: Detail-Klammer der anderen Sample-Seiten (Area Erase, Cut&Splice, Bit Convert usw.) liegt in unserem Code bei 155..157; Time-Stretch-Foto und Loop-Foto zeigen 154..157 – beim nächsten Foto dieser Seiten prüfen.

## Time Stretch – Search-Bild und "Can't Execute" (Fotos 36ee1fb6, d7b28a8f, 13438c6e)
- F1 "Search" öffnet das Search-Bild (Keys: ---, KeyStr, ---, ---, Param; Tabs/Top-Menü gedimmt, Status "---/---"). Geometrie aus Foto 36ee1fb6 vermessen: Übersicht Rows 49-102 (Wellenform 261 Spalten x 32..554, floor(s*32/32768), Mitte Zeile 82), Zeile 13 "[ From To ]: <Wert> D: <Wert>", Detail-Block Rows 118-182, "Zoom X:--- Y:--- L:---" + "[Norm1]" Row 23. Zell-Diff: sauber (nur Header-Zelle bekannt).
- Exec bei Ratio = 100% → Dialog "Confirmation / Can't Execute. / Ratio = 100%" mit einzelnem OK (Foto d7b28a8f); Tab "Muted" rot, Tabs gedimmt; auch "From-To = 0" bei Länge 0 (Text aus OS-Tabelle). Status über Exec: "Execute/-".
- Foto 13438c6e: From/To nach Search als "***" statt ST/End; Cyan-Balken in der Übersicht von From bis To.
- GERATEN/OFFEN: Bedeutung der roten Linie (Position fest 8175), Cyan-Balken-Ende im Search-Bild (x 540), D = From − To, Search-Funktion selbst (Suchalgorithmus), Exec-Ablauf bei Ratio ≠ 100 (Working → Complete), "gedrückte" Taste (schwarz) nicht umgesetzt.

## Time Stretch – Exec, Working, Search mit Zoom, Rückkehr (Fotos 98cd7098, 2e73d496, 8e3aa137, 0dbfcb7a)
Reihenfolge der Fotos: Working (98cd7098) → nach Exec (2e73d496) → Search mit Zoom (8e3aa137) → zurück in Param (0dbfcb7a). Alle in Docs/Fotos archiviert.
- **Rechnung (aus allen vier Fotos belegt):** Länge = Wörter(To−From); gestreckt = floor(Länge × Ratio/100) (10201→4692, 6750→3105, 2369→1089); Total = Block-Wörter − Länge + gestreckt, NICHT auf Blöcke gerundet (13824−10201+4692 = 8315; 9216−6750+3105 = 5571; 9216−2369+1089 = 7936). Block-Wörter = Blöcke × 4608 (3 → 2 Blöcke nach Exec). Zeiten = Wörter/30000 auf ms abgeschnitten (2369 → 0.078s).
- **Nach Exec:** From 0 [ST], To = neues Ende 6750 [End] (altes Ende 12259 − 10201 + 4692 = 6750), Header "Length 0,2sec/342,0sec" → die Header-Länge ist **Blöcke/10** (2 Blöcke = 0,2; bestätigt), frei 341,9 → 342,0 (ein Block frei). Ratio 46%, Fade "****", Mode Auto bleiben.
- **Working:** Meldezeile "!!Now Working" gelb + ".0" cyan (Spalte 19/20, Bedeutung GERATEN: Restzeit), Tab "Muted" rot, Menü nicht gedimmt, Status "---/---", Eingaben gesperrt, Überblick ohne Zoom-Fenster aber mit roter Cursorlinie. Danach "Complete" (Dauer 1,2 s / 1,5 s GERATEN).
- **Detailkurve (Foto 8e3aa137, per Korrelation gefittet r=0.95):** ein Wort pro Bildschirm-Pixel (Schritt exakt 1,0) ab Cursor−67, die rote Linie sitzt auf Pixel 67 (x=182). Die Kurve entspricht dem ALTEN Sample (Position 11307 im alten Sample) → Exec streckt über ganze Perioden (Zyklen wiederholen/weglassen), die lokale Wellenform bleibt gleich. Y:Max: Spitze = 0,9 × halbe Höhe (±28 von ±31 im Search, ±14 von 15 im Hauptbild). Nulllinie Search Zeile 149, Hauptbild Zeile 174.
- **Überblicks-Skala:** Hauptbild Wörter/234,5 pro Pixel (59 → 39), Search Wörter/294,1 (47 → 31). Zoom-Fenster (Cyan, Welle darin Blau): Breite Search 9 Pixel, Hauptbild 8 (Fenster = 272 Wörter). End-Marker (weiße Senkrechte bis zur Mittellinie) bei "End", wenn die Daten vorher aufhören (Daten enden ~200 Wörter vor "End").
- **Search-Bild mit Zoom:** Kurvenrahmen Magenta (Zeile 118/182, x 46/590), Zoom X: zwei 11×7-Pixel-Symbole (Doppelpfeil, zwei gegeneinander zeigende Spitzen; Pixelbild im Code), Y:Max weiß, L:---, [Norm1]; Mittellinie über die ganze Breite; Maus über der Kurve: Status "Mark/Set". Im Hauptbild (Foto 0dbfcb7a): [Norm1] statt [ Fast], gleiche Symbole bei X:, "Max".
- **Bedienung (neu):** Ratio, Fade (nur Manual) und Mode (Manual/Auto) per Links/Rechts-Klick, Halten, Rad; Klick in die Search-Übersicht setzt den Cursor + Zoom (Cor/Fin = −13/−44 dabei GERATEN). F1 zeigt "---" bei Mode Auto (aus den Fotos geschlossen, GERATEN).
- **GERATEN/OFFEN:** Stretch-Algorithmus (Periodenerkennung per Autokorrelation, Block-Kopie, kein Crossfade); wofür Mark/Set und was D bedeutet (From−To passt NICHT: −4159 bei From 4381, −3524 bei 1753 → andere Regel); wie Cor/Fin entstehen; Position des Cursors nach dem Suchen; Bereich Ratio (1–200 geraten).

## Time Stretch – Ratio 400% mit Hover (Foto 717f1491)
- Zeiger auf der Ratio-Zeile: weißer Balken über die ganze Zeile (Spalte 26-38), Label und Wert blau, Status "Dec/Inc". Umgesetzt (Ratio/Fade/Mode: ganze Zeile ist das Feld); Ratio-Bereich bis 400 (Obergrenze GERATEN).
- Rechnung bestätigt: 2369 × 400% = 9476, Total 9216 − 2369 + 9476 = 16323, Zeit 0.315s.
- OFFEN (nicht umgesetzt): Cor 24 / Fin 0 (bei Ratio 46 waren es −13/−44 → hängen von Ratio oder Position ab); Zoom Y zeigt "5" statt "Max", das Zoom-Fenster im Überblick ist viel breiter (~57 Spalten) und die Detailkurve stark gestaucht/übersteuert → Zoom X/Y-Stufen brauchen weitere Fotos.

## Time Stretch – Zoom Y 1..4 (Fotos 045c966c Y:1, cd7d09e9 Y:2, 3be731c7 Y:3, c5f54258 Y:4; dazu 717f1491 Y:5)
- Y-Wert (Hauptbild Zeile 19 Spalte 35-37, Search Zeile 23 Spalte 22-24): Zeiger darauf → weißer Balken über 3 Zellen, Zahl rechtsbündig blau, Status "Dec/Inc". Umgesetzt (Max, 1..5; Reihenfolge Max→1→…→5 GERATEN).
- Je kleiner die Zahl, desto größer die Verstärkung (Y:1 stark übersteuert, Y:5 fast voll). Gain-Regel GERATEN: Y:5 = halbe Höhe bei 16384, jeder Schritt nach unten ×2. Kurve wird an der Boxkante abgeschnitten.
- Bei Zahlen-Y ist die Detailkurve eine Balkenkurve (min/max je Pixel) und das Zoom-Fenster im Überblick ~57 Spalten breit (≈2260 Wörter ≈ 11 Wörter/Pixel, rote Linie bei Pixel 53); bei Y:Max 1 Wort/Pixel, rote Linie bei Pixel 67. Ob die X-Stufe wirklich an Y hängt, ist GERATEN (X-Symbole bleiben gleich) → weitere Fotos nötig.
- Hinter dem Datenende zeichnet die Kurve eine Nulllinie, davor/dabei weiße Markierung bei "End" (Fotos zeigen zwei Markierungen im Abstand von 5 Pixeln, nur eine umgesetzt).

## Digital Filter mit Sample (Fotos 5a9b3a88 CutOff-Hover, e2e4d40b Level-Hover)
- Titel der Seite ist "D.Filter" (nicht "Digital Filter").
- Zeilen 7-10: Filter Mode LPF, CutOff Freq 10.0, Resonance 0, Level 127; Labels gelb ab Spalte 4, Werte weiß rechtsbündig bis Spalte 35. Zeiger auf einer Zeile: weißer Balken Spalte 4-35 (32 Zellen) über Label und Wert, beides blau, Status "Dec/Inc". Zell-Diff gegen beide Fotos: nur die bekannte Header-Zelle.
- Wellenform im Kasten (26,126)-(612,181): Wörter/294,1 pro Pixel ab x=28, Mittellinie Zeile 153, Höhe floor(v·45,5/32768) (max ±27), weiße End-Markierung bei "End", wenn die Daten vorher enden.
- GERATEN/OFFEN: Werte-Bereiche (Mode LPF/HPF/BPF – nur LPF belegt; CutOff 0,1–15,0; Resonance und Level 0–127), Exec-Funktion (Filterrechnung), Einheit von CutOff.

## Handbuch (Advanced Operation, Original-Text Seite 75-77) zu Time Stretch / Digital Filter – eingearbeitet
- Time Stretch: Ratio 25-400%, Fade 20-2000 (bei Mode Auto nicht einstellbar), Mode Manual/Auto. "Coarse/Fine" (= Cor/Fin im Bild, Bereich ±48 / ±50) werden automatisch gesetzt, damit sich die Tonhöhe nicht ändert: Cents = 1200·log2(Ratio/100); 46% → −13/−44, 400% → 24/0 (beide Fotos bestätigen). F1 Search bestimmt den Fade-Wert automatisch; F1 mit Cursor auf From/To = SetStr/SetLp (From) bzw. SetEnd/SetR-E (To); F2 Key-On-Modes KeyStr…KeyF-T, KeyTo. Funktion: Fade-Bereich wird ausgeschnitten und überblendet (Crossfade) → mein Stretch hat noch keinen Crossfade.
- Digital Filter: Filter Mode LPF, HPF, +Emphasis, −Emphasis; CutOff Freq [D.C cut] (nur HPF) und 0.1-10.0 (10.0 = halbe Samplingfrequenz); bei ±Emphasis wird Cutoff/Resonance ignoriert; Resonance 0-127; Level 0-127. Die Vermutung "BPF" war falsch (das gibt es nur beim Partial-TVF).
- Offen: Anzeige bei ±Emphasis (Cutoff/Resonance evtl. Striche?), "D.C cut"-Anzeige, Level-Rechnung.

## Handbuch/OS vor "unbekannt" prüfen (Anweisung des Users, 12:37)
- Auszüge aller Sample-Menü-Seiten aus dem Handbuch + OS-Stringtabellen jetzt in Docs/S760_Handbuch_Sample_Seiten.md.
- Dadurch geklärt: Zoom-Y-Reihenfolge ist 1,2,3,4,5,Max (OS-Tabelle) → umgesetzt (vorher geraten Max→1); Ratio 25-400, Fade 20-2000; Cor/Fin = automatischer Tonhöhenausgleich; Search bei Mode Auto gesperrt; Filter-Modi LPF/HPF/+Emphasis/−Emphasis, "D.C cut" nur bei HPF.
- Weiter offen (steht weder im Handbuch noch in den Fotos): Anzeige von Cutoff/Resonance bei ±Emphasis (Handbuch: "ignoriert"), genaue Darstellung von "D.C cut", Bedeutung von D und Mark/Set im Search-Bild, Zoom-X-Stufen 1-4/Max in Time Stretch (Tabelle vorhanden, Zuordnung zu Fenstergröße offen).

## Digital Filter – Exec-Ablauf, ±Emphasis, Level Overflow (Fotos 02c12712, c096ee52, b53454ab, e3d970e4, 800c33b2)
- **±Emphasis:** CutOff Freq zeigt 5 Striche (Spalte 30-34), Resonance einen Strich (Spalte 35); Level bleibt eine Zahl (127 bzw. 76). Das Handbuch sagt dazu nur "ignoriert" – die Anzeige kommt aus dem Foto. Wert "+Emphasis" rechtsbündig bis Spalte 35.
- **Ablauf nach Exec (Reihenfolge aus den Foto-Zeiten):** (1) Rechenphase: Menü gedimmt (cyan), Tab "Sampl" rot (Foto e3d970e4; der weiße Balken darin ist laut User ein GRAFIKFEHLER des Geräts/Monitors und wird NICHT nachgebaut; ob das Dimmen selbst echt ist, ist geraten); (2) falls das Ergebnis übersteuert: Dialog "Confirmation / Attention ! (rot, Spalte 15) / LEVEL OVERFLOW (cyan, Spalte 13) / OK", Tabs gedimmt, Tab "Sampl" (nicht Muted wie beim Time-Stretch-Dialog); (3) nach OK "!!Now Working  .n" mit Tab "Muted"; n zählt die Zehntelsekunden hoch bis Länge in Blöcken (.2 bei 2 Blöcken, .3 bei 3 Blöcken, Time Stretch begann bei .0); (4) danach "Complete" (Foto fehlt, wie bei Auto Trun/Norm).
- Level-Overflow-Regel GERATEN: gefiltertes Ergebnis × Level/127 > 32767. Im Foto trat sie bei +Emphasis, Level 127 auf, und der User hat danach bei Sample 2 Level 76 gewählt, um ihn zu vermeiden. Filtermathematik GERATEN (LPF/HPF als Biquad, Resonance → Q, D.C cut = Gleichanteil-Filter, +Emphasis y = x + (x−x[n−1]), −Emphasis Mittelung); die Fotos zeigen nur Ergebnisse, keine Koeffizienten.
- Sample 2 des Test-Volumes heißt "MLT:Rc Tn SAXA#3", Orig Key A#3, 30 kHz, 3 Blöcke (0,3 sec).
- OFFEN: Anzeige von "D.C cut" bei HPF (kein Foto), was in Phase (1) bei Cutoff/HPF gerechnet wird (Zeitdauer des Balkens geraten 1,0 s), Ablauf wenn Level nicht übersteuert (Balken → Working?).

- Korrektur 12:48: Der weiße Balken oben in Foto e3d970e4 ist ein Grafikfehler (User) → aus dem Code entfernt, nicht beachten.
- Korrektur 12:51: Das Dimmen der Tabs/des Menüs gibt es NUR beim Fehlerdialog (Level Overflow, auch Can't Execute), nicht in der Rechenphase → entfernt. Foto e3d970e4 (gedimmt + Balken) war insgesamt ein Anzeigefehler, nicht als Zustand zu übernehmen; die Rechenphase vor Working/Dialog sieht normal aus (nur die Reihenfolge Exec → [Dialog] → Now Working bleibt geraten).

## Comp/Expand (Foto c2a3cef9)
- Zeilen 7-12: Threshold/Ratio/Level/Attack/Release/Normalize, Label gelb Spalte 4, Wert weiss rechtsbuendig bis Spalte 35; Hover = Balken Spalten 4-35 (Label+Wert blau auf weiss), Status "Dec/Inc" (wie Digital Filter).
- Bereiche laut Handbuch: Threshold 0-100%, Ratio 0-1000%, Level 0-1000%, Attack/Release 0-127, Normalize Off/After. Defaults GERATEN (50/100/100/0/0/Off).
- Linke Box (34,129)-(498,178): Betrag der Welle ab Unterkante, Hoehe |v|*32/32768, 234.5 Spalten ueber den Sample-Speicher, flache Linie nach Datenende. Der Kamm im Foto (Aliasing der Firmware) ist NICHT exakt nachgebildet (Huellkurve statt Kamm) - GERATEN.
- Rechte Box (506,129)-(604,178): gruene Kennlinie, Steigung 1 bis Threshold, danach Steigung Ratio bis oben, dann waagrecht; Knoten ca. 6x3. Level beeinflusst die Kurve nicht.
- Offen: Exec-Funktion/Working/Overflow, W.Graph-Taste, F1 NomOff/After (Foto zeigt "---"), Kamm-Algorithmus.

## Comp/Expand Ankerpunkte (Foto cbc03332 + Nutzerangabe)
- Normalize zeigt "On"/"Off" (nicht "After"; Foto schlaegt Handbuch).
- Ratio 0%: Kennlinie steigt mit Steigung 1 bis Threshold, laeuft waagrecht zum rechten Rand und steigt dort senkrecht bis oben (gruen, Rand x=604).
- Die zwei Ankerpunkte der Kennlinie sind mit der Maus ziehbar (Nutzer); waehrend des Ziehens ist die Linie ROT. Punkt 1 (Threshold-Ecke): x -> Threshold. Punkt 2 (Ende der Steigung): Steigung der Linie Punkt1->Maus -> Ratio (0-1000%). Trefferradius ~10 px, Ziehen GERATEN in der Genauigkeit (Rundung, ob Punkt 1 auch y beeinflusst).

## Rate Convert (Foto 1e1dc3cc)
- Zeilen 7/8/9/11: Sampling Rate / Coarse / Fine / Length, alt (Spalten 20-25) -> Pfeil (Spalte 28) -> neu (rechtsbuendig bis Spalte 39). Alt-Coarse/Fine "[***]" (Tonhoehe noch unbekannt, F1 "Correct" fuellt sie laut Handbuch).
- Length neu = ceil(Bloecke * neueRate / alteRate): 11 Bloecke, 48->15 kHz = 3,4 -> 4 = ".4sec" (ohne fuehrende 0, Punkt statt Komma). Alt = Bloecke/10 ("1.1sec").
- Wellenbox: ganze Wellenform (Min/Max je Spalte, 294.1 Woerter/Spalte, Hoehe |v|*29/32768), Pegellinie nach dem Datenende bis zum rechten Rand. Waagrechte Linie rechts = Datenende.
- Dec/Inc: Rate in der Reihenfolge 48,44.1,32,30,24,22.05,16,15; Coarse +-48, Fine +-50 (Handbuch). Hover-Balken Zeilen 7-9 (Spalten 2-39) GERATEN.
- Offen: Correct (Tonhoehenerkennung), Exec/Working, Wirkung von Coarse/Fine auf Length, Default der neuen Rate (Foto 15 kHz, App: gleiche Rate).

## Bit Convert (Fotos 4bd2e4eb Parameter, 4b4f3917 Search)
- Parameterseite mit Sample: From (roter Pfeil, Zeile 7) 0 rechtsbuendig bis Spalte 27, daneben "[Start]" (Spalten 29-35, Klammern gelb, Text cyan); To (cyan Pfeil) 48600 "[ End ]"; Bit "14bit" (Zeile 10), Skip Address "Off" (Zeile 11). Rechts "[ --- ]", "[Norm1]", [X:---] [Y:---] [L:---], W.Graph. Keys: ---, KeyStr, ---, Recover, Exec.
- Uebersicht: cyan Balken (From..To, Zeilen 114-118) + Wellenstreifen (Mitte y 138, 231 Spalten, Datenende ~ Spalte 222) + Pegellinie nach dem Datenende; Detailfenster darunter leer (kein Cursor).
- Search-Bild: identisch zum Time-Stretch-Search-Bild (gleicher Code, bc-Variante): Tabs Perform..System und Mark/Jump/Com gedimmt, "[ From To ]: 0 D: -1625", Zoom X/Y/L "---", [Norm1], Keys ---,KeyStr,---,---,Param.
- Bit: Off, 1-15 bit; Skip Address: Off, 2-32 step (Handbuch p.3-56). Dec/Inc per Rad/Klick.
- GERATEN: Weg ins Search-Bild (Klick auf Uebersicht/Streifen; Param-Taste zurueck), Hover-Balken Bit/Skip, Startwerte (14bit/Off), D (App: From-To = -48600, Foto -1625: Regel unbekannt, evtl. To im Search-Bild anders), Wellenhoehe (Faktoren 10 bzw. 17 /32768 nach Augenmass), Datenende im Search-Bild ~1.5% frueher als berechnet.
- Offen: From/To-Ziffernbearbeitung, F1 Set Point, F2 Key On Mode, Exec/Working, Skip/Bit-Rechnung.

## Truncate (Fotos 819f648b Grundzustand, e2f74a95 Cursor/Detail, 5af9e451 editiert, 0563b531 Search)
- Zeilen 7-10: From / -Fade / To / -Fade, Werte rechtsbuendig bis Spalte 27, Klammern Spalte 29-35 nur bei From/To: "[Start]"/"[ End ]" bei 0 bzw. Ende, sonst "[ *** ]" (cyan Sterne). Pfeil rot = bearbeiteter Punkt (From), cyan = To.
- Ziffernpaare von rechts (Schritt 1/100/10000) wie bei Time Stretch; Paar unter dem Zeiger invers (blau auf weiss), kein Zeigerkreuz, Status "Dec/Inc".
- "[New Length: x]" Zeile 13: Spalten 10-30, Wert cyan rechtsbuendig bis Spalte 29 = ceil((To-From)/4608)/10 (48600 -> 1,1sec; 34199 -> 0,8sec).
- Uebersicht (Zeilen 114-123): From..To Balken 3 Zeilen hoch (114-116); From-Fade = Block Zeilen 114-119 mit dunklem Schlitz Zeile 118; To-Fade = Block Zeilen 120-122 mit Schlitz Zeile 121, jeweils so breit wie die Fade-Laenge (231 Spalten ueber blocks*4608 Woerter); Fade 0 = 1 Spalte breiter Stummel.
- Streifen-Klick setzt Cursor: roter Strich (ganze Streifenhoehe) + cyan Fenster 3 Spalten rechts davon, 20 Spalten breit, Welle darin blau; Detailkurve (Y 5, 20 Woerter je Pixel, Min/Max-Balken) mit violettem Rahmen; rechts X-Symbole (wie Time Stretch), Y "5", L "On"; Status "Mark/Set" im Detail.
- [Fast] / [Norm1]: Fast = ganzer Bereich (From 0, To Ende), Norm1 sonst (Regel GERATEN aus 3 Fotos).
- Search-Bild = gleicher Code wie bei Time Stretch / Bit Convert; "D: 0" (Foto, Regel unbekannt: bei Bit Convert -1625).
- GERATEN/ABWEICHEND: Weg ins Search-Bild (Klick auf die Uebersicht); die Welle im Search-Foto 0563b531 sieht anders aus (beginnt leise, endet frueher als der Balken) - nicht nachgebildet; Balkenende im Search-Bild 4% frueher als berechnet; kleines Zeichen unten rechts im Detail von 819f648b nicht nachgebildet; Fade-Grenzen/-Rechnung; Exec/Working; F1 Set Point/F2 Key On.

## Truncate Exec (Nutzerhinweis zu Foto 0563b531)
- Die leise Welle im Search-Foto ist das Ergebnis von Truncate MIT Fades: From 8001, From-Fade 10963, To 42200, To-Fade 7632 ausgefuehrt -> Welle blendet am Anfang ein und am Ende aus, Sample ist kuerzer.
- Umgesetzt (trRun, Exec-Taste): behaelt From..To, Fade-In linear ueber From-Fade Woerter, Fade-Out linear ueber To-Fade Woerter; neue Laenge = To-From (Bloecke aufgerundet), Markierungen um From verschoben, freier Speicher waechst; danach From 0 / To Ende / Fades 0. Im Vergleichsbild (Search, gleiche Werte) stimmen Wellenform und Ausdehnung mit dem Foto praktisch ueberein; die Fade-Kurve (linear) ist damit bestaetigt, soweit sichtbar.
- Offen: Working-/Complete-Anzeige von Truncate (kein Foto), Fehlerdialoge, Zahl der Bloecke nach Exec.

## Cut & Splice (Fotos 6aefa461 vor Exec, 936805fc nach Exec, c510e190 Search mit Cursor)
- Zeilen 7-9: From / To / Fade (Werte rechtsbuendig bis Spalte 27), Klammern Zeile 7/8: From 0 = "[ST&LP]" (bei Truncate "[Start]"), sonst "[ *** ]", To am Ende "[ End ]". Keine "New Length"-Zeile. F2 = "KeyTo" (Reihenfolge laut Handbuch KeyStr, Key-Lp, KeyR-L, KeyR-E, KeyF-T, KeyTo; Klick schaltet weiter, GERATEN).
- Exec: entfernt From..To, fuegt die Enden zusammen. Foto: 2421..9824 -> End 13806 -> 6403, Bloecke 3 -> 2, Length 0,3 -> 0,2sec, freier Speicher +0,1 (342,0 -> 342,1). Wellenform nach Exec in der App = Foto (Rest nach 9824 ist kurz). Fade = lineare Ueberblendung GERATEN.
- Uebersicht: Balken From..To + Stummel (wie Truncate); Streifenwelle automatisch skaliert (leises Sample).
- D im Search-Bild = Samplewert am gewaehlten Punkt: Sample 6 pcm[0] = -1625 (Bit Convert Foto), Truncate nach Fade-In 0, Cut Sample 7 -1942 im Foto (Demo-Disk: -1719, Sample-Daten weichen leicht ab). Time Stretch D bleibt From-To (passt nicht zu allen Fotos).
- Violetter Rahmen im Search-Foto = Hover-Zone (Status "Mark/Area" im Streifen, "Mark/Set" im Detail), keine Cursor-Markierung.
- Fast/Norm1 ist eine Einstellung (Cut & Splice editiert = Fast, Truncate editiert = Norm1): jetzt Zustand, Klick auf das Feld schaltet um (GERATEN).
- ABWEICHUNG der Daten: Foto-Sample 7 hat End 13806 und Loop-Start 0 (ST&LP), die Demo-Disk hat Sample 7 mit Loop 5460..6624; daher ist der Standardwert von To (= Loop-Ende) hier 6624 statt 13806 und die Marken nach Exec weichen ab.
- Offen: Search-Bild mit Cursor (zwei cyan Fenster = Ende des Vorderteils + Anfang des Hinterteils, Detailkurve mit rotem Strich), Hover-Rahmen, Exec-Working-Anzeige, Fehlerdialoge, Area Erase (gleiches Layout mit Fade-Zeilen?).

## Cut & Splice Grundzustand (Foto c3bcbe0b) - Korrektur
- Sample 7 zeigt vor der Bearbeitung From 0 [Start] und To 6624 [ End ] = Loop-Ende der Demo-Disk -> die Demo-Daten stimmen mit dem Geraet ueberein (die frueher vermutete Abweichung bei Sample 7 gibt es nicht); Regel "End = Loop-Ende (susE)" und "From 0: ST&LP nur wenn Loop-Start 0 ist, sonst Start" bestaetigt.
- Nach Cut & Splice (Foto 936805fc) steht From 0 [ST&LP], To 6403 [ End ]: Exec setzt den Loop auf das ganze Sample zurueck (Loop-Start 0, Ende = neue Laenge - 15 = 6418 - 15 = 6403). Umgesetzt in csRun (Release-Marken: Ende-5 / Ende-1 wie bei Sample 7 GERATEN).
- Ob Truncate / Time Stretch den Loop ebenfalls zuruecksetzen ist unbekannt (kein Foto).

## Area Erase (Foto e8ccee1b)
- Layout wie Truncate (From, -Fade, To, -Fade, Klammern [Start]/[ End ], Uebersichts-Balken + Stummel, Streifen, rechts [ Fast], X/Y/L ---), aber OHNE "New Length"-Zeile. F2 = "KeyTo" (gleiche Einstellung wie Cut & Splice: csKey).
- Intern teilt Area Erase die Werte mit Truncate (trFrom/trTo/Fades) - GERATEN, das Geraet fuehrt sie vermutlich je Seite.
- Exec (aeRun, GERATEN, kein Foto): From..To wird Stille; From-Fade / To-Fade = lineare Rampen ausserhalb des Bereichs (vor From, nach To).
- Search-Bild: gleicher Code wie Truncate.

## Insert (Foto 20995486)
- Zeilen: 4 Destin, 6 Source1, 10 Source2 (Pfeil/Symbol Spalte 0, Name Spalte 14, Rate "48KHz" Spalten 34-38, Nummer "[  7]" Spalte 9); Zeile 5 "Remaining 342,0sec". Source1: Zeile 7 From, 8 To, 9 Level; Source2: 11 From, 12 To, 13 Level. Werte rechtsbuendig bis Spalte 16, danach Klammer-Feld Spalte 17-21: "[ST ]" (From 0) / "[End]" (To = Ende), sonst "[***]" (GERATEN); "-Fade" Spalte 24, Wert bis Spalte 38 (nur Source1).
- Zwei Gruppen aus Uebersicht + Streifen (40 px versetzt): Source1 oben, Source2 unten; Balken From..To wie bei Truncate. Rechts nur "[ --- ]", "[ Fast]", W.Graph (kein X/Y/L). Tasten: ---, KeyFT2, ---, Recover, Exec (F2 hat zusaetzlich FT1/FT2: Reihenfolge KeyStr, KeyLp, KeyR-L, KeyR-E, KeyF-T/FT1, FT2 GERATEN).
- Defaults GERATEN: Source1 = Destin, Source2 = erstes Sample (hier Sample 1). Wellenhoehe fest (13/32768, nach Augenmass).
- ABWEICHUNG: Source2 To im Foto 6750, Demo-Sample 1 hat End 12259 (Foto-Sample 1 wurde am Geraet offenbar veraendert, z.B. Time Stretch). Remaining 342,0 (App-Harness 341,9, wie bei den frueheren Seiten).
- Nicht gebaut: Bearbeiten (From/To/Fade/Level, Quellen waehlen), Exec (Einfuegen), Search-Bilder, Working/Dialoge.

## Mixing (Foto 8b9ec49d)
- Wie Insert (gleicher Code, Quellen Sample 7 / Sample 1, KeyFT2, Wellen), zusaetzlich bei Source2: "-Fade" in Zeile 11 und 12 (Spalte 24, Wert bis Spalte 38) und Zeile 13 "delay" (Spalte 24) mit Wert 0 (bis Spalte 38). Zellenvergleich: nur To (Demo-Sample 1 End 12259 statt 6750) und der Mauszeiger weichen ab.
- Werte teilt Mixing derzeit mit Insert (inF1.. usw.) - GERATEN. Delay-Einheit/Bereich unbekannt (Handbuch pruefen).
- Nicht gebaut: Bearbeiten, Exec (Mischen), Search, Working/Dialoge.

## Combine (Foto 89dc47c5)
- Kopfzeilen wie Insert/Mixing. Source1 nur "To" (Zeile 7, Pfeil, Wert bis Spalte 16, "[End]", "-Fade" Spalte 24 mit Wert 0) und "Level" (Zeile 8); Zeile 9 leer. Source2 (Zeile 10) nur "From" (Zeile 11, "[ST ]") und "Level" (Zeile 12). Tasten: ---, KeyFrm, ---, Recover, Exec (F2-Modi unbekannt, GERATEN).
- Wellengruppen wie Insert; der Balken von Source2 laeuft ueber die ganze Uebersichtsbreite (GERATEN als "bis zum Ende"), der von Source1 von 0 bis To. Zellenvergleich: kein Textunterschied (ausser Zeiger/Statuszeile).
- Combine haengt Source2 ab From an Source1 bis To an (Handbuch/OS pruefen); Exec nicht gebaut. Werte werden mit Insert/Mixing geteilt (GERATEN).

## Sample-Menue bedienbar (Stand 2026-12-08)
- Gemeinsamer Ablauf fuer alle Sample-Execs: opSt/opKind (Now Working 0,9 s -> "!!Complete" 1,5 s, Eingaben gesperrt; Zeiten GERATEN wie Time Stretch). Truncate, Area Erase, Cut & Splice laufen jetzt ueber diesen Ablauf; bei From-To <= 0 Dialog "Can't Execute. From-To = 0" (Text GERATEN).
- Rate Convert Exec (rcRun): lineare Neuberechnung auf die neue Rate, Coarse/Fine verschieben die Tonhoehe (positiv = hoeher = kuerzer, Richtung GERATEN), Length-Anzeige beruecksichtigt Coarse/Fine. Ohne Aenderung: "No change" (GERATEN).
- Bit Convert Exec (bcRun): From..To auf Bit-Anzahl gerundet, Skip Address = jedes n-te Wort wird gehalten (beides aus Handbuchtext GERATEN). Bit Off + Skip Off: Dialog "Bit = Off" (GERATEN).
- Comp/Expand Exec (ceRun): Kennlinie Steigung 1 bis Threshold, danach Ratio; Level = Gesamtverstaerkung; Attack/Release glaetten den Pegeldetektor; Normalize On = Spitze auf Vollaussteuerung; Ueberlauf ohne Normalize: Dialog "LEVEL OVERFLOW" wie Digital Filter (alles GERATEN).
- Insert / Mixing / Combine bedienbar: Werte per Klick auf Ziffernpaar (links Dec, rechts Inc, Paar unter dem Zeiger invers), Source1/Source2 per Klick auf Namen waehlbar (links/rechts naechstes belegtes Sample). Exec (inRun): Insert = Source2-Bereich an Source1 From eingefuegt, Source1 bis To behalten; Mixing = beide Bereiche addiert (Source2 um delay verschoben, Levels 0-127, lineare Fades); Combine = Source1 bis To + Source2 ab From, Ueberblendung -Fade. Ergebnis ersetzt Destin, Loop wie bei Cut & Splice zurueckgesetzt. Semantik GERATEN (Handbuch Advanced Operation 3-60..3-64 nicht im OCR).
- Test: /tmp/fw7/op.cpp (Rate, Bit, Comp, Insert, Mixing, Combine, Feldbedienung) ok; s760_test ok.

## S-760 MIDI/SysEx-Geruest (2026-12-08)
- Neu: Source/Midi760/Sysex760.h/.cpp (Namespace s760::sx, ohne JUCE), Source/Platform/MidiLink760.h/.cpp (JUCE, NICHT gebaut), Tests/sysex760_test.cpp (simulierter S-760, alle Pruefungen ok), Docs/S760_SysEx_Referenz.md. CMakeLists um beide .cpp erweitert.
- Quelle: Roland MIDI Implementation v1.00 (OCR + Scan); Adresskarte 00 00 / 00 01 Perf / 00 03 ExtPerf / 00 04 Patch / 00 08 Partial / 00 0C Sample / 01 00 Sample-Load / 01 02 ExtPartial am Scan bestaetigt (OCR hatte "00 63"/"00 64" falsch). Sample-Load-Daten 02 00 00 00 (Scan).
- Panel-Tasten (01 00 00 10) nur aus dem RC-760-Readme, Pruefsummen stimmen; am Geraet ungeprueft.
- Ui::onPanelKey meldet F1-F5-Klicks (Code 0x0107..0x010B) fuer den Fernsteuermodus.
- Volume <-> S-760 (Source/Midi760/VolumeSysex): Wire-Records = Disk-Records mit Nibble-Aufspaltung (Sample 0x30->96, Partial 0x80->256, Patch/Perf 0x100->512); Pull baut ein Disk-Image und nutzt parseFloppy, Push nutzt imageWithEdits. Test Tests/volume760_test.cpp mit L701_1.OUT ok.
- JUCE-Dialog Source/Platform/MidiLink760Ui (Options-Menue Punkt 9), ScreenEditor setzt ui760.onPanelKey. NICHT mit JUCE gebaut.

## Tagesende 2026-12-08 - Stand fuer morgen
- Erledigt heute: Combine-Seite, Sample-Menue bedienbar (Exec Rate/Bit/Comp/Insert/Mixing/Combine + gemeinsamer Working/Complete-Ablauf, Eingabe Insert/Mixing/Combine), MIDI/SysEx-Geruest (Sysex760, VolumeSysex, MidiLink760, MidiLink760Ui), Rohbilder archiviert (Docs/Fotos/Rohbilder, nicht im ZIP).
- Tests: s760_test, sysex760_test, volume760_test, /tmp/fw7/op.cpp (Sample-Execs, nur im Arbeitsbereich) - alle ok.
- Offen/naechste Schritte: JUCE-Build von MidiLink760/-Ui pruefen (Nutzer), Emulator als SysEx-Empfaenger, Tasten-Weiterleitung (Tabs, Cursor, DEC/INC, Ziffern), Sampling-Zustand "aufgenommen", F1 Set Point / F2 Key-On-Modi, Recover, W.Graph, Search-Bilder Insert/Mixing/Combine, Fotos der echten Exec-Ergebnisse vergleichen.
- MidiLink760Ui: Einstellungen (Ports, Device-ID, Remote, offen) werden gespeichert (.midi760.settings) und beim Start/Oeffnen wiederhergestellt; vorher sprang die Auswahl auf den ersten Eintrag (IAC Driver) zurueck.
- 08.12. REGEL Fadenkreuz: ueber JEDEM veraenderbaren Eintrag verschwindet es (Ui::hidesPointer: Play-Seite Part-Felder, Perform-/Partial-/Sample-Name, Env-Felder, Rate/Bit/Comp/Digital-Filter/Time-Stretch-Felder, Auto Trun/Norm, Insert/Mixing/Combine). Test: /tmp/hp.cpp (nur Arbeitsbereich).
- 08.12. Play-Seite: Mouse-over der Part-Werte (Kanal, Patch, Lev, Pan, Out) = weisses Feld, blaue Schrift (GERATEN, kein Foto dieser Seite); Fadenkreuz dort weg.

## 08.12. Play-Seite 760 ohne Diskette
- Ursache "Part/Level nicht änderbar": ohne geladene Diskette war die Play-Seite statisch (playCount()==0). Jetzt `Ui::partsOn()` (= !splitDemo): Kanal/Lev/Pan/Out der Parts sind auch ohne Disk editierbar (Defaults: Kanal n, Off, 127, 0, A); Patch bleibt Off ohne Disk. Hover + Fadenkreuz-Regel gelten ebenso.
- Korrektur: Mouse-over markiert den Part (selPart folgt der Maus), Klick editiert direkt, kein Auswahl-Klick mehr.

## 09.12. Klaviatur Play-Seite pixelgenau (Fotos 1d5742d4 Listen Delete, 4a848404 Play + Disk MENU, beide 2032 px)
- Gemessen: Tasten (52 weisse, Trenner, schwarze 6x7 px y160-166, weisse y167-173), Umriss y159/174, Bereichsleiste (weiss y150-152, schwarz y153, weiss y154, schwarz y155) stimmen exakt mit drawKeyboard ueberein.
- Korrektur: Rahmen war 1 Zeile zu klein. Jetzt y144-183 (vorher 145-182), Seiten x94-95 / x542-543 (unveraendert). Gilt fuer alle Seiten mit drawKeyboard.
- Fotos-Hinweis: Kontrast des dunkelblauen Rahmens im Foto gering; Mitte der Linien = 144,5 / 183,5 (Zeilenmitten 144/183).

## 09.12. Build in einem Befehl
- ./build.sh (cmake + Standalone-Build + xattr/codesign + Start); ./build.sh clean | all. ZIP ohne Docs/Fotos und ohne Test-Ausgabebilder.
- 09.12.: Notenanzeige '[D#2]' unter der Klaviatur ohne Patch war 1 Zeichen zu weit rechts (ragte ueber den Rahmen); Leerbreite 22 -> 21, '[' jetzt Spalte 29 wie notiert.
- 09.12. Foto 15155717 (Play, MLT:Rock MLT Set geladen, KbdOn): Display-Zeile zeigt nach dem Laden sofort "Part 1  1Ch[MLT:Rc Tn SAX ]" (vorher OmniOn); Part-Zeilen/Split-Leiste stimmen. OFFEN: "Used" im Foto 21,8sec, bei uns 21,9sec (frueheres Foto 21,9) - Ursache unklar (anderer Zustand der Disk/Performance?).
- 09.12. Foto 16e10148 (Play, Maus ueber Taste D_2): Zeile unter der Klaviatur = "[" + Partialnummer (3 breit) + Partialname (16 Zeichen, "MLT:Rc Tn SAXD#3" - D#3 gehoert zum Namen!) + "]" + " [D_2]" (Spalte 7..33), Partial = das unter der Taste im Patch des angezeigten Parts. Umgesetzt (playHave). Ohne Partial unter der Taste: nur "[Note]" (geraten).
- 09.12. Fotos 30cb343a (Maus ueber "Display Part 1": weisser Balken Spalte 1-14, blauer Text, Status Dec/Inc) und 4707686f (Maus ueber Taste A_0: "[-- ------Off-------] [A_0]", Status Play/---): Umgesetzt. Der angezeigte Part (selPart) wird NUR in der Display-Zeile gewaehlt (Dec/Inc, Rad, Halten); Mouse-over auf den Part-Zeilen markiert nur (hovPart) und editiert direkt. Ohne Partial unter der Taste "-- " + "------Off-------". Tests angepasst.
- 09.12. Foto 3f27c222 (Play Part 8 Drum): Punkte in der duennen Linie = Tasten mit Typ Mono/Excl: schwarze 6-px-Zelle (x wie Tastenmarke) + gelber 2-px-Punkt in der Mitte; sonst Leiste identisch. Foto e199ab4e (Part 2): keine Punkte, 'Part n' weiss.
- 09.12. Foto 2ec05a32: Display-Zeile bei Off-Part: '7Ch[------Off-------]' (cyan). Umgesetzt.
- 09.12. Fotos 81adea1f/886ce80e (Play Zeile 4): Maus ueber Symbol = Symbol umrahmt+gefuellt, Status List/Name (Klick noch ohne Funktion - unbekannt); Maus ueber '[ n]Name' (Spalte 1-20) = weisser Balken, blauer Text, Dec/Inc (waehlt Performance). Umgesetzt (onPerfSym, onPerfNumber bis Spalte 20). Used im Foto weiter 21,8 (bei uns 21,9; usedSec=21,871).
- 09.12. Farbe: '[ n]' in Zeile 4 ist weiss (alle Fotos: Listen Delete, Play ohne/mit Disk), nicht cyan; Symbol cyan, 'Used:' cyan.
- 09.12. Foto e026975a: Klick (links) auf das Dokument-Symbol der Performance-Zeile = Fenster "Select Performance" (gleiche Form wie Select Patch: Titel, "<Target> Performance", No./Name/Time/PG#, 13 Zeilen, Buttons Blank/SortABC/SortPG#/Renum, Status Exit/Exit, Titeltaste bleibt "Pform"). Umgesetzt ueber den Select-Patch-Code (patPart == -2): Klick auf Zeile laedt die Performance, SortABC/SortPG# sortieren; OFFEN: Blank, Renum, rechte Taste (Name), Time je Performance (hier = Used des Volumes). 64 Performance-Plaetze (Disk-Image). Used/Time jetzt auf 0,1 s ABGESCHNITTEN (21,871 -> 21,8, Foto).

## 09.12. – Select Patch: Hover/Status + Zeitformel
- Select Patch: Zeilen-Hover (weißer Balken, blauer Text, auch leere Zeilen), Button-Hover (Cyan, Text blau), Status "Sel/Name", "Execute/---", sonst "Exit/Exit".
- Time pro Patch = Summe der Blöcke der verschiedenen Samples * 0,1 s (Rate-Code 4: * 0,096), auf 0,1 gerundet. Testdiskette: 2,3 / 5,2 / 2,7 / 1,0 / 3,4 / 0,9 / 6,3 = Fotos. Used (Play) und Zeit in Select Performance = gleiche Summe über alle Samples = 21,76 -> "21,8" (Fotos). Frühere Abrundung entfernt.
- Offen: Select Performance Blank/Renum/rechter Button, ASCII-Tastatur über Select Patch gegen Foto 15a7c8ed prüfen, INDEX.md-Zeilen für neu archivierte Fotos.
- ASCII-Tastatur über Select Patch (Rechtsklick auf Patchnamen, Foto 15a7c8ed): Fenster/Position wie im Foto. Status im Fenster ausserhalb der Tasten (Titelleiste) = "---/Shft" (andere Stellen im Fenster GERATEN gleich), über Tasten "Type/Shft", ausserhalb "Exit/Exit".
- Select Patch Buttons (Fotos 10:55): Hover füllt das Feld im Button (6 px Rand je Seite, y176-183; "Off" ist ein 5-Zellen-Label, Fläche x128-207), Text blau; Mauszeiger über Zeilen/Buttons ausgeblendet. Der schwarze Tastaturrahmen (x94, y144-183) läuft bis an den Fensterrand (Linien oben/unten x96-103); Rahmen wird unter dem Fenster nie magenta.
- Renum-Button: Rahmen x522 (Foto, Fläche x528-607 = Rahmen+6), Hit-Bereich entsprechend 522-613.

## 09.12. MIDI-Link: Diagnose (S-760 bekommt keine Daten)
- Dialog Options > S-760 MIDI link erweitert: "Test 1" sendet Note C4 Kanal 1 (hörbar = MIDI-Ausgang erreicht das Gerät), "Test 2" liest per RQ1 den Volume-Namen (SysEx in beide Richtungen), Hex-Log (TX/RX) im Dialog, Warnung wenn kein MIDI-Eingang gefunden. Kurznachrichten laufen jetzt auch durchs Log.
- Handbuch: SysEx wird nur im Performance-Modus (nicht Quick Load) empfangen, wenn Exclusive RX = On und Device-ID gleich; das Gerät darf nicht spielen. NICHT mit JUCE gebaut/am Gerät geprüft.
- MIDI-Link: Program Change / Lev (CC7) / Pan (CC10) / All Notes Off der Parts (Play-Seite, Select Patch) gehen jetzt auch an den echten S-760 (ScreenEditor ui760.onMidi -> link760().sendRaw, wenn Link offen + Remote an). Vorher nur an midiOut/Soundengine. Noten der Bildschirm-Klaviatur noch nicht extra weitergeleitet. NICHT mit JUCE gebaut.
- MIDI-Link Live-Sync (09.12.): Klaviatur des Programms spielt auch das echte Geraet (onNote -> link760().sendRaw, Kanal des Parts, Velocity 100). Alle Aenderungen der Daten im Emulator (TVF, TVA, Loop-Punkte, Patch Common ... = alles was imageWithEdits abdeckt) werden alle 200 ms als Differenz (LiveSync::diff in VolumeSysex) per DT1 an den Record-Adressen gesendet; erstes Bild / anderes Volume / grosse Aenderung (>4000 Byte, z. B. Disk laden) = neue Basis ohne Senden. Test in Tests/volume760_test.cpp. NICHT mit JUCE gebaut, nicht am Geraet geprueft. Nicht abgedeckt: Dinge ausserhalb des Disk-Images (EQ / MIDI Filter / Performance-Parameter ausser ueber Program Change/CC).
- Remote-Fenster nach RC-760 (09.12.): Options > S-760 MIDI link > "Remote controller window (RC-760 style)": alle 42 Fronttasten als Buttons (MODE, COMMAND, EXIT, MENU, DEC/INC mit Auto-Repeat, HOME, MARK, JUMP, S1/S2, Cursor, LCD-Page, Ziffern, ENTER, Direktmenues Perform..System, F1-F6), Geraete-ID, Wheel = INC/DEC, PANIC; PC-Tasten wie RC-760 (F10 Mode, F11 Menu, F12 Command, Esc/BS Exit, Home, Ins Jump, Shift+Ins Mark, Del/Enter S1, End S2, PgUp/PgDn Inc/Dec (Shift x2, Shift+Ctrl x4), Pfeile, Shift+Pfeile LCD Page, Shift+F1-F6 Menues, Ziffern, Ctrl+W Wheel, F9 Panic). NICHT enthalten: Typewriter, Preview-Keyboard (die Bildschirm-Klaviatur spielt das Geraet ohnehin), Videocapture. NICHT mit JUCE gebaut. Mac: F10-F12 evtl. vom System belegt (Buttons gehen immer).
- MIDI-Link: Seitenwechsel folgen (09.12.): wechselt der Emulator die Seite (Ui::page()), faehrt der echte S-760 mit Panel-Tasten dorthin: Menue-Taste des Modus (Performance/Patch/Partial/Sample/Disk/System direkt), dann Eintrag waehlen: Standard = Cursor Hoch x Anzahl (zurueck zum Start/oben), Runter x Index, MENU (Push Dial); Alternative (Haken im Dialog) = Eintragsnummer ueber Zifferntasten (+ENTER ab 10). BEIDE VARIANTEN GERATEN, nicht am Geraet geprueft; Seiten ausserhalb der Modus-Menues (Command-Seiten) werden nicht gewechselt. DEC/INC und Cursor-Klicks auf Felder werden NICHT als Tasten gesendet (Cursor des Geraets steht woanders -> falscher Parameter); die Werte laufen ueber den Live-Sync (DT1). Dialog-Haken "Page changes ... switch the S-760" (Standard an), "Page menu by number keys" (aus), gespeichert.
- Seitenwechsel-Folge korrigiert nach Handbuch Basic S. 7-6 ("Opening a mode display"): MODE -> F1..F6 (Modus) -> MENU (Value-Knopf, Menue der Displays) -> Cursor zum Eintrag -> S1/DEC (Open). Cursor-Start im Menue: Standard oben (nur Runter x Index); Haken "cursor starts on the current entry" = relativ zum zuletzt von uns gesetzten Eintrag. Zifferntasten-Variante entfernt (nicht im Handbuch). Direkttasten 0002..0008 (Performance..System Menu) werden nicht mehr verwendet. Cursor-Start im Menue und Zeiten GERATEN.
- Dialog: Test 3 'find the Device ID' fragt den Volume-Namen mit allen IDs 0-31 (350 ms je ID) und waehlt die antwortende ID. Anlass: Panel-Taste MODE (F0 41 01 34 12 01 00 00 10 00 01 6E F7, Log des Nutzers, Bytes korrekt) bewirkt am S-760 nichts.
- Menues folgen dem Emulator (Mirror): Klick auf Tab = Geraet oeffnet das Seitenmenue (MODE, F-Taste, MENU); Seite gewaehlt = Cursor + S1; Menue ohne Auswahl geschlossen (Klick auf den Hintergrund) = EXIT ans Geraet; Seitenwechsel ohne gesehenes Menue (Jump, Disk laden) = volle Folge. Ui::tabMenuOpen. Mit Device-ID 0 funktionieren Panel-Tasten (Nutzer 09.12.). Nicht mit JUCE gebaut.
- Seitenmenue-Oeffnen: neuer Haken 'direct menu keys' (Standard AN): Taste Performance/Patch/Partial/Sample/Disk/System Menu (RC-760 Shift+F1-F6) oeffnet direkt das Seitenmenue des Modus; aus = MODE, F-Taste, MENU (Nutzer: Mode-Menue oeffnet und verschwindet, kein Seitenwechsel). Die Direkttasten waren zuvor nur mit falscher Device-ID (1 statt 0) probiert worden, also noch ungeprueft.
- Quick Load: der S-760 empfaengt dort kein MIDI (Handbuch: SysEx im Performance-Modus ausser Quick Load) und haengt dann fuer die Fernsteuerung. Seitenwechsel nach QuickLoad/QLoadSel fragt jetzt per Dialog (Open it / Stay); bei Stay wird ein am Geraet offenes Seitenmenue mit EXIT geschlossen. Nutzer: Patch-Menue stimmt (Cursor-Start passt). Nicht mit JUCE gebaut.
- Seitenmenue-Cursorstart jetzt Auswahl (Dialog): oben / auf dem zuletzt von uns geoeffneten Eintrag / unbekannt = 16x Cursor Hoch vorweg (wenn das Menue oben stoppt). Button 'Resync' setzt die angenommene Geraeteposition auf die aktuelle Emulatorseite. Es gibt laut MIDI-Implementation kein SysEx, das die aktuelle Seite/den Cursor des Geraets liefert (Abfrage nicht moeglich). Nicht mit JUCE gebaut.
- 'press Up first': Anzahl der Cursor-Hoch = Eintraege des Seitenmenues - 1 (Patch 3, Perform 6, Sample 13 ...), 80 ms je Taste (vorher fest 16 x 90 ms). Ui::menuItems(tab).
- Nutzer-Test: Patch-Common-Werte kommen per DT1 an (nach Wechsel auf Perform und zurueck stehen sie im Geraet); das Geraet zeichnet seine Anzeige nicht neu. Neu: nach Edits oeffnet das Programm nach 1,2 s Ruhe dieselbe Seite am Geraet erneut (Haken 'After edits: open the page on the S-760 again', Standard an; gleiche Folge wie Seitenwechsel). Nicht mit JUCE gebaut. Patch Common nach Capture-Screenshot (14:13) geprueft: Layout identisch.
- Nutzer: Auffrischung nach Edits wieder entfernt (stoerend). Farben nach Capture 150d6890 gemessen: Gruen 96/225/58 (0x60e13a), Gelb 186/196/54 (0xbac436, Parameter-Balken). Nicht gebaut.
- 09.12. Loop&Smoothing: Captures vom Geraet (Hover Tune-Zeile: ganzer Balken Label+Wert grau). Emulator hob rechts nur Spalten 32-38 (Wert) hervor, jetzt Spalten 22-38 (Label+Wert, ohne Ziffernpaar auf dem Label). Linke Zeile (Pfeil/Label/*) bleibt ohne Highlight, Status Dec/Inc (Capture 14.29: Dec/Inc ohne sichtbares Highlight - Zeigerposition unbekannt). Gruen/Gelb nach Capture.
- 09.12. Loop&Smoothing Hover nach Captures: Ziffernpaar-Highlight immer 2 Zellen (fuehrende Einzelziffer + Leerzelle links, z.B. Spalten 13-14 bei 11326); Label-Hover: grauer Balken Spalten 2-12 (Text blau); Wertfeld links beginnt Spalte 13 (Treffer). Rechts: ganze Zeile ab Spalte 22. Nicht mit JUCE gebaut.
- 09.12. Loop&Smoothing Hover (Captures 14.39-14.41): Start-Label cyan (Spalten 2-6, Status Select/-); Pfeil Spalte 1: 1px-Rahmen in Pfeilfarbe (rot bei gewaehltem Punkt), Status Set/Sel; '*' Spalte 0: Rahmen cyan, Status Search<>/<> (Pfeilglyphen \x94/\x92 GERATEN); kurzer Wert (0): Paar Spalten 17-18 hervorgehoben. Offen/geraten: Label-Hover der Zeilen Loop..End (grauer Balken Sp. 2-12 aus Capture 14.35, Dec/Inc) vs. Start-Label (cyan, Select) - Zeigerposition der Captures nicht sichtbar; Klick auf Pfeil/Label waehlt weiter den Punkt. Nicht mit JUCE gebaut.
- 09.12. Pfeil und '*' beim Hover jetzt invertiert (Zelle in Glyphfarbe, Glyph blau) statt Rahmen, nach Captures.
- 09.12. Gelb (S-760) vom Nutzer vorgegeben: #e6f343 (Messung am Capture 186/196/54 wirkte auf seinem Bildschirm zu matt).
- 09.12. Gruen (S-760) vom Nutzer vorgegeben: #78ff49.
- 09.12. Loop&Smoothing rechte Spalte (Captures 15.17-15.19): Hover bei [ Fast ] (neu, Feld Spalte 33-37), Point (33-37), X/Y/L "---" (35-37): weisser Balken mit blauem Text, Status Dec/Inc, Fadenkreuz weg - auch ohne gewaehltes Sample (Fast/Point/X/Y/L). Farbvergleich: Balken im Capture = Grau 182/181/185 = dasselbe Grau wie Titelleisten -> Palette Weiss (Regel Grau=Weiss); Klammern gelb, Strich-Werte cyan wie im Emulator. Nicht mit JUCE gebaut.
- 09.12. Farbvergleich per Skript (Zellenraster Capture vs Emulator, /tmp/cc.py-Idee): Loop&Smoothing: Rate-Wert (30KHz) ist auf dem Geraet CYAN (war weiss); Striche bei X/Y/L sind WEISS (waren cyan; nur Zeile 14 '[ --- ]' ist cyan). Nach der Korrektur 0 Abweichungen in der Klassifikation weiss/gelb/cyan/rot je Zelle fuer Capture 15.18. Merke: Farbvergleich immer als Zellenraster-Skript machen, nicht nach Augenmass.
- 09.12. Loop&Smoothing: [Fast]-Feld = Wertfeld Fast/Norml (Captures 15.31: Spalte 33-37, weisser Balken, blauer Text; "Norml" 5 Zeichen, "Fast" rechtsbuendig). Klick wechselt (Wirkung unbekannt, nur Text). Statuszeile ueber "*": "Search" mit Pfeilen links/rechts (ROM \x91/\x93) - steht im Capture 14.40.40; vorher fehlerhaft \x94/\x92 (Pfeile auf/ab) - Pixelvergleich gemacht. Farbklassen-Vergleich Fast/Norml: 0 Abweichungen.
- 09.12. HANDBUCH-NACHSCHLAG (Regel 3) Loop&Smoothing/Wave Graph, Owner's Manual Advanced S. 3-48..3-50 und 3-66..3-67 (Docs/Handbuch_OCR/S760_Owners_Manual_Original.txt Z. 2841-3010, 3728-3830):
  * "*" links: "move the cursor to the '*' ... press S1/DEC and S2/INC to search and set each point automatically" -> bestaetigt Status "Search <-/->" (Capture 14.40.40).
  * Start: "press S1/DEC and S2/INC to specify whether the Start Point and the Loop Start Point will be the same value" ([Start] / [ST&LP]).
  * Wave Graph: F1 Graph = Point/Loop/R-Loop; F3 Zoom = Zoom.X ([1]-[4],[Max]), Zoom.Y ([1]-[5],[Max]), Move.L (On/Off); "Fast"/"Norml" steht NICHT im Handbuch (nur "Fast Delete Mode" S. 3-95, anderes Thema); auch nicht im Supplemental-Manual und nicht in den OS-Seitentexten -> Bedeutung offen, User gefragt.
  * Arrow (Set/Sel) und Label-Hover (Select/-) sind im Handbuch nicht beschrieben.
- 09.12. Loop&Smoothing Sample-Zeile (Capture 15.44.28): Hover = weisser Balken x16-347 (Zeile 4), "[ 2]" + Name blau, Status Dec/Inc. Fehler vorher: Status zeigte "---/---" (LoopSmooth-Zweig kam vor dem Namens-Zweig) und holdDir (Maus gedrueckt halten = Wiederholung) kam fuer die Zeile nie an (LoopSmooth-Zweig gab 0). Beides behoben; Klick links/rechts schaltet Sample (Test 1->2->1). GERATEN/offen: Zeigerposition im Capture nicht sichtbar -> Balken nur wenn der Zeiger rechts der Nummern-Ziffern steht (ab Spalte 5); auf den Ziffern bleibt das Ziffernpaar-Highlight. Andere Seiten mit Sample-Zeile (Truncate, Sampling usw.) nicht geaendert. Farbklassenvergleich: 0 Abweichungen.
- 09.12. Sample-Zeile (Zeile 4 "[ n]Name") auf ALLEN Sample-Seiten gleich (Regel 4): Sampling, Truncate, Area Erase, Cut & Splice, Bit Convert, Time Stretch, Rate Convert, Comp/Expand, Digital Filter, Loop & Smoothing (nicht in den Search-/Q-Sampling-Zustaenden, dort eigener Kopf; Insert/Mixing/Combine/Auto Trun/Norm haben anderen Aufbau - unveraendert). Hover = weisser Balken Zellen 1-21, Text blau (wie Patch-/Sampling-Seite); Status Dec/Inc; Klick links/rechts schaltet Sample, gedrueckt halten wiederholt. Test mit ASan/UBSan: 10 Seiten, kein Fehler; Weiss-Balken je 204 px; Klick 1->2->1. Die vorherige Vermutung (Balken erst ab Spalte 5) entfernt - jetzt wie die Patch-Seite.
- 09.12. Orig Key (Zeile 4, Spalte 26-38) auf allen Seiten mit dieser Kopfzeile (Capture 15.51.04): Hover = weisser Balken Zellen 26-38, "Orig Key:" und Wert blau, Status Dec/Inc, Fadenkreuz weg. Aenderbar: Klick links = Dec, rechts = Inc, gedrueckt halten wiederholt, Mausrad. Bereich laut Handbuch (Advanced S. 3-42, Z. 2587 "Orig Key [A0]-[C8]") = Note 21..108, Engine wird informiert (onSound). Seiten: Truncate, Area Erase, Cut & Splice, Bit Convert, Time Stretch, Rate Convert, Comp/Expand, Digital Filter, Loop & Smoothing. Sampling-Seite hat ihr eigenes Orig-Key-Feld (Zeile 8, schon editierbar, unveraendert). Farbklassenvergleich: 0 Abweichungen; Test ASan/UBSan: Key 58->59->58 auf allen 9 Seiten. Nicht mit JUCE gebaut.
- 09.12. 16:00 User: Start-Label (cyan, invers cyan) stimmt; der zusaetzliche weisse Balken rechts davon (Spalte 7-12 der Start-Zeile) existiert am Geraet NICHT -> entfernt (Start-Zeile: nur Text Spalte 2-6 reagiert, Lücke rechts ist kein Feld, Fadenkreuz bleibt). Offen (TODO 4): Loop/End/R-Loop/End-Zeilen - weisser Balken Spalte 2-12 stammt aus Capture 14.35 ohne sichtbaren Zeiger; vermutlich auch dort nur Text-Breite cyan - bitte Capture mit sichtbarem Zeiger.
- 09.12. 16:02 Loop-/R-Loop-Smoothing "Length" (Captures 16.01/16.02): das Label gehoert zum Feld: Hover = weisser Balken ueber Label+Luecke (links Spalte 2-14, rechts 22-34), Text blau, Wert bleibt weiss, Status Dec/Inc; Klick links=Dec, rechts=Inc, Halten wiederholt, Mausrad. Farbklassenvergleich 0 Abweichungen. Handbuch (Advanced S. 3-50): "Specify the length over which the Loop Start Points and Loop End Points ... will be smoothed" - KEIN Wertebereich genannt, auch nicht in SysEx-/MIDI-Doku -> Bereich 1..4095 bleibt GERATEN (im Code markiert, siehe TODO 9). Regel 4 angewendet: auch die Labels Loop/End/R-Loop/End (Spalte 2-12, Capture 14.35: Status Dec/Inc) aendern jetzt per Klick/Halten/Rad den Wert der Zeile (vorher: Punkt waehlen); Pfeil (Spalte 1) waehlt weiter den Punkt (Set/Sel).

## 09.12. Smoothing Length: Rechtsklick (Capture 16.10.15 -> 16.11.34)
- Handbuch (Owner's Adv. p.3-50, Supplemental "Loop and Smoothing" S.15-16): nichts zu Bereich oder Klick auf Length. Nur Waveform-Klicks beschrieben.
- Capture: Loop 8926..12201 (Laenge 3275), Length 3271 -> nach Rechtsklick 1. Ableitung: Maximum = Loop-Laenge - 4; Inc am Maximum springt auf 1.
- GUESS (Regel 2): Maximum-Formel, Wrap-Verhalten, gleiche Regel fuer R-Loop (relE-relS-4), Dec bei 1 bleibt 1. Im Code markiert, TODO 9.
- Gilt fuer beide Length-Felder (Loop und R-Loop).

## 09.12. Neue Quellen: S-760 Demystified (PDF) + S-770 Owner's Manual (252 JP2-Seiten, OCR in /tmp, Seitenzahlen = Dateiindex)
- Demystified S.8: Smoothing-Laenge per Maus an den zwei Abwaerts-Markern (Loop-Start/-End) ziehen, dann Execute; rueckgaengig machbar.
- S-770 Manual (Datei 0172-0174, "Edit Sample Smoothing"): "Loop-Smoothing Length: Setting 0 - start point" (Bild geprueft). Gilt fuer 770, nicht fuer 760! Weicht von der Capture-Ableitung (Max = Loop-Laenge-4) ab -> Unterschied offen, kein Umbau (Regel 2).
- Nur Smoothing-Execute erzeugt Daten; Length selbst ist ein Parameter. Rechtsklick auf Length steht nirgends.
- Antwort Nutzer: 3271 -> 1 war eine manuelle Aenderung, kein Rechtsklick-Effekt. Wrap-Theorie verworfen, Code ohne Wrap (nur geklemmt, GUESS). Rechtsklick-Sonderverhalten vorerst ignoriert.

## 09.12. 16:45 Sample-Zeile halten + Wellenform-Rechtsklick
- FEHLER (Loop-Seite): Ui::wheel() endete fuer LoopSmooth mit `return false`, Halten/Mausrad auf Sample-Zeile und Orig Key kamen nie an -> behoben (Test: Wheel +1 aendert smpTarget; gilt per Regel 4 auch fuer Orig Key).
- Wellenform: im Code/Notizen NICHT gefunden, dass Abspielen/Scrubben je gebaut wurde. Es gibt nur Zonen (Status "Play/Hold", roter Zeitmarker) und Rechtsklick+Ziehen = Bereich markieren. Engine760 hat keine Vorschau-API. Handbuch Supplemental S.15-16: Linke Taste halten im duennen Kasten ueber der Welle = Scrub (rote Linie, Tempo/Richtung nach Mausposition, % + Pfeil rechts); Rechtsklick im Kasten = Dauerwiedergabe an/aus; Rechtsklick im senkrechten Kasten links = mit Loop abspielen; beide Tasten ziehen = Ausschnitt.
- 09.12. 17:00 Wellenform-Bereich (Rechtsklick halten + ziehen im violetten Kasten): Logik war da (qlDrag, mouseDown/Move/Up funktionieren, Test ok), ABER auf der Loop&Smoothing-Seite wurden Markierung (Cyan, Welle Rot waehrend/Blau nach dem Loslassen) und Zoom-Fenster nur nach Klick auf W.Graph (lsGraph) gezeichnet -> sah aus als ginge nichts. Jetzt setzt das Aufziehen lsGraph=true (GUESS, Code + TODO 10). Farbvergleich per Render: Ziehen = Rot auf Cyan, danach Blau auf Cyan, Zoom unten zeigt den Bereich.
- 09.12. 17:13 Nutzer bestaetigt: Zoom-Fenster auf Loop&Smoothing erst nach dem Aufziehen/Festlegen des Bereichs aktiv -> kein GUESS mehr. Offen: Rolle von W.Graph-Klick.

## 09.12. 17:16 W.Graph = vergroesserte Ansicht (Loop & Smoothing), nach Capture 17.15.55 (Regel 1: Farben mitverglichen)
- Klick auf den W.Graph-Knopf schaltet die Seite um (lsWide); F5 "Param" schaltet zurueck; Seitenwechsel setzt zurueck. Tasten: Mono, KeyStr, L.Unlk (F2/F3 wie vorher), F4 "---" (cyan), F5 "Param". Menue (Perform..System, Mark/Jump/Com) cyan abgedunkelt wie bei den anderen Sondersichten; Parameterfelder/Hover der normalen Seite sind in der Ansicht aus.
- Aufbau (Ui::drawLsWide, Rahmen wie Search-Bild der Sample-Seiten, alle Masse am Capture nachgemessen): Zeile 4 Sample-Zeile (ohne Orig Key/Length), Zeile 5 "Mode:"+Loop-Mode, "[ --- ]" cyan; Uebersicht y49-61 (Balken Start..R-Loop-Start cyan, blau darunter nur bis R-Loop-Start, Loop-Umriss, Release-Teil, Marker), Streifen y72-102 mit ganzer Welle (Mittellinie y89, Skala 12 Zeilen/Vollausschlag = Fit an den Capture, mittlerer Fehler 0,08 Zeilen), cyan Block + blaue Welle, roter Zeitmarker; Zeile 13 "[St SL Ls Ed Rs Re]: Wert D: Datenwert" (Auswahl rot, D: = pcm[Punkt], Capture: pcm[8437] = -6864 stimmt exakt), Detail y118-182 (Balken x44-47 / 594-597 4 px, duenne Linie 590), Zeile 23 "[Point] Zoom X:<Pfeile> Y:Max L:Off [ Fast]" (Klammern cyan).
- Technik: Screen::fill rundet x auf gerade Pixel (1 Bildschirmpixel = 2 logische) - alle senkrechten Linien sind 2 px breit, Capture-Masse sind +-1 verschmiert.
- Pixelvergleich Capture/Emulator (Klassenvergleich je logischem Pixel, ausserhalb Text/Welle): 223 abweichende Pixel von ~100000; uebrig nur Randverschmierung (x=10 / x=26-Schatten).
- GERATEN (markiert, TODO 11): gruene Linie im Detail = der unter P gewaehlte Punkt (im Capture normale Ansicht ~ Start, in der Wide-Ansicht nicht eindeutig); Fensterlage/Blockbreite ohne markierten Bereich; Detail-Amplitude +-30 Zeilen; Bedeutung der Klicks im Bild ([St SL ..], Point, Zoom, Fast) unbekannt - nicht gebaut.
- Test: s760_test um W.Graph-Umschaltung ergaenzt (alle Checks ok); Test fuer Rel-Smoothing-Laenge angepasst (Grenze Loop-Laenge-4).
- 09.12. 17:16 Nachtrag Detailkurve: Kurve = 1 Punkt je Spalte (2 px), 4 Woerter je Spalte, senkrecht verbunden, 271 Spalten, Fensterstart = Anfang des markierten Bereichs (Korrelation Capture/pcm 0,95 bei Start 7729). Gruene Linie bei Start 8437 -> Spalte 177 (x 402) trifft den Capture auf 1 Spalte; rote Linie = Zeitmarker (Hover) trifft ebenfalls. Amplitude 25 Zeilen/Vollausschlag um Zeile 149 (Fit, mittlerer Fehler ~3 Zeilen) = geschaetzt. In der normalen Ansicht rechnet der Capture mit 6 Woertern je Spalte (213 Spalten) - dort NICHT geaendert (Emulator nutzt Fenster = markierter Bereich), nur die gruene Linie ergaenzt.

## 10.12. Manual gefunden: Wave-Graph-Ansicht = S-760 Ver.2 Owner's Manual "OP-760-1" (Docs/Handbuch_OCR/S760_Owners_Manual_OP-760-1.txt, Zeilen ~2085-2345, Seiten Ver.2 4-5 .. 4-8) + Advanced 3-66/3-67 + Supplemental S.15-16
- GRUENE Linie in Graphic C = der zum Bearbeiten gewaehlte Punkt ("The point selected for edited is indicated by a green line", Zeile 2277) -> GUESS entfernt, bestaetigt. Der Punkt steht auch rot in [St SL Ls Ed Rs Re] (Zeile 2235).
- ROTE Linie = "Current Point" (Zeile 2162-2164: laufende Wiedergabeposition, wie Tonkopf); wird gesetzt durch Linksklick im unteren Rahmen von Graphic B bzw. in Graphic C (Zeile 2290/2293) oder per Rechtsklick auf einen Edit-Punkt (springt dorthin). Im Emulator war sie bisher "Position unter der Maus" (qlHoverTime) - Konflikt, siehe unten.
- Linksklick auf einen Edit-Punkt (St SL Ls Ed Rs Re): Wert des Punkts := Current Point. Rechtsklick: Current Point := Ort des Punkts, Punkt rot + gruene Linie (Zeile 2229-2236). Rechtsklick in Graphic C: Edit-Punkt wird an die geklickte Stelle gesetzt (Zeile 2293).
- Graphic B unten: Linksklick = Current Point; rechte Taste halten + nach rechts ziehen = Bereich fuer Graphic C (Zeile 2186-2189; Supplemental: beide Tasten). In Loop/R-Loop-Anzeige ist der Bereich automatisch (nicht aenderbar).
- "Fast/Norm" = Waveform display speed: Norm = Welle genau (langsamer), Fast = Daten ausgeduennt (schneller) (Zeile 2300-2303) -> Bedeutung von "Norml" geklaert (TODO erledigt).
- Display mode Point/Loop/R-Loop: Scroll-Schalter (senkrechte Kaesten links/rechts von Graphic C): Linksklick = nach links, Rechtsklick = nach rechts (Zeile 2243).
- Wiedergabe: oberer Rahmen (Linke Taste halten: rechts vorwaerts, links rueckwaerts, Tempo nach Position, rechte Taste = halbes Tempo; Rechtsklick = Dauerwiedergabe, nochmal Rechtsklick = Stopp; oben rechts Pfeil + %), senkrechter Kasten links (Key On Mode, 4 Tempostufen 100/50/25/12 %). Braucht Vorschau in der Engine - nicht gebaut.
- Graphic A (Loop&Smoothing): Punkte per Ziehen mit linker Taste verschiebbar; Loop-Bereich hellblauer Balken, unwirksame Loops (z.B. Release bei OneShot/Forward) als hellblaue Linie; unten Smoothing-Laengen. - nicht gebaut.
- Waehrend die Wave-Ansicht offen ist, sind Mode-Menue, Mark/Jump und Command-Schalter nicht benutzbar; zurueck mit F5 Param (Zeile 2093-2095) - passt zum gebauten Verhalten.

## 10.12. W.Graph-Bedienung nach Handbuch gebaut (lsWideDown, qlMoveTo, lsWideStripPos) - nicht mit JUCE gebaut / nicht am Geraet getestet
- Zeile [St SL Ls Ed Rs Re]: Rechtsklick = Current Point (rot) := Punkt; Linksklick = Punkt := Current Point. GUESS 10.12.: Klick waehlt den Punkt auch aus.
- Graphic C: Linksklick = Current Point; Rechtsklick = Edit-Punkt dorthin (4 Worte/Spalte). Strip: Linksklick = Current Point; Rechts halten+ziehen = Bereich (Mapping 294.1 Spalten).
- Unterste Zeile: [Point], X, Y, L, Fast/Norm klickbar wie rechts im normalen Bild.
- NICHT gebaut: Wiedergabe (Engine), Scroll-Schalter, Graphic-A-Ziehen. Konflikt normale Ansicht (Hover-Zeitmarke / Linksklick setzt Punkt) offen -> Nutzer fragen.
- Tests: s760_test + /tmp/w3 (ASan) ok.

## 10.12. Rote Linie (Current Point) nur per LINKSKLICK (Nutzer), beide Ansichten
- Hover setzt qlTime nicht mehr. Normale Ansicht: Linksklick im Detail (Zone 5) und in Uebersicht/Streifen setzt qlTime an der Mausposition; Rechtsklick in Uebersicht/Streifen setzt weiter den Edit-Punkt (qlSetPoint, laut Handbuch p.4-8). Grosse Ansicht: schon so gebaut.

## 10.12. Bestaetigt (Nutzer): Klick auf Punktname in [St SL Ls Ed Rs Re] waehlt den Punkt auch aus (GUESS entfernt). Gilt fuer alle Seiten mit gleicher Zeile.

## 10.12. W.Graph-Taste: Mouse-over (nur Loop&Smoothing, normale Ansicht)
- Hover = Taste cyan gefuellt, Schrift schwarz. GUESS 10.12. (wie Dateisymbol/Load-Taste, noch kein Capture) -> in TODO.

## 10.12. Grosse Ansicht: Zoom X wirkt jetzt auf die Detail-Welle
- Worte/Spalte (271 Spalten): Zoom 1 = 4 (Capture), 2 = 11, 3 = 22, 4 = 43, Max = ganzes Sample. GUESS 10.12. (Staffelung proportional zu 427/1152/2304/4608). Mit markiertem Bereich bleibt 4 (Zoomaenderung verwirft den Bereich). Zoom Y wirkte schon (Verstaerkung). Klick in Graphic C nutzt dieselbe Staffelung. Offen: Fensterblock im Streifen folgt dem Zoom noch nicht.

## 10.12. Wellenqualitaet grosse Ansicht (Nutzer: zu dick, zu grob)
- Detail-Welle: Huellkurve je Spalte (alle Worte der Spalte) statt Punkt+Verbindung zum Vorgaenger; Spruenge zwischen Spalten werden in der Mitte geteilt (jede Spalte nimmt die halbe Strecke) -> duenner. Amplitude 31 Zeilen je Richtung um Zeile 150 (volle Detailhoehe, mehr Aufloesung; vorher 25, nur geschaetzt). Breite bleibt 2 px/Spalte (Screen::fill rundet auf gerade Pixel = 1 Bildschirmpixel). Normale Ansicht nicht geaendert.

## 10.12. W.Graph-Taste Hover nach Nutzer-Capture (17-15-25 normal, Maus auf der Taste)
- Rahmen bleibt cyan; die Textzellen (x 512-624, y 176-184) sind cyan gefuellt, Schrift Blue. (GUESS entfernt, TODO 12: Hover-Stil erledigt; Statuszeile beim Hover noch offen.)
- 10.12. Fensterblock im Streifen folgt jetzt dem Zoom (gleiches Fenster wie Detailkurve). Handbuch Advanced 3-67: Zoom.X 1-4 + Max, kleinere Zahl = staerker vergroessert; schwarzer Kasten oben im Graph = Anteil der Gesamtwelle; Zoom.Y 1-5 + Max, Kasten am rechten Rand = Pegelanteil; Move.L: aktueller Punkt in Bildmitte (Y).
- 10.12. Zoom-Klicks in der grossen Ansicht geprueft: Linksklick X/Y = reinzoomen (kleinere Zahl), Rechtsklick = rauszoomen, begrenzt 1..Symbol(X) bzw. 1..Max(Y). Fehler gefunden: X-Feld zeigte immer das Symbol; jetzt Zahl 1-4, Symbol nur bei Stufe 'ganze Welle'.

## 10.12. Wellendarstellung duenner/feiner (Vergleich Capture 17-15-55 wide / 17-15-25 normal)
- Capture: Strichbreite 2 logische px (1 Spalte), flache Stellen 1 Zeile hoch, Spruenge zwischen Spalten nur halbe Strecke je Spalte, kein senkrechtes Schmieren.
- Grosse Ansicht: Zoom 1 (4 Worte/Spalte) = EIN Punkt pro Spalte (wie Geraet), groeberer Zoom = Huellkurve; Spruenge in der Mitte geteilt.
- Normale Ansicht (Regel 4): gleiche Technik (Huellkurve je Spalte, Sprung in der Mitte geteilt) statt Verbindung zum ganzen Vorgaenger.
- Breite bleibt 2 px (Screen::fill rundet auf gerade Pixel). Vergleich per Bildausschnitt (Emulator vs. Capture, 5-fach), Farben: Weiss/Grau, Gruen-Linie wie Capture.

## 10.12. Referenz-Captures 09:40 (gross) / 09:41 (normal), kein Bereich markiert, X = Symbol, Y Max
- Fenster beginnt am gewaehlten Punkt (gruene Linie am linken Rand), NICHT zentriert / Spalte 177. Detail zeigt 1 Wort pro Spalte (Symbol-Stufe): duenne glatte Linie; Fensterblock im Streifen nur ~6 Spalten breit (271 Worte). Gilt in beiden Ansichten (Regel 4).
- Gebaut: qlFrom = Punkt; qlWinOf Symbol = 213 Worte (normal) / 1 Wort/Spalte (gross); Default qlZx = Symbol; X-Feld zeigt Zahl nur wenn nicht Symbol. Mit markiertem Bereich weiter Bereich im Fenster (frueherer Capture, 4 Worte/Spalte = Bereich ~1084 Worte).
- GUESS 10.12.: Bedeutung/Staffelung der Stufen 1-4 (Worte/Spalte 4/11/22/43, normal 427/1152/2304/4608 Worte) und welche Stufe das Symbol ist; Handbuch: 1-4 + Max, kleiner = staerker vergroessert. Offen: Captures mit Stufe 1..4 und Max. Beispieldaten (Disk) weichen vom Geraete-Sample ab (Laenge 0,3 s), daher Wellenform nicht deckungsgleich zu pruefen.

## 10.12. Wellenform: Pixeltreppen (Nutzer, Capture 09:40 stark vergroessert)
- Geraet: jede Spalte (2 px) ist ein Balken vom Wert der VORHERIGEN Spalte bis zum eigenen Wert -> sichtbare Treppen. Meine Mitten-Teilung (halber Sprung je Spalte) machte eine durchgehende Linie -> zurueckgenommen. Jetzt in grosser UND normaler Ansicht: Balken = min/max der Spalte, erweitert um den letzten Wert der Vorgaengerspalte.
- Praezisierung 10.12.: Balken reicht nur BIS ZUR Zeile neben dem Wert der Vorgaengerspalte (nicht einschliesslich) -> Steigung 1 Zeile/Spalte bleibt 1 Zeile dick, Treppen sichtbar (vorher 2 Zeilen dick = durchgehende Linie). Gilt grosse + normale Ansicht.

## 10.12. Wellenspalten halb so breit (Nutzerwunsch)
- Detailwelle (gross + normal): Spalte = 1 logisches px (vorher 2). Gross 542 Spalten, normal 426; Symbol-Stufe = 1 Wort/Spalte -> Fenster 542 bzw. 426 Worte. Gezeichnet mit Screen::pixel (umgeht die gerade-Pixel-Rundung von fill) - BEWUSSTER Bruch der Regel "keine halben Pixel" nur fuer die Welle, auf Wunsch des Nutzers. Das echte Geraet hat 320 Bildschirmpixel (1 px = 2 logisch). Rueckbau: Spaltenbreite 2 in drawLsWide/half().
- Linien (gruen/rot) und Streifenblock folgen dem neuen Fenster (542 Spalten); Klick in Graphic C: Spalte = 1 px.
- 10.12. 10:22 Nutzer: "Wieder zurueck" -> Wellenspalten wieder 2 logische px breit (271 bzw. 213 Spalten, Fill auf geraden Pixeln). Die Halbbreite war nur ein Versuch; Regel "keine halben Pixel" gilt wieder uneingeschraenkt.

## 10.12. Zoom-Problem (Nutzer): Bereich markieren, dann Zoom -> Ansicht sprang an den Wellenanfang, Bereich verschob sich
- Ursache: Zoom-Klick (Feld X) verwarf den markierten Bereich (qlHas=false); Fenster begann danach am gewaehlten Punkt.
- Jetzt: Bereich bleibt markiert (qlAa/qlAb unveraendert), neues Flag qlZoomed; Fenster behaelt seinen Anfang (qlAa), nur die Vergroesserung aendert sich (Worte/Spalte nach Zoomstufe). Neues Aufziehen setzt qlZoomed zurueck. Streifenblock (gross + normal) folgt dem Fenster ab Anfang. Test /tmp/z2 (beide Ansichten): Bereich + Fensteranfang unveraendert nach Links-/Rechtsklick auf X.
- GUESS: ob das echte Geraet beim Zoomen am Anfang oder in der Mitte des Bereichs bleibt (hier: Anfang). Offen: Stufen-Bedeutung (TODO 14).

## 10.12. Captures Sample 7 (RockBSE2m, 13821 Worte) Fast/Norm - Vergleich Emulator mit denselben Daten (Disk L701_1, Sample 6 Index)
- [Norm]: Detailwelle = gefuellte Flaeche von der Mittellinie (Zeile 174) bis zum Wert, Farbe White (Capture grau); [Fast] = duenne Treppenkurve. Eingebaut normal + gross (gross GUESS: Mittellinie 150).
- Overview (normal): obere Leiste Start..Loop END (nicht R-Loop-Start), danach schwarz; Release-Loop nur als kurzer Balken an seiner Position (ganz rechts). Alte Photo-Regel (bis R-Loop-Start) war Sonderfall Loop End = R-Loop-Start.
- Massstab Overview/Streifen (normal): Worte pro logischem px, vorher 416/12264=29.5 (Photo 08.12.), jetzt 13821 -> ende bei x 493 (28.8-29.4 je nach Marke). Jetzt: wpp = max(29.2, Worte/461); Streuung ungeklaert (Rate 30 vs 48 kHz?). Strip-Welle, Klick-Position, Fensterblock folgen derselben Skala.
- Offen: L:--- statt L:Off im Norm-Capture (Bedingung unklar); Status oben rechts Dec/Inc bei Hover auf Fast/Norm-Feld (ist das gebaut?).

## 10.12. Zoom-X-Stufen (4 Captures 10:37:40 .. 10:38:37, Sample 7 RockBSE2m, Daten per Korrelation ausgewertet)
- Worte pro Spalte (213 Spalten, normale Ansicht): 13 / 6 / 3 / ~1 (Korrelation Detailkurve vs. PCM: 0.997 / 0.997 / 0.994 / flach, nur grob). = Stufen 4/3/2/1 (kleiner = staerker vergroessert, Handbuch), Max = ganzes Sample. Das X-Feld zeigt auf allen Stufen dasselbe Symbol (Pfeile) -> Zahl nicht anzeigen (Zahlenanzeige von vorhin entfernt).
- Rote Linie (Current Point = 3305 in allen Captures) bleibt beim Zoomen im Bild: Spalte 154 / 167 / 167 / 212. Streifenblock = Fenster (Breite stimmt). Gebaut: Zoom haelt den relativen Ort der roten Linie (Anteil im alten Fenster), ausserhalb 0.78 (GUESS), ohne rote Linie bleibt der Fensteranfang (GUESS). Abweichung zum Geraet: letzter Schritt Anfang 3093 (Gerät) vs 3151 (Emulator), erster 2301 vs 2378.
- Standardstufe beim Oeffnen = Stufe 1 (1 Wort/Spalte, Capture ohne Bereich). Mit markiertem Bereich weiter Bereich = Fenster bis zum ersten Zoom.
- Gross: gleiche Staffelung (271 Spalten), nicht per Capture belegt.

## 10.12. Wellenform-Feinabgleich (Nutzer: Linienstaerke/Darstellung weicht ab) - spaltenweise gegen die Zoom-Captures
- Methode: je Spalte (213) Zeile(n) der Geraetekurve gemessen und mit PCM (bekannte Position/Stufe) verglichen.
- Befund 1: Mittelachse war 1 Zeile zu tief: Geraet 173.25 (Zeile 173), nicht 174; 14 Zeilen fuer Vollaussteuerung bleiben. Gefittet an 200 Spalten x 3 Captures (80 % der Spalten liegen exakt im Geraetebereich, Rest +-1 Zeile; Mittelwert-Fehler 0.24). Norm-Fuellung ab Zeile 173.
- Befund 2: Dicke je Spalte = Zeilen zwischen eigenem Wert und dem der Vorgaengerspalte (ohne dessen Zeile): Delta 0/1 -> 1 Zeile, Delta 2 -> 2 Zeilen (Geraet Stufe 13: 1 Zeile 52x, 2 Zeilen 24x). Das ist die schon gebaute Regel; die zu dicke Linie kam hauptsaechlich von der falschen Mittelachse/Rundung (zusaetzliche Spruenge).
- Rest: Sample-Position je Spalte kann +-1 Zeile abweichen (Geraet vermutlich andere Abtastung, z.B. interpoliert); Mittelwert-/Max-Abtastung schlechter (0.67-0.71 gegen 0.76-0.85 bei Einzelpunkt).
- Grosse Ansicht: Mittelachse 150 / 31 Zeilen weiter GUESS (kein Capture).

## 10.12. Treppenverhalten / Pixelzahl (Nutzer: klare Unterschiede in der Interpretation der Welle)
- Pixelweiser Vergleich (Raster 213 Spalten x 29 Zeilen aus den 3 Zoom-Captures): Geraet 225 / 278 / 218 Pixel, Emulator vorher 266 / ... -> zu viele. Ursache: normale Ansicht nahm je Spalte die Huellkurve ALLER Worte der Spalte (bei 6 Worten/Spalte deutlich dicker). Geraet: EIN Punkt pro Spalte (erstes Wort der Spalte; Mittelwert/Huellkurve passen schlechter).
- Verbindungsregel getestet (Pixel-Abweichung L6/L3/L13): nur Punkt 108/71/151; zum Vorgaenger (ohne dessen Zeile) 109/71/168; zum Vorgaenger einschliesslich 140/73/251; Mitte 120/73/155; zum NAECHSTEN (ohne dessen Zeile) 107/71/126 -> beste Regel. Jetzt: Spalte reicht von ihrem Wert bis zur Zeile VOR dem Wert der Folgespalte. Gilt normale + grosse Ansicht (gross: ein Punkt je Spalte auf jeder Stufe).
- Ergebnis jetzt: Pixelzahl 213 / 251 / 212 (Geraet 225 / 278 / 218). Rest-Abweichung = Werte +-1 Zeile (ca. 20 % der Spalten), Ursache offen.
- Zeilenabstand/Pixelmass: 1 Zeile = 1 logische Zeile (3.745 Capture-Pixel), Spalte = 2 logische px (3.76) - wie im Emulator; Pixelbreite/-hoehe stimmen.
