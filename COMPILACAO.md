# AI VOICE PRO — Compilação e instalação

## Opção A — Compilar no seu PC Windows (recomendado)

### O que instalar (uma vez só)

1. **Visual Studio 2022** (Community é gratuito) com a carga de trabalho **"Desenvolvimento para desktop com C++"**.
2. **CMake 3.22 ou mais novo**: https://cmake.org/download/ (marque *"Add CMake to the system PATH"*).
3. **Git**: https://git-scm.com/download/win (o CMake usa o Git para baixar o JUCE automaticamente).

### Compilar

Abra a pasta do projeto e dê dois cliques em **`build_windows.bat`** (ou rode no Prompt de Comando).

O script:

1. configura o projeto para x64 (o JUCE 8.0.4 é baixado automaticamente na primeira vez);
2. compila em **Release**;
3. roda a bancada de testes do motor de áudio (latência, clipping, NaN, presets, taxas de amostragem);
4. se você executar como **Administrador**, copia o plugin para `C:\Program Files\Common Files\VST3\`.

Resultado:

```
build\AIVoicePro_artefacts\Release\VST3\AI VOICE PRO.vst3        <- plugin
build\AIVoicePro_artefacts\Release\Standalone\AI VOICE PRO.exe   <- versão standalone
```

Se você já tiver o JUCE baixado: `build_windows.bat C:\caminho\do\JUCE`

### Compilar manualmente (equivalente)

```bat
cmake -B build -A x64
cmake --build build --config Release --parallel
```

Abrir no Visual Studio: `cmake -B build -A x64` e depois abra `build\AIVoicePro.sln`.

### Opções do CMake

| Opção | Padrão | Função |
|---|---|---|
| `JUCE_DIR` | vazio | Usa uma cópia local do JUCE em vez de baixar |
| `JUCE_GIT_TAG` | `8.0.4` | Versão do JUCE baixada |
| `AIVP_STANDALONE` | `ON` | Gera também o `.exe` standalone |
| `AIVP_BUILD_TESTS` | `ON` | Compila a bancada de testes offline |
| `AIVP_BUILD_HOST_TEST` | `OFF` | Compila um host que carrega o `.vst3` como um DAW e testa tudo |

## Opção B — Compilar na nuvem pelo GitHub (sem instalar nada)

1. Crie um repositório no GitHub e envie esta pasta inteira (inclusive `.github/`).
2. Abra a aba **Actions** → **Build Windows VST3** → *Run workflow*.
3. Ao terminar (~10 min), baixe em **Artifacts**:
   - `AIVoicePro-VST3-Windows-x64` (pasta do plugin)
   - `AIVoicePro-Setup-Windows-x64` (instalador `.exe`)

## Gerar o instalador

Instale o **Inno Setup 6** (https://jrsoftware.org/isdl.php), compile o projeto em Release e rode:

```bat
"C:\Program Files (x86)\Inno Setup 6\ISCC.exe" AIVoicePro.iss
```

O instalador sai em `dist\AIVoicePro-1.0.0-Windows-x64-Setup.exe`. Ele instala:

- o plugin em `C:\Program Files\Common Files\VST3\AI VOICE PRO.vst3`
- o standalone, o manual e os presets em `C:\Program Files\AI Voice Pro\`

## Instalação manual (sem instalador)

Copie a pasta inteira **`AI VOICE PRO.vst3`** para:

```
C:\Program Files\Common Files\VST3\
```

### Sound Forge Pro

1. Abra **Options → Preferences → VST Effects**.
2. Confira se `C:\Program Files\Common Files\VST3` está na lista de pastas (se não estiver, use *Add path*).
3. Clique em **Refresh** para reescanear.
4. O plugin aparece como **AI VOICE PRO** (fabricante *AI Voice Audio*) no menu de efeitos / Plug-In Chooser.

### Outros DAWs

Reaper, Cubase, Studio One, Audition, FL Studio, Ableton Live etc.: basta reescanear os plugins VST3.

## Problemas comuns

| Sintoma | Solução |
|---|---|
| `CMake não encontrado` | Reinstale o CMake marcando *Add to PATH* e abra um novo prompt |
| `No CMAKE_CXX_COMPILER could be found` | Instale a carga *Desenvolvimento para desktop com C++* no Visual Studio |
| Erro ao baixar o JUCE | Verifique o Git/Internet ou baixe o JUCE 8.0.4 e use `-DJUCE_DIR=...` |
| Plugin não aparece no Sound Forge | Confira a pasta VST3 nas preferências e clique em *Refresh* |
| Erro com Visual Studio muito novo | Use uma versão mais nova do JUCE: `-DJUCE_GIT_TAG=<tag>` com a tag mais recente de github.com/juce-framework/JUCE/releases |

## Testes incluídos

```bat
build\Release\AIVoiceProOfflineTest.exe minha_voz.wav pasta_saida
```

Processa sua gravação (WAV mono ou o 1º canal) com os 8 presets, nas 4 taxas de amostragem, e grava `out_1.wav` … `out_8.wav` para você comparar. Sem arquivo, usa uma voz sintética.
