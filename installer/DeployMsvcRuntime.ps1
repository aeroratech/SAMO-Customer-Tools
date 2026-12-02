param(
    [Parameter(Mandatory = $true)][string]$Destination,
    [string]$RedistRoot = $env:VCToolsRedistDir
)
$ErrorActionPreference = 'Stop'
$roots = @()
if ($RedistRoot) { $roots += $RedistRoot }
if ($env:VCINSTALLDIR) {
    $base = Join-Path $env:VCINSTALLDIR 'Redist/MSVC'
    $roots += @(Get-ChildItem -LiteralPath $base -Directory -ErrorAction SilentlyContinue |
        Sort-Object { try { [version]$_.Name } catch { [version]'0.0' } } -Descending |
        ForEach-Object { $_.FullName })
}
$crt = $null
foreach ($root in $roots) {
    $crt = Get-ChildItem -Path (Join-Path $root 'x64/Microsoft.VC*.CRT') -Directory -ErrorAction SilentlyContinue |
        Where-Object { Test-Path (Join-Path $_.FullName 'msvcp140.dll') } | Select-Object -First 1
    if ($crt) { break }
}
if (!$crt) { throw 'MSVC x64 redistributable CRT directory is missing. Run deployment from an MSVC x64 developer shell.' }
$redistributables = @()
foreach ($root in $roots) {
    $candidate = Join-Path $root 'vc_redist.x64.exe'
    if (Test-Path -LiteralPath $candidate) { $redistributables += Get-Item -LiteralPath $candidate }
}
$redistributable = $redistributables | Sort-Object {
    $info = $_.VersionInfo
    [version]::new($info.FileMajorPart, $info.FileMinorPart, $info.FileBuildPart, $info.FilePrivatePart)
} -Descending | Select-Object -First 1
if (!$redistributable) { throw 'The official offline vc_redist.x64.exe is missing from the Visual Studio Redist directory.' }
$signature = Get-AuthenticodeSignature -LiteralPath $redistributable.FullName
if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'Microsoft Corporation') {
    throw 'The Visual C++ Redistributable must have a valid Microsoft signature'
}
$version = $redistributable.VersionInfo
$versionText = '{0}.{1}.{2}.{3}' -f $version.FileMajorPart, $version.FileMinorPart, $version.FileBuildPart, $version.FilePrivatePart
New-Item -ItemType Directory -Force -Path $Destination | Out-Null
$records = @()
$runtimeFiles = @(Get-ChildItem -LiteralPath $crt.FullName -Filter '*.dll' -File)
foreach ($file in $runtimeFiles) {
    Copy-Item -LiteralPath $file.FullName -Destination $Destination -Force
    $records += [ordered]@{ name = $file.Name; sha256 = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant() }
}
$metadata = Join-Path $Destination 'third_party/msvc-runtime'
$prerequisites = Join-Path $Destination 'prerequisites'
New-Item -ItemType Directory -Force -Path $metadata, $prerequisites | Out-Null
Copy-Item -LiteralPath $redistributable.FullName -Destination (Join-Path $prerequisites 'vc_redist.x64.exe') -Force
[ordered]@{
    component = 'Microsoft Visual C++ x64 Redistributable'
    source = "Visual Studio VC/Redist/MSVC/$($crt.Parent.Parent.Name)/x64/$($crt.Name)"
    files = $records
    redistributable = [ordered]@{
        file = 'prerequisites/vc_redist.x64.exe'; version = $versionText
        sha256 = (Get-FileHash -LiteralPath $redistributable.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
        publisher = $signature.SignerCertificate.Subject
    }
} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $metadata 'manifest.json') -Encoding utf8
@"
#define MSVC_RUNTIME_MAJOR $($version.FileMajorPart)
#define MSVC_RUNTIME_MINOR $($version.FileMinorPart)
#define MSVC_RUNTIME_BUILD $($version.FileBuildPart)
#define MSVC_RUNTIME_REVISION $($version.FilePrivatePart)
#define MSVC_RUNTIME_VERSION "$versionText"
"@ | Set-Content -LiteralPath (Join-Path $metadata 'version.iss') -Encoding ascii
Write-Host "Deployed app-local x64 CRT and signed offline Visual C++ Redistributable $versionText"
