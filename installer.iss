[Setup]
AppName=Kingly Ambience
AppVersion=1.0.0
AppPublisher=ON Productions
DefaultDirName={autopf}\Kingly Ambience
DefaultGroupName=Kingly Ambience
OutputDir=installer
OutputBaseFilename=KinglyAmbience-Windows-Setup
SetupIconFile=icon.ico
UninstallDisplayIcon={app}\Kingly Ambience.exe
LicenseFile=EULA.txt
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible

[InstallDelete]
; clear out earlier versions
Type: filesandordirs; Name: "{commoncf64}\VST3\Kingly Ambience.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Kingly Ambience Loops.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\Kingly Ambience Pluck.vst3"
Type: files; Name: "{app}\Kingly Ambience Loops.exe"
Type: files; Name: "{app}\Kingly Ambience Pluck.exe"
Type: files; Name: "{group}\Kingly Ambience Loops.lnk"
Type: files; Name: "{group}\Kingly Ambience Pluck.lnk"

[Files]
Source: "build\KingAmb_artefacts\Release\VST3\Kingly Ambience.vst3\Contents\x86_64-win\Kingly Ambience.vst3"; DestDir: "{commoncf64}\VST3"; Flags: ignoreversion
Source: "build\KingAmb_artefacts\Release\Standalone\Kingly Ambience.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\Kingly Ambience"; Filename: "{app}\Kingly Ambience.exe"
Name: "{autodesktop}\Kingly Ambience"; Filename: "{app}\Kingly Ambience.exe"
