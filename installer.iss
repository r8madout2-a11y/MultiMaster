[Setup]
AppName=MultiMaster
AppVersion=1.0.0
AppPublisher=DJ MXIKE
DefaultDirName={commoncf64}\VST3\MultiMaster.vst3
DisableDirPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputBaseFilename=MultiMaster_Setup
[Files]
Source: "build\MultiMaster_artefacts\Release\VST3\MultiMaster.vst3\*"; DestDir: "{app}"; Flags: recursesubdirs
