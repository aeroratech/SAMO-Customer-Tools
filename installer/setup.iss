; Run deploy.ps1 first. CMake stages the version generated from Git history.
#include "..\dist\stage\version.iss"
#include "..\dist\stage\third_party\msvc-runtime\version.iss"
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
; Installed applications use the centrally maintained runtime; portable artifacts keep app-local DLLs.
Source: "..\dist\stage\*"; DestDir: "{app}"; Excludes: "vc_redist.x64.exe,msvcp140*.dll,vcruntime140*.dll,concrt140.dll,vccorlib140.dll"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\dist\stage\prerequisites\vc_redist.x64.exe"; Flags: dontcopy
[InstallDelete]
; Clear obsolete app-local CRTs so upgraded installs use the shared system runtime.
Type: files; Name: "{app}\msvcp140*.dll"
Type: files; Name: "{app}\vcruntime140*.dll"
Type: files; Name: "{app}\concrt140.dll"
Type: files; Name: "{app}\vccorlib140.dll"
Type: files; Name: "{group}\SAMO Customer Tools (Demo).lnk"
Type: files; Name: "{autodesktop}\SAMO Customer Tools (Demo).lnk"
[Icons]
Name: "{group}\SAMO Customer Tools"; Filename: "{app}\SAMOCustomerTools.exe"
Name: "{autodesktop}\SAMO Customer Tools"; Filename: "{app}\SAMOCustomerTools.exe"; WorkingDir: "{app}"
; No driver installation at setup, no uninstall driver deletion, no removal of Documents logs.

[Code]
#include "MsvcRuntime.iss"
