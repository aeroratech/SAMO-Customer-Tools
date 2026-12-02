; Run deploy.ps1 first. CMake stages the version generated from Git history.
#include "..\dist\stage\version.iss"
#ifdef Production
  #if !FileExists("..\dist\stage\RELEASE-APPROVED.txt")
    #error Production staging approval marker is missing
  #endif
#endif
[Setup]
AppId={{B6282444-7CF1-49C2-A3AE-28B96077F51A}
; Keep the installed product identity independent of the package build flavor.
AppName=SAMO Customer Tools
AppVersion={#SamoVersion}
VersionInfoVersion={#SamoVersion}.0
DefaultDirName={autopf}\SAMO Customer Tools
DefaultGroupName=SAMO Customer Tools
OutputDir=..\dist
OutputBaseFilename=SAMO_Customer_Tools_v{#SamoVersion}
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
SetupIconFile=..\resources\icons\samo-customer-tools.ico
UninstallDisplayIcon={app}\SAMOCustomerTools.exe
[Files]
Source: "..\dist\stage\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
[Icons]
#ifdef Production
Name: "{group}\SAMO Customer Tools"; Filename: "{app}\SAMOCustomerTools.exe"
Name: "{autodesktop}\SAMO Customer Tools"; Filename: "{app}\SAMOCustomerTools.exe"; WorkingDir: "{app}"
#else
Name: "{group}\SAMO Customer Tools (Demo)"; Filename: "{app}\SAMOCustomerTools.exe"; Parameters: "--demo"
Name: "{autodesktop}\SAMO Customer Tools (Demo)"; Filename: "{app}\SAMOCustomerTools.exe"; Parameters: "--demo"; WorkingDir: "{app}"
#endif
; No driver installation at setup, no uninstall driver deletion, no removal of Documents logs.
