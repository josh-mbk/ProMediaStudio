#define MyAppName "ProMedia Studio"
#ifndef MyAppVersion
  #define MyAppVersion "0.2.0"
#endif
#define MyAppPublisher "Josué Mumbuku Mpewa"
#define MyAppExeName "ProMediaStudio.exe"

[Setup]
AppId={{5E0B7F4C-8C2A-4B7D-9F1E-3A6D2C9B1E77}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
VersionInfoCompany={#MyAppPublisher}
VersionInfoProductName={#MyAppName}
VersionInfoVersion={#MyAppVersion}
DefaultDirName={autopf}\ProMedia Studio
DefaultGroupName=ProMedia Studio
DisableProgramGroupPage=yes
OutputDir=..\dist
OutputBaseFilename=ProMediaStudio-Setup-{#MyAppVersion}
SetupIconFile=..\src\resources\promedia.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
LicenseFile=..\LICENSE
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequiredOverridesAllowed=dialog

[Languages]
Name: "french"; MessagesFile: "compiler:Languages\French.isl"

[Tasks]
Name: "desktopicon"; Description: "Créer un raccourci sur le Bureau"; GroupDescription: "Raccourcis :"
Name: "ffmpeg"; Description: "Télécharger ffmpeg (nécessaire pour enregistrer et diffuser) - connexion Internet requise"; GroupDescription: "Composants :"

[Files]
Source: "..\dist\app\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "get-ffmpeg.ps1"; DestDir: "{tmp}"; Flags: deleteafterinstall

[Icons]
Name: "{autoprograms}\ProMedia Studio"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\ProMedia Studio"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{tmp}\get-ffmpeg.ps1"" -Dest ""{app}"""; StatusMsg: "Téléchargement de ffmpeg (patientez quelques minutes)..."; Flags: runhidden; Tasks: ffmpeg
Filename: "{app}\{#MyAppExeName}"; Description: "Lancer ProMedia Studio"; Flags: nowait postinstall skipifsilent
