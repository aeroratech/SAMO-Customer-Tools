// The offline Microsoft installer is embedded by setup.iss; never download prerequisites on the customer's machine.
var
  MsvcRuntimeNeedsRestart: Boolean;

function HasCompatibleMsvcRuntimeVersion(RootKey: Integer): Boolean;
var
  Installed, Major, Minor, Build, Revision: Cardinal;
  Key: String;
begin
  Result := False;
  Key := 'SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64';
  if not RegQueryDWordValue(RootKey, Key, 'Installed', Installed) then Exit;
  if Installed <> 1 then Exit;
  if not RegQueryDWordValue(RootKey, Key, 'Major', Major) then Exit;
  if not RegQueryDWordValue(RootKey, Key, 'Minor', Minor) then Exit;
  if not RegQueryDWordValue(RootKey, Key, 'Bld', Build) then Exit;
  if not RegQueryDWordValue(RootKey, Key, 'Rbld', Revision) then Exit;
  Result := (Major > {#MSVC_RUNTIME_MAJOR}) or
    ((Major = {#MSVC_RUNTIME_MAJOR}) and (Minor > {#MSVC_RUNTIME_MINOR})) or
    ((Major = {#MSVC_RUNTIME_MAJOR}) and (Minor = {#MSVC_RUNTIME_MINOR}) and (Build > {#MSVC_RUNTIME_BUILD})) or
    ((Major = {#MSVC_RUNTIME_MAJOR}) and (Minor = {#MSVC_RUNTIME_MINOR}) and
      (Build = {#MSVC_RUNTIME_BUILD}) and (Revision >= {#MSVC_RUNTIME_REVISION}));
end;

function HasCompatibleMsvcRuntime: Boolean;
begin
  { The x64 architecture key can be registered in either Windows registry view. }
  Result := (HasCompatibleMsvcRuntimeVersion(HKLM32) or HasCompatibleMsvcRuntimeVersion(HKLM64)) and
    FileExists(ExpandConstant('{sys}\msvcp140.dll')) and
    FileExists(ExpandConstant('{sys}\vcruntime140.dll')) and
    FileExists(ExpandConstant('{sys}\vcruntime140_1.dll'));
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  ExitCode: Integer;
  Installer: String;
begin
  Result := '';
  Log('Required Microsoft Visual C++ x64 runtime: {#MSVC_RUNTIME_VERSION}');
  if HasCompatibleMsvcRuntime then begin
    Log('Compatible Microsoft Visual C++ x64 runtime is already installed; skipping prerequisite.');
    Exit;
  end;
  Log('Microsoft Visual C++ x64 runtime is missing, damaged or outdated; installing bundled prerequisite.');
  ExtractTemporaryFile('vc_redist.x64.exe');
  Installer := ExpandConstant('{tmp}\vc_redist.x64.exe');
  if not Exec(Installer, '/install /quiet /norestart', '', SW_HIDE, ewWaitUntilTerminated, ExitCode) then begin
    Result := 'Setup could not start the bundled Microsoft Visual C++ runtime installer.';
    Exit;
  end;
  Log(Format('Microsoft Visual C++ runtime installer exit code: %d', [ExitCode]));
  if ExitCode = 3010 then MsvcRuntimeNeedsRestart := True;
  if (ExitCode <> 0) and (ExitCode <> 3010) and (ExitCode <> 1638) then begin
    Result := Format('Microsoft Visual C++ runtime installation failed (code %d).', [ExitCode]);
    Exit;
  end;
  if not HasCompatibleMsvcRuntime then begin
    NeedsRestart := MsvcRuntimeNeedsRestart;
    Result := 'The Microsoft Visual C++ x64 runtime is still unavailable. Restart Windows and run Setup again.';
  end;
end;

function NeedRestart: Boolean;
begin
  Result := MsvcRuntimeNeedsRestart;
end;
