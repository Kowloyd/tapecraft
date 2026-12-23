; TAPECRAFT — Windows installer (Inno Setup 6). NOT built yet.
; 1. Build:   cmake -B build-win -G "Visual Studio 17 2022" -A x64 -DTAPECRAFT_JUCE_DIR=External/JUCE
;             cmake --build build-win --config Release --target Tapecraft_VST3 Tapecraft_Standalone
; 2. (Recommended) sign TAPECRAFT.vst3\Contents\x86_64-win\TAPECRAFT.vst3 and TAPECRAFT.exe with signtool.
; 3. Compile this script with ISCC.exe from the repository root:  ISCC Packaging\windows\TAPECRAFT.iss

#define AppName "TAPECRAFT"
#define AppVersion "1.0.0"
#define Artefacts "..\..\build-win\Tapecraft_artefacts\Release"

[Setup]
AppId={{6B0E5C2E-6E5B-4C1F-9C1A-7A3D2F0B1C11}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=Magneto Audio
DefaultDirName={autopf}\Magneto Audio\{#AppName}
DefaultGroupName={#AppName}
OutputDir=..\..\dist\windows
OutputBaseFilename=TAPECRAFT-{#AppVersion}-Windows-x64
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
Compression=lzma2
SolidCompression=yes
PrivilegesRequired=admin
DisableProgramGroupPage=yes

[Types]
Name: "full"; Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin"; Types: full custom; Flags: fixed
Name: "standalone"; Description: "Standalone application"; Types: full

[Files]
Source: "{#Artefacts}\VST3\TAPECRAFT.vst3\*"; DestDir: "{commoncf64}\VST3\TAPECRAFT.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: vst3
Source: "{#Artefacts}\Standalone\TAPECRAFT.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: standalone
Source: "..\..\README.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\TAPECRAFT.exe"; Components: standalone
Name: "{group}\Uninstall {#AppName}"; Filename: "{uninstallexe}"
