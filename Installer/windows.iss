[Setup]
AppId={{6B0E8B0C-6E0B-4C52-9C55-5E55104A5C01}
AppName=Session Rack
AppVersion=2.1.0
AppPublisher=Session Rack
DefaultDirName={autopf}\Session Rack
DisableProgramGroupPage=yes
DisableDirPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=SessionRack-Windows-Setup
Compression=lzma2
SolidCompression=yes
UninstallDisplayIcon={app}\Session Rack.exe
[Files]
Source: "..\build\SessionRack_artefacts\Release\VST3\Session Rack.vst3\*"; DestDir: "{commoncf64}\VST3\Session Rack.vst3"; Flags: recursesubdirs ignoreversion
Source: "..\build\SessionRack_artefacts\Release\Standalone\Session Rack.exe"; DestDir: "{app}"; Flags: ignoreversion
[Icons]
Name: "{autoprograms}\Session Rack"; Filename: "{app}\Session Rack.exe"
