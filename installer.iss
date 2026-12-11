
[Setup]
AppId=Skreensaver
AppName=Skreensaver
AppVersion=1.0b
AppPublisher=Prometheus Alexander
SetupIconFile=assets\skreensaver.ico
DefaultDirName={localappdata}\Programs\Skreensaver
DefaultGroupName=Skreensaver
OutputDir=release
OutputBaseFilename=Skreensaver-Setup-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
UninstallDisplayIcon={app}\skreensaver.exe

[Files]
Source: "dist-windows\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"

[Icons]
Name: "{group}\Skreensaver"; Filename: "{app}\skreensaver.exe"
Name: "{group}\Uninstall Skreensaver"; Filename: "{uninstallexe}"
Name: "{userdesktop}\Skreensaver"; Filename: "{app}\skreensaver.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\skreensaver.exe"; Description: "Launch Skreensaver"; Flags: nowait postinstall skipifsilent

