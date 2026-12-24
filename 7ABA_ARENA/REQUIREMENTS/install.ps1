# 7ABA ARENA - automatic setup (PowerShell)
# Downloads w64devkit (gcc), raylib (if missing), and optionally Python and VS Code.
# Run:  install.bat (double-click)  or  powershell -ExecutionPolicy Bypass -File REQUIREMENTS\install.ps1
param([switch]$WithPython, [switch]$WithVSCode, [switch]$All)
$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$ProgressPreference = 'SilentlyContinue'
$here  = Split-Path -Parent $MyInvocation.MyCommand.Path
$tools = Join-Path $here 'tools'
New-Item -ItemType Directory -Force -Path $tools | Out-Null
if ($All) { $WithPython = $true; $WithVSCode = $true }
function Step($t) { Write-Host "`n==> $t" -ForegroundColor Cyan }
function Get-File($url, $out) { Write-Host "    downloading: $url"; Invoke-WebRequest -Uri $url -OutFile $out -UseBasicParsing -Headers @{ 'User-Agent' = '7ABA-installer' } }

# 1) w64devkit (gcc) -> REQUIREMENTS\tools\w64devkit
Step '1/4  w64devkit (gcc)'
$gcc = Join-Path $tools 'w64devkit\bin\gcc.exe'
if (Test-Path $gcc) { Write-Host '    already installed.' }
elseif (Get-Command gcc -ErrorAction SilentlyContinue) { Write-Host '    gcc already on PATH, skipping.' }
else {
    $rel = Invoke-RestMethod -Uri 'https://api.github.com/repos/skeeto/w64devkit/releases/latest' -Headers @{ 'User-Agent' = '7ABA-installer' }
    $a = $rel.assets | Where-Object { $_.name -match '^w64devkit-x64-.*\.zip$' } | Select-Object -First 1
    if ($a) {
        $zip = Join-Path $env:TEMP $a.name; Get-File $a.browser_download_url $zip
        Expand-Archive -Path $zip -DestinationPath $tools -Force; Remove-Item $zip
    } else {
        $a = $rel.assets | Where-Object { $_.name -match '^w64devkit-x64-.*\.7z\.exe$' } | Select-Object -First 1
        if (-not $a) { throw 'could not find w64devkit in the GitHub releases. Download it manually: https://github.com/skeeto/w64devkit/releases' }
        $exe = Join-Path $env:TEMP $a.name; Get-File $a.browser_download_url $exe
        & $exe "-o$tools" -y | Out-Null; Remove-Item $exe
    }
    if (-not (Test-Path $gcc)) { throw "gcc.exe not found at $gcc" }
    Write-Host '    OK.' -ForegroundColor Green
}

# 2) raylib 5.5 (already in REQUIREMENTS\raylib; only downloaded if deleted)
Step '2/4  raylib 5.5'
$rl = Join-Path $here 'raylib\lib\libraylib.a'
if (Test-Path $rl) { Write-Host '    already present.' }
else {
    $url = 'https://github.com/raysan5/raylib/releases/download/5.5/raylib-5.5_win64_mingw-w64.zip'
    $zip = Join-Path $env:TEMP 'raylib55.zip'; Get-File $url $zip
    $tmp = Join-Path $env:TEMP 'raylib55'; if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
    Expand-Archive -Path $zip -DestinationPath $tmp -Force
    $root = Get-ChildItem $tmp -Directory | Select-Object -First 1
    New-Item -ItemType Directory -Force -Path (Join-Path $here 'raylib') | Out-Null
    Copy-Item (Join-Path $root.FullName 'include') (Join-Path $here 'raylib') -Recurse -Force
    Copy-Item (Join-Path $root.FullName 'lib')     (Join-Path $here 'raylib') -Recurse -Force
    Remove-Item $zip; Remove-Item -Recurse -Force $tmp
    Write-Host '    OK.' -ForegroundColor Green
}

# 3) Python (online server only)  -> -WithPython
Step '3/4  Python 3 (optional - online server)'
if (-not $WithPython) { Write-Host '    skipped (add -WithPython to install it).' }
elseif (Get-Command python -ErrorAction SilentlyContinue) { Write-Host '    already installed.' }
elseif (Get-Command winget -ErrorAction SilentlyContinue) { winget install -e --id Python.Python.3.12 --accept-package-agreements --accept-source-agreements }
else { Write-Host '    winget not found: download Python from https://www.python.org/downloads/ (tick "Add to PATH").' -ForegroundColor Yellow }

# 4) VS Code (optional)  -> -WithVSCode
Step '4/4  Visual Studio Code (optional)'
if (-not $WithVSCode) { Write-Host '    skipped (add -WithVSCode to install it).' }
elseif (Get-Command code -ErrorAction SilentlyContinue) { Write-Host '    already installed.' }
elseif (Get-Command winget -ErrorAction SilentlyContinue) { winget install -e --id Microsoft.VisualStudioCode --accept-package-agreements --accept-source-agreements }
else { Write-Host '    winget not found: https://code.visualstudio.com/' -ForegroundColor Yellow }

Write-Host "`nAll set. Build with CMake (see REQUIREMENTS\README.md)." -ForegroundColor Green
