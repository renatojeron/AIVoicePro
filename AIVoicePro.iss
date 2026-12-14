; AI VOICE PRO - Instalador para Windows 64 bits (Inno Setup 6)
; Compile com:  iscc installer\AIVoicePro.iss   (depois de compilar o projeto em Release)

#define AppName      "AI VOICE PRO"
#define AppVersion   "1.0.0"
#define AppPublisher "AI Voice Audio"
#define BuildDir     "build\AIVoicePro_artefacts\Release"

[Setup]
AppId={{6E3A3B0C-7D51-4E7A-9A3E-5B1C2F0AA1F1}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\AI Voice Pro
DefaultGroupName=AI Voice Pro
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=dist
OutputBaseFilename=AIVoicePro-{#AppVersion}-Windows-x64-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName={#AppName}

[Languages]
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Components]
Name: "vst3";       Description: "Plugin VST3 (Sound Forge, Reaper, Cubase, Studio One...)"; Types: full compact custom; Flags: fixed
Name: "standalone"; Description: "Aplicativo Standalone (uso sem DAW)"; Types: full

[Files]
; Plugin VST3 -> C:\Program Files\Common Files\VST3
Source: "{#BuildDir}\VST3\AI VOICE PRO.vst3\*"; DestDir: "{commoncf64}\VST3\AI VOICE PRO.vst3"; Components: vst3; Flags: recursesubdirs createallsubdirs ignoreversion
; Standalone
Source: "{#BuildDir}\Standalone\AI VOICE PRO.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion
; Documentação e presets de exemplo
Source: "MANUAL.md";      DestDir: "{app}\docs"; Flags: ignoreversion
Source: "COMPILACAO.md";  DestDir: "{app}\docs"; Flags: ignoreversion
Source: "*.aivp";      DestDir: "{app}\Presets"; Flags: ignoreversion

[Icons]
Name: "{group}\AI VOICE PRO (Standalone)"; Filename: "{app}\AI VOICE PRO.exe"; Components: standalone
Name: "{group}\Manual do AI VOICE PRO"; Filename: "{app}\docs\MANUAL.md"
Name: "{group}\Desinstalar AI VOICE PRO"; Filename: "{uninstallexe}"

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\AI VOICE PRO.vst3"
