[Setup]
AppName=Frenazo
AppVersion=1.0.0
AppPublisher=EiiB Music
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir=..\out
OutputBaseFilename=Frenazo-Windows-Setup
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Uninstallable=yes

[Files]
Source: "..\build\Frenazo_artefacts\Release\VST3\Frenazo.vst3\*"; DestDir: "{commoncf64}\VST3\Frenazo.vst3"; Flags: recursesubdirs ignoreversion
