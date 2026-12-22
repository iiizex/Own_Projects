# 7ABA ARENA - installation automatique (PowerShell)
# Kay-telecharger w kay-installi: w64devkit (gcc), raylib (ila nqs), + Python w VS Code (ikhtiyari).
# Lanci b:  install.bat   (dbl-click)   wla   powershell -ExecutionPolicy Bypass -File REQUIREMENTS\install.ps1
param([switch]$WithPython, [switch]$WithVSCode, [switch]$All)
$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$ProgressPreference = 'SilentlyContinue'
$here  = Split-Path -Parent $MyInvocation.MyCommand.Path
$tools = Join-Path $here 'tools'
New-Item -ItemType Directory -Force -Path $tools | Out-Null
if ($All) { $WithPython = $true; $WithVSCode = $true }
function Step($t) { Write-Host "`n==> $t" -ForegroundColor Cyan }
function Get-File($url, $out) { Write-Host "    telechargement: $url"; Invoke-WebRequest -Uri $url -OutFile $out -UseBasicParsing -Headers @{ 'User-Agent' = '7ABA-installer' } }

# 1) w64devkit (gcc) -> REQUIREMENTS\tools\w64devkit
Step '1/4  w64devkit (gcc)'
$gcc = Join-Path $tools 'w64devkit\bin\gcc.exe'
if (Test-Path $gcc) { Write-Host '    deja installe.' }
elseif (Get-Command gcc -ErrorAction SilentlyContinue) { Write-Host '    gcc deja f PATH, nskip.' }
else {
    $rel = Invoke-RestMethod -Uri 'https://api.github.com/repos/skeeto/w64devkit/releases/latest' -Headers @{ 'User-Agent' = '7ABA-installer' }
    $a = $rel.assets | Where-Object { $_.name -match '^w64devkit-x64-.*\.zip$' } | Select-Object -First 1
    if ($a) {
        $zip = Join-Path $env:TEMP $a.name; Get-File $a.browser_download_url $zip
        Expand-Archive -Path $zip -DestinationPath $tools -Force; Remove-Item $zip
    } else {
        $a = $rel.assets | Where-Object { $_.name -match '^w64devkit-x64-.*\.7z\.exe$' } | Select-Object -First 1
        if (-not $a) { throw 'ma-l9itch w64devkit f GitHub releases. Telechargih b yddk: https://github.com/skeeto/w64devkit/releases' }
        $exe = Join-Path $env:TEMP $a.name; Get-File $a.browser_download_url $exe
        & $exe "-o$tools" -y | Out-Null; Remove-Item $exe
    }
    if (-not (Test-Path $gcc)) { throw "gcc.exe ma-bnach f $gcc" }
    Write-Host '    OK.' -ForegroundColor Green
}

# 2) raylib 5.5 (deja f REQUIREMENTS\raylib; ghir ila t-msst7)
Step '2/4  raylib 5.5'
$rl = Join-Path $here 'raylib\lib\libraylib.a'
if (Test-Path $rl) { Write-Host '    deja kayna.' }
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

# 3) Python (ghir l-server online)  -> -WithPython
Step '3/4  Python 3 (ikhtiyari - l-server online)'
if (-not $WithPython) { Write-Host '    mskip (zid -WithPython ila bghiti l-server).' }
elseif (Get-Command python -ErrorAction SilentlyContinue) { Write-Host '    deja installe.' }
elseif (Get-Command winget -ErrorAction SilentlyContinue) { winget install -e --id Python.Python.3.12 --accept-package-agreements --accept-source-agreements }
else { Write-Host '    winget ma-kaynch: telechargi Python mn https://www.python.org/downloads/ (7ell "Add to PATH").' -ForegroundColor Yellow }

# 4) VS Code (ikhtiyari)  -> -WithVSCode
Step '4/4  Visual Studio Code (ikhtiyari)'
if (-not $WithVSCode) { Write-Host '    mskip (zid -WithVSCode).' }
elseif (Get-Command code -ErrorAction SilentlyContinue) { Write-Host '    deja installe.' }
elseif (Get-Command winget -ErrorAction SilentlyContinue) { winget install -e --id Microsoft.VisualStudioCode --accept-package-agreements --accept-source-agreements }
else { Write-Host '    winget ma-kaynch: https://code.visualstudio.com/' -ForegroundColor Yellow }

Write-Host "`nKOLCHI JAHZ. Daba lanci build.bat (kay-lqa gcc wa7do mn REQUIREMENTS\tools)." -ForegroundColor Green
