param(
    [string]$BuildDir = "$PSScriptRoot/../build/windows-release",
    [string]$QtRoot = $env:QT_ROOT,
    [switch]$Production
)
$ErrorActionPreference = "Stop"
$SourceDir = (Resolve-Path "$PSScriptRoot/..").Path
$Stage = "$SourceDir/dist/stage"
# Only remove the known generated staging directory; customer logs are never here.
if (Test-Path $Stage) { Remove-Item -LiteralPath $Stage -Recurse -Force }
cmake --install $BuildDir --prefix $Stage
if ($LASTEXITCODE -ne 0) { throw "CMake install failed" }
& "$QtRoot/bin/windeployqt.exe" --release --no-compiler-runtime --qmldir "$SourceDir/qml" "$Stage/SAMOCustomerTools.exe"
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }
# vcpkg app-local deployment normally copies these alongside the build executable.
Get-ChildItem "$BuildDir/*.dll" | Copy-Item -Destination $Stage
& "$PSScriptRoot/DeployMsvcRuntime.ps1" -Destination $Stage
cmake "-DRUNTIME_DIR=$Stage" -P "$SourceDir/cmake/VerifyMsvcRuntime.cmake"
if ($LASTEXITCODE -ne 0) { throw "MSVC runtime deployment is incomplete" }
Copy-Item "$SourceDir/third_party/*" "$Stage/third_party" -Recurse -Force
cmake "-DADB_DIR=$Stage/tools/adb" "-DMANIFEST_FILE=$Stage/third_party/adb/manifest.json" -P "$SourceDir/cmake/VerifyAdbBundle.cmake"
if ($LASTEXITCODE -ne 0) { throw "Bundled ADB dependencies failed integrity validation" }
if ($Production) {
    $devices = Get-Content "$Stage/config/devices.json" -Raw | ConvertFrom-Json
    $logs = Get-Content "$Stage/config/logs.json" -Raw | ConvertFrom-Json
    $support = Get-Content "$Stage/config/support.json" -Raw | ConvertFrom-Json
    if (!$devices.productionConfirmed -or !$devices.driver.approved -or !$logs.approved -or !$support.recipient) { throw "Production configuration is not approved" }
    foreach ($file in @("tools/adb/adb.exe", "tools/adb/AdbWinApi.dll", "tools/adb/AdbWinUsbApi.dll", $devices.driver.inf, $devices.driver.catalog, "third_party/RELEASE-DEPENDENCIES.json")) {
        if (!(Test-Path "$Stage/$file")) { throw "Missing release artifact: $file" }
    }
    foreach ($pair in @(@($devices.driver.inf, $devices.driver.sha256), @($devices.driver.catalog, $devices.driver.catalogSha256))) {
        if ((Get-FileHash "$Stage/$($pair[0])" -Algorithm SHA256).Hash -ne $pair[1]) { throw "Driver hash mismatch" }
    }
    if ((Get-AuthenticodeSignature "$Stage/$($devices.driver.catalog)").Status -ne "Valid") { throw "Driver catalog signature invalid" }
    if ((Get-AuthenticodeSignature "$Stage/SAMOCustomerTools.exe").Status -ne "Valid") { throw "Sign the application through release infrastructure before production deployment" }
    Set-Content "$Stage/RELEASE-APPROVED.txt" "Production staging checks passed; see Windows qualification report."
} else {
    Set-Content "$Stage/DEVELOPMENT-ONLY.txt" "Development package. Launch SAMOCustomerTools.exe for real USB detection; --demo is optional. Not production qualified."
}
Write-Host "Staged files: $Stage"
