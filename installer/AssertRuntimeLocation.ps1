param(
    [Parameter(Mandatory = $true)][int]$ProcessId,
    [Parameter(Mandatory = $true)][string]$RuntimeDirectory,
    [Parameter(Mandatory = $true)][string]$ReportPath
)
$ErrorActionPreference = 'Stop'
$expected = (Get-Item -LiteralPath $RuntimeDirectory).FullName
$timer = [Diagnostics.Stopwatch]::StartNew()
while ($timer.ElapsedMilliseconds -lt 5000) {
    $applicationProcess = [Diagnostics.Process]::GetProcessById($ProcessId)
    try {
        $modules = @($applicationProcess.Modules | Where-Object {
            $_.ModuleName -match '^(msvcp140.*|vcruntime140.*|concrt140|vccorlib140)\.dll$'
        })
        if (@($modules | Where-Object { $_.ModuleName -ieq 'msvcp140.dll' }).Count -gt 0 -and
            @($modules | Where-Object { $_.ModuleName -ieq 'vcruntime140.dll' }).Count -gt 0) {
            foreach ($module in $modules) {
                if ([IO.Path]::GetDirectoryName($module.FileName) -ine $expected) {
                    throw "MSVC runtime resolved outside its deployment directory: $($module.FileName), expected $expected"
                }
            }
            $modules | Select-Object ModuleName, FileName | ConvertTo-Json |
                Set-Content -LiteralPath $ReportPath -Encoding utf8
            Write-Host "Loaded MSVC runtime verified in $expected"
            return
        }
    } catch [ComponentModel.Win32Exception], [InvalidOperationException] {
        # The loader can transiently prevent module enumeration during process startup.
    } finally {
        $applicationProcess.Dispose()
    }
    Start-Sleep -Milliseconds 100
}
throw 'The application did not load the required MSVC runtime modules in time'
