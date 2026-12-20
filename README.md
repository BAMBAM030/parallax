# ABRACATABRA Parallax 1.2.0

**Vier Layer, 16 Stimmen und 57 Presets für macOS auf Apple Silicon.** Parallax ist ein VST3-Instrument mit Wavetables, FM, Ringmodulation, Rauschen, Sample- und Granularsynthese. Das Orbit-Pad blendet die vier Layer ineinander. Die integrierte Preset-Bank enthält 25 Originals sowie 16 Psytrance- und 16 Goa-Sounds.

[**VST3 für macOS herunterladen**](https://github.com/BAMBAM030/parallax/releases/latest) · [Psytrance & Goa: Presets und Spielweisen](Psy-Goa.md) · [Build](#lokaler-build) · [Lizenz](LICENSE)

![Parallax – Editor mit Polar Bloom, Orbit-Pad und Layer A](docs/Parallax.png)

## Installation

1. Unter **Releases → Assets** die Datei `Parallax-1.2.0-macOS-arm64.zip` auswählen, nicht GitHubs automatisch erzeugte Source-Code-Archive. Die veröffentlichte Binärdatei ist für Apple Silicon gebaut (Deployment Target macOS 27.3). Kein Intel-, Windows- oder AU-Build.
2. Optional die SHA-256-Prüfsumme mit `shasum -a 256 -c Parallax-1.2.0-macOS-arm64.zip.sha256` im Download-Ordner prüfen. Dazu beide Dateien herunterladen.
3. DAW beenden. ZIP entpacken und das vollständige Bundle `Parallax.vst3` nach `~/Library/Audio/Plug-Ins/VST3/ABRACATABRA/` kopieren. Eine ältere Fassung vorher außerhalb der Scan-Ordner sichern.
4. In Live 12 **Einstellungen → Plug-ins → Systemeigener VST3-Ordner** einschalten und bei Bedarf neu scannen. Das Instrument unter **VST3 → ABRACATABRA** auswählen.

Das Bundle ist lokal ad hoc signiert und nicht von Apple notarisiert. macOS kann den Start blockieren. In diesem Fall den Build aus den Quellen verwenden, statt Sicherheitseinstellungen zu deaktivieren.

## Neue Sounds in 1.2

32 zusätzliche Sounds. Siehe [Psytrance und Goa: Presets und Spielweisen](Psy-Goa.md). Alte Nummern und der Init-Platz bleiben erhalten.

## Editor 1.1

Die vier farbigen Register zeigen die aktuell geladene Quelle. Jede Layer-Seite trennt Quelle, Pegel/Stimmung, Filter und Amplitudenhüllkurve. Die ADSR-Kurve ist eine schematische Vorschau, keine Messung. Ausgeblendete Funktionen sind abgedimmt, bleiben aber für Automation editierbar. Der globale Blend-Regler entspricht dem Host-Parameter Orbit Mix. Zeitwerte in ms, LFO Rate in Hz, Tune in Halbtönen, Fine in Cent, Anteile in Prozent. Decay zeigt die Zeitkonstante. Doppelklick auf das Wertefeld für Direkteingabe. Das Mausrad ändert keine Parameter. Modulationsmatrix und Arp + FX liegen rechts neben den Layern. DSP, Werkspresets, Zustandsformat und Parameter-IDs sind unverändert.

## Einstieg in Live 12

Plug-ins → VST3 → ABRACATABRA → Parallax auf eine MIDI-Spur ziehen. Presets oben wählen. **Pad / Polar Bloom**: einen Akkord halten und den Punkt im Orbit-Feld bewegen. A und B liegen unten, C und D oben. Orbit Mix regelt die Stärke der Überblendung. Bei 0 spielen die eingestellten Layer-Pegel ohne XY-Blende. X und Y sind auch einzeln bedienbar. **Arp / Canopy Steps** folgt dem Projekttempo und startet mit dem ersten Tastendruck. **Init / Single Wave** lässt ausschließlich A spielen; Level der weiteren Layer zum Aktivieren aufdrehen.

- Vier Layer teilen 16 Stimmen. Tune: Halbtöne, Fine: Cent. Shape: Wavetable-Position, FM-/Ring-Charakter, Sample-Start (beim Triggern) oder Grain-Leseposition. Bei Noise ohne Funktion. Grain steuert die Fensterdauer im Granularmodus. Unison wirkt auf die synthetischen Oszillatoren, nicht auf Samples. Filter pro Layer: LP 12, BP, HP, Notch oder LP 24. Env Depth führt die Amplitudenhüllkurve zum Filter.
- Im aktiven Layer eine lokale WAV/AIFF-Datei hineinziehen oder Load audio wählen. 32 bis 960 000 Frames pro Layer, ein oder zwei Kanäle, 8 bis 192 kHz. Stereo wird zu Mono summiert, Wiedergabe als Schleife mit Grundnote MIDI 60. Für weiche Übergänge gelooptes Material verwenden. Im Granularmodus bleibt die Quelle beim Import granular. Eigene Samples werden in den Plug-in-Zustand eingebettet, beim Presetwechsel im Layer beibehalten und mit Clear wieder auf die interne Quelle gesetzt. Eigene Klänge mit Lives Geräte-Preset-Funktion oder im Set sichern. Die Werksliste zeigt das Ausgangspreset, nicht den Bearbeitungsstand. Mutate variiert Parameter; Revert stellt den Stand vor der letzten Mutation innerhalb der aktuellen Editor-Sitzung wieder her, einschließlich danach veränderter Regler.
- Matrix: vier globale Routen, positive oder negative Tiefe. Rate regelt LFO 1. LFO 2 ist langsam und fest. Die Standardbelegung nutzt Modulationsrad für Cutoff und Kanaldruck für Shape. Arp und Echo beziehen das Tempo vom Host, nicht die absolute Position. Noten neu anschlagen, wenn Arp an- oder abgeschaltet wird.
- Live-Automation: Konfigurieren → einzelnen Regler bewegen → Konfigurieren aus → Rechtsklick auf Lives Regler → Automation anzeigen. Für Orbit X und Orbit Y die Einzelregler benutzen. Keine Automationsaufnahme während der Konfiguration.

## Lokaler Build

Voraussetzungen: Apple Command Line Tools mit C++17, CMake ab 3.22, Ninja und Python 3. Für einen Checkout aus GitHub zusätzlich Git und Internetzugang. Das Release-ZIP enthält dagegen unter `Source/` die vollständigen Quellen einschließlich vorbereitetem JUCE. Im jeweiligen Quellverzeichnis ausführen:

```sh
python3 bootstrap.py
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build --target BankTest EngineTest Panel Probe Parallax_VST3 -j 5
codesign -f -s - build/Parallax_artefacts/Release/VST3/Parallax.vst3
ctest --test-dir build --output-on-failure
```

Panel erstellt build/Editor.png, prüft eingebettete Samples mit einem eigenen Testsignal und entfernt nur die Testdatei. Probe lädt das tatsächliche VST3. Kein automatischer Installationsschritt.

## Lizenz und Abhängigkeiten

Parallax © 2026 ABRACATABRA. Der eigene Quellcode, die integrierten Presets und die Dokumentation stehen unter der [GNU Affero General Public License, Version 3](LICENSE) (AGPL-3.0-only), ohne Gewährleistung. Bei Weitergabe gelten die Bedingungen dieser Lizenz. Fremdkomponenten behalten ihre jeweiligen Lizenz- und Urheberrechtshinweise.

Der Build verwendet [JUCE 8.0.12](https://github.com/juce-framework/JUCE/tree/29396c22c93392d6738e021b83196283d6e4d850) unter AGPLv3. Das Release enthält `Source/JUCE/LICENSE.md` mit Verweisen auf die mitgelieferten Drittlizenzen. Änderung von ABRACATABRA am 20.12.2026: `modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp` prüft das Ergebnis von `createContextMenu` auf null. `bootstrap.py` reproduziert diese Änderung und prüft die Dateisumme. VST ist eine Marke der Steinberg Media Technologies GmbH.
