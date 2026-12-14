# AI VOICE PRO — Neural Voice Processor (VST3)

Processador vocal em C++/JUCE que dá a uma voz gravada em microfone a textura das vozes sintéticas premium: limpa, polida, uniforme, brilhante, encorpada e definida.

- **11 módulos DSP integrados**: passa-altas inteligente com guarda de plosivas, limpeza adaptativa, nivelador, EQ de 7 bandas, EQ dinâmica, controle de ressonâncias (24 bandas), de-esser split-band, estágio harmônico com oversampling 2x, compressor multibanda Linkwitz-Riley, densidade paralela e limiter com lookahead.
- **11 controles** (AI VOICE AMOUNT + 10 macros), **8 presets**, A/B, bypass com crossfade, medidores, espectro, indicadores de módulo.
- VST3 + Standalone, Windows 64 bits, 44,1–96 kHz, latência de ~2 ms, 100% offline.

## Arquivos

Todos os arquivos ficam na mesma pasta (sem subpastas), para facilitar o envio ao GitHub:
motor DSP (`DspCommon.h`, `Oversampler2x.h`, `VoiceEngine.h`), plugin (`PluginProcessor.*`, `PluginEditor.*`, `Presets.h`),
testes (`OfflineTest.cpp`, `HostTest.cpp`), instalador (`AIVoicePro.iss`), presets (`*.aivp`) e documentação (`MANUAL.md`, `COMPILACAO.md`).

## Compilar (Windows)

```bat
build_windows.bat
```

Detalhes, requisitos e instalador: [COMPILACAO.md](COMPILACAO.md). Uso: [MANUAL.md](MANUAL.md).
