[Setup]
AppName=Kingly Ambience
AppVersion=0.3.0
AppPublisher=ON Productions
DefaultDirName={autopf}\Kingly Ambience
DefaultGroupName=Kingly Ambience
OutputDir=installer
OutputBaseFilename=KinglyAmbience-Windows-Setup
SetupIconFile=icon.ico
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

[Files]
Source: "build\KALoops_artefacts\Release\VST3\*"; DestDir: "{commoncf64}\VST3"; Flags: recursesubdirs ignoreversion
Source: "build\KAPluck_artefacts\Release\VST3\*"; DestDir: "{commoncf64}\VST3"; Flags: recursesubdirs ignoreversion
Source: "build\KALoops_artefacts\Release\Standalone\*.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "build\KAPluck_artefacts\Release\Standalone\*.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Kingly Ambience Loops"; Filename: "{app}\Kingly Ambience Loops.exe"
Name: "{group}\Kingly Ambience Pluck"; Filename: "{app}\Kingly Ambience Pluck.exe"
