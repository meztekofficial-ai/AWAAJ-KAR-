#define AppName "StutterBox"
#define AppVersion "1.0.0"
#ifndef PluginPath
  #define PluginPath "build\StutterBox_artefacts\Release\VST3\StutterBox.vst3"
#endif

[Setup]
AppId={{C0A9A6B1-89A8-4D1C-8E53-5C7D9D8B2A11}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=MEZ-TEK
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
Uninstallable=yes
ArchitecturesInstallIn64BitMode=x64
OutputDir=installer-output
OutputBaseFilename=StutterBox-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "{#PluginPath}\*"; DestDir: "{commoncf64}\VST3\StutterBox.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\StutterBox.vst3"
