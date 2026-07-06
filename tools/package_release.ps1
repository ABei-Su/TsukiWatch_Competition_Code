param(
    [string]$SourceDir = "..",
    [string]$OutDir = "..\..\release_packages"
)

$ErrorActionPreference = "Stop"
$root = Resolve-Path (Join-Path $PSScriptRoot $SourceDir)
$out = Join-Path $PSScriptRoot $OutDir
New-Item -ItemType Directory -Force -Path $out | Out-Null
$stamp = Get-Date -Format "yyyyMMdd_HHmmss"
$base = Join-Path $out "TsukiWatch_Competition_Code_$stamp"

$rarExe = @(
    "$env:ProgramFiles\WinRAR\Rar.exe",
    "${env:ProgramFiles(x86)}\WinRAR\Rar.exe"
) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1

$sevenZip = @(
    "$env:ProgramFiles\7-Zip\7z.exe",
    "${env:ProgramFiles(x86)}\7-Zip\7z.exe"
) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1

if ($rarExe) {
    $archive = "$base.rar"
    & $rarExe a -r -ep1 $archive (Join-Path $root "*") | Out-Null
    Write-Host $archive
    exit 0
}

if ($sevenZip) {
    $archive = "$base.rar"
    & $sevenZip a -trar $archive (Join-Path $root "*") | Out-Null
    Write-Host $archive
    exit 0
}

$archive = "$base.zip"
if (Test-Path $archive) { Remove-Item -LiteralPath $archive -Force }
Compress-Archive -Path (Join-Path $root "*") -DestinationPath $archive
Write-Host $archive
Write-Warning "WinRAR/7-Zip not found; generated ZIP instead of RAR."

