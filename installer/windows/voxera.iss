; VOXERA – Windows installer (Inno Setup 6)
; Build after a Release build (scripts\build_windows.bat):
;   iscc /DAppVersion=1.0.0 installer\windows\voxera.iss
; Output: dist\VOXERA-<version>-Windows-x64.exe
; Optional code signing: configure a sign tool in Inno Setup and pass /DSignTool=<name>.

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif
#define Artefacts "..\..\build\VOXERA_artefacts\Release"

[Setup]
AppId={{6B0E3C2A-8D51-4C7B-9F1E-5A2D7C4B9E10}
AppName=VOXERA
AppVersion={#AppVersion}
AppPublisher=VOXERA Audio
DefaultDirName={autopf}\VOXERA
DefaultGroupName=VOXERA
DisableProgramGroupPage=yes
OutputDir=..\..\dist
OutputBaseFilename=VOXERA-{#AppVersion}-Windows-x64
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=VOXERA {#AppVersion}
#ifdef SignTool
SignTool={#SignTool}
#endif

[Types]
Name: "full"; Description: "VST3 and Standalone"
Name: "custom"; Description: "Custom"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plug-in (Common Files\VST3)"; Types: full custom
Name: "standalone"; Description: "Standalone application"; Types: full custom

[Files]
Source: "{#Artefacts}\VST3\VOXERA.vst3\*"; DestDir: "{commoncf64}\VST3\VOXERA.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Artefacts}\Standalone\VOXERA.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{group}\VOXERA"; Filename: "{app}\VOXERA.exe"; Components: standalone
Name: "{group}\Uninstall VOXERA"; Filename: "{uninstallexe}"

[Messages]
FinishedLabel=VOXERA is installed. Rescan plug-ins in your DAW. Your presets and samples in %APPDATA%\VOXERA were not modified.
