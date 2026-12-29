[Setup]
#ifdef Smoke
AppId=ORTHO-Local-Smoke-1516690695
OutputBaseFilename=Smoke
#else
AppId={{54225DB9-8C2D-4525-849C-38DDA680BC72}
OutputBaseFilename=ORTHO-Beta-Setup-x64
#endif
AppName=ORTHO
AppVersion=Beta
AppVerName=ORTHO Beta
AppPublisher=iamthearchitekt
AppPublisherURL=https://github.com/iamthearchitekt/ortho
VersionInfoDescription=ORTHO Beta Setup
DefaultDirName={localappdata}\Programs\ORTHO
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
DisableWelcomePage=no
DisableDirPage=no
DisableProgramGroupPage=yes
WizardStyle=modern dark
WizardImageFile=panel.bmp
WizardSmallImageFile=mark.png
WizardImageStretch=yes
SetupIconFile=..\Source\ORTHO.ico
UninstallDisplayIcon={app}\ORTHO.exe
OutputDir=..\dist
Compression=lzma2
SolidCompression=yes
CloseApplications=no
RestartApplications=no
SetupLogging=yes

[Messages]
WelcomeLabel1=Welcome to ORTHO Beta
WelcomeLabel2=Develop photographs locally with twelve film and colour profiles.%n%nChoose where to install ORTHO and which shortcuts to create. Save any edits and close ORTHO before updating.
FinishedHeadingLabel=ORTHO is ready
FinishedLabel=Open a photograph or drop it onto the window. Choose a profile at the top right, then export at full resolution.
SelectTasksLabel2=Choose how you want to open ORTHO.

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop shortcut"; GroupDescription: "Shortcuts"
Name: "startmenu"; Description: "Create a &Start menu shortcut"; GroupDescription: "Shortcuts"

[Files]
Source: "..\Source\ORTHO.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\Source\ORTHO.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LOOKS.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\CALIBRATION.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
#ifdef Smoke
Name: "{app}\TestDesktop\ORTHO"; Filename: "{app}\ORTHO.exe"; WorkingDir: "{app}"; IconFilename: "{app}\ORTHO.ico"; Tasks: desktopicon
Name: "{app}\TestStart\ORTHO"; Filename: "{app}\ORTHO.exe"; WorkingDir: "{app}"; IconFilename: "{app}\ORTHO.ico"; Tasks: startmenu
#else
Name: "{userdesktop}\ORTHO"; Filename: "{app}\ORTHO.exe"; WorkingDir: "{app}"; IconFilename: "{app}\ORTHO.ico"; Tasks: desktopicon
Name: "{userprograms}\ORTHO"; Filename: "{app}\ORTHO.exe"; WorkingDir: "{app}"; IconFilename: "{app}\ORTHO.ico"; Tasks: startmenu
#endif

[Run]
Filename: "{app}\ORTHO.exe"; Description: "Launch ORTHO"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent

