; Instalador de Windows para los plugins de EiiB Music (Inno Setup 6)

#ifndef AppVersion
  #define AppVersion "1.0.0"
#endif

[Setup]
AppName=EiiB Music Plugins
AppVersion={#AppVersion}
AppPublisher=EiiB Music
AppId={{CCCCDCEC-C85D-4AC4-B55B-4FE73E4266EA}
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir=Output
OutputBaseFilename=EiiB-Plugins-Windows
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
Uninstallable=yes
UninstallDisplayName=EiiB Music Plugins

[Types]
Name: "full"; Description: "Todos los plugins"
Name: "custom"; Description: "Elegir"; Flags: iscustom

[Components]
Name: "bombo";   Description: "Bombo (ducking tipo sidechain)";  Types: full custom
Name: "mutante"; Description: "Mutante (tono y formante)";       Types: full custom
Name: "vaiven";  Description: "Vaiven (autopan)";                Types: full custom

[Files]
Source: "..\build\plugins\Bombo\Bombo_artefacts\Release\VST3\Bombo.vst3\*";       DestDir: "{commoncf64}\VST3\Bombo.vst3";   Components: bombo;   Flags: recursesubdirs createallsubdirs ignoreversion
Source: "..\build\plugins\Mutante\Mutante_artefacts\Release\VST3\Mutante.vst3\*"; DestDir: "{commoncf64}\VST3\Mutante.vst3"; Components: mutante; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "..\build\plugins\Vaiven\Vaiven_artefacts\Release\VST3\Vaiven.vst3\*";    DestDir: "{commoncf64}\VST3\Vaiven.vst3";  Components: vaiven;  Flags: recursesubdirs createallsubdirs ignoreversion
