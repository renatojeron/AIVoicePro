@echo off
REM ==========================================================================
REM  AI VOICE PRO - compilação no Windows (Visual Studio 2022 ou mais novo + CMake)
REM  Execute no "Developer Command Prompt for VS" ou num prompt normal com CMake no PATH.
REM  Opcional: build_windows.bat C:\JUCE   (usa uma cópia local do JUCE)
REM ==========================================================================
setlocal
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 (
  echo [ERRO] CMake nao encontrado. Instale em https://cmake.org/download/ e marque "Add CMake to PATH".
  exit /b 1
)

set JUCE_ARG=
if not "%~1"=="" set JUCE_ARG=-DJUCE_DIR="%~1"

echo.
echo === 1/3 Configurando projeto (x64) ===
cmake -B build -A x64 -DAIVP_BUILD_TESTS=ON %JUCE_ARG%
if errorlevel 1 goto :fail

echo.
echo === 2/3 Compilando Release ===
cmake --build build --config Release --parallel
if errorlevel 1 goto :fail

echo.
echo === 3/3 Testando o motor de audio ===
build\Release\AIVoiceProOfflineTest.exe nenhum.wav build
if errorlevel 1 goto :fail

echo.
echo Plugin gerado em:
echo   %CD%\build\AIVoicePro_artefacts\Release\VST3\AI VOICE PRO.vst3
echo.

REM Copia para a pasta padrao de VST3 (precisa de permissao de administrador)
net session >nul 2>nul
if errorlevel 1 (
  echo Para instalar, copie a pasta "AI VOICE PRO.vst3" para:
  echo   C:\Program Files\Common Files\VST3\
  echo ou rode este arquivo como Administrador.
) else (
  xcopy /E /I /Y "build\AIVoicePro_artefacts\Release\VST3\AI VOICE PRO.vst3" "%CommonProgramFiles%\VST3\AI VOICE PRO.vst3" >nul
  echo Instalado em %CommonProgramFiles%\VST3\AI VOICE PRO.vst3
)
exit /b 0

:fail
echo.
echo [ERRO] A compilacao falhou. Veja as mensagens acima e o arquivo COMPILACAO.md
exit /b 1
