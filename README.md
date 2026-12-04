# Simple Synth (JUCE)

Polyfonisk synth (8 röster): Sine/Saw/Square (PolyBLEP), ADSR, lågpassfilter (cutoff/resonance), gain.

Minimal Visual Studio 2026-lösning utan CMake. JUCE 9.0.6 (bara de moduler som behövs) ligger i `JUCE/modules`.

## Filer
- `SimpleSynth.slnx`: lösningen
- `SimpleSynth_Standalone.vcxproj`: fristående app (.exe)
- `SimpleSynth_VST3.vcxproj`: VST3-plugin
- `SimpleSynth.props`: gemensamma inställningar (plugin-namn, koder, JUCE-flaggor, källfiler)
- `Source/`: synthens kod

## Bygga
1. Visual Studio 2026 med "Desktop development with C++".
2. Öppna `SimpleSynth.slnx`, välj Debug/Release x64 och bygg.
   Sätt `SimpleSynth_Standalone` som startup project för att testa direkt.

Från kommandoraden (Developer PowerShell for VS 2026):

    msbuild SimpleSynth.slnx /m /p:Configuration=Release /p:Platform=x64

## Utdata
- `bin/<Config>/Standalone/Simple Synth.exe`
- `bin/<Config>/VST3/Simple Synth.vst3/`: kopiera hela mappen till `C:\Program Files\Common Files\VST3\`

Nya `.cpp`-filer läggs till i `SimpleSynth.props` (ItemGroup "Egen kod") så att båda projekten får dem.
