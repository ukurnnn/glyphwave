; Inno Setup script for glyphwave.
; Built by CI:  iscc /DAppVersion=1.0.0 /DSrcDir=..\..\dist\glyphwave /DOutDir=..\..\out packaging\windows\glyphwave.iss

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SrcDir
  #define SrcDir "..\..\dist\glyphwave"
#endif
#ifndef OutDir
  #define OutDir "..\..\out"
#endif

[Setup]
AppId={{6F1C2A3E-6B1D-4E7A-9C55-2B8C0F6A9D11}
AppName=glyphwave
AppVersion={#AppVersion}
AppVerName=glyphwave {#AppVersion}
AppPublisher=ukurnnn
AppPublisherURL=https://github.com/ukurnnn/glyphwave
AppSupportURL=https://github.com/ukurnnn/glyphwave/issues
DefaultDirName={autopf}\glyphwave
DefaultGroupName=glyphwave
DisableProgramGroupPage=yes
; per-user install without admin rights by default; user can choose "all users"
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
LicenseFile={#SrcDir}\LICENSE.txt
SetupIconFile=glyphwave.ico
UninstallDisplayIcon={app}\glyphwave.exe
OutputDir={#OutDir}
OutputBaseFilename=glyphwave-setup-x64
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#SrcDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\glyphwave"; Filename: "{app}\glyphwave.exe"
Name: "{autodesktop}\glyphwave"; Filename: "{app}\glyphwave.exe"; Tasks: desktopicon

[Registry]
; "Open with → glyphwave" for video files
Root: HKA; Subkey: "Software\Classes\Applications\glyphwave.exe\shell\open\command"; ValueType: string; ValueData: """{app}\glyphwave.exe"" ""%1"""; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\Applications\glyphwave.exe\SupportedTypes"; ValueType: string; ValueName: ".mp4"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\glyphwave.exe\SupportedTypes"; ValueType: string; ValueName: ".mkv"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\glyphwave.exe\SupportedTypes"; ValueType: string; ValueName: ".webm"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\glyphwave.exe\SupportedTypes"; ValueType: string; ValueName: ".mov"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\Applications\glyphwave.exe\SupportedTypes"; ValueType: string; ValueName: ".avi"; ValueData: ""
Root: HKA; Subkey: "Software\Classes\.mp4\OpenWithList\glyphwave.exe"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\.mkv\OpenWithList\glyphwave.exe"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\.webm\OpenWithList\glyphwave.exe"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\.mov\OpenWithList\glyphwave.exe"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\.avi\OpenWithList\glyphwave.exe"; Flags: uninsdeletekey

[Run]
Filename: "{app}\glyphwave.exe"; Description: "{cm:LaunchProgram,glyphwave}"; Flags: nowait postinstall skipifsilent
