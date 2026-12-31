; Installer of FileTools, for one user and without administrator rights. Built by packaging\package.ps1, which passes:
;   Version, Arch (x64, x86, arm64), BuildDir (holds FileTools.exe and THIRD-PARTY-NOTICES.txt), OutputDir

#define Repo "https://github.com/FranciscoFdez05/FileTools"
#define Publisher "FranciscoFdez05"

[Setup]
; Never change AppId: it is how a new version finds and replaces the previous one, whatever its architecture.
AppId={{008AB188-C88A-43FA-B235-F9ABD7191784}
AppName=FileTools
AppVersion={#Version}
AppVerName=FileTools {#Version}
AppPublisher={#Publisher}
AppPublisherURL=https://github.com/{#Publisher}
AppSupportURL={#Repo}/issues
AppUpdatesURL={#Repo}/releases/latest
AppCopyright=© {#GetDateTimeString('yyyy', '', '')} {#Publisher}
VersionInfoVersion={#Version}
VersionInfoCompany={#Publisher}
VersionInfoProductName=FileTools
VersionInfoDescription=Instalador de FileTools
VersionInfoCopyright=© {#GetDateTimeString('yyyy', '', '')} {#Publisher}
PrivilegesRequired=lowest
DefaultDirName={autopf}\FileTools
DisableProgramGroupPage=yes
DisableDirPage=auto
LicenseFile=..\LICENSE
SetupIconFile=..\res\FileTools.ico
UninstallDisplayIcon={app}\FileTools.exe
UninstallDisplayName=FileTools
MinVersion=10.0.17763
#if Arch == "x64"
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
#elif Arch == "arm64"
ArchitecturesAllowed=arm64
ArchitecturesInstallIn64BitMode=arm64
#else
ArchitecturesAllowed=x86compatible
#endif
OutputDir={#OutputDir}
OutputBaseFilename=FileTools-{#Version}-win-{#Arch}-setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#BuildDir}\FileTools.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BuildDir}\THIRD-PARTY-NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\FileTools"; Filename: "{app}\FileTools.exe"
Name: "{autodesktop}\FileTools"; Filename: "{app}\FileTools.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\FileTools.exe"; Description: "{cm:LaunchProgram,FileTools}"; Flags: nowait postinstall skipifsilent

[Code]
const
  RunKey = 'Software\Microsoft\Windows\CurrentVersion\Run';
  WM_CLOSE = $0010;

// FileTools lives in the tray and only one copy can run: ask it to quit, as its own menu does.
function CloseFileTools: Boolean;
var
  Window: HWND;
  I: Integer;
begin
  Window := FindWindowByClassName('FileTools.Main');
  if Window <> 0 then
    PostMessage(Window, WM_CLOSE, 0, 0);
  for I := 1 to 60 do
  begin
    if not CheckForMutexes('Local\FileTools.SingleInstance') then
      break;
    Sleep(250);
  end;
  Result := not CheckForMutexes('Local\FileTools.SingleInstance');
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if not CloseFileTools then
    if ActiveLanguage = 'en' then
      Result := 'FileTools is still running. Quit it from its tray icon and try again.'
    else
      Result := 'FileTools sigue abierto. Ciérralo desde su icono de la bandeja y vuelve a intentarlo.';
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Command: String;
begin
  // "Start with Windows" may point to a portable copy used before.
  if CurStep = ssPostInstall then
    if RegQueryStringValue(HKCU, RunKey, 'FileTools', Command) then
      RegWriteStringValue(HKCU, RunKey, 'FileTools', '"' + ExpandConstant('{app}\FileTools.exe') + '"');
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Command: String;
begin
  if CurUninstallStep = usUninstall then
  begin
    CloseFileTools;
    if RegQueryStringValue(HKCU, RunKey, 'FileTools', Command) then
      if Pos(Lowercase(ExpandConstant('{app}\')), Lowercase(Command)) > 0 then
        RegDeleteValue(HKCU, RunKey, 'FileTools');
  end;
end;
