param(
    [Parameter(Mandatory=$true, Position=0)][string]$Script,
    [Parameter(ValueFromRemainingArguments=$true)][string[]]$ScriptArgs
)
$ErrorActionPreference = 'Stop'
$workspace = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$lock = Get-Content -LiteralPath (Join-Path $workspace 'dependencies.lock.json') -Raw | ConvertFrom-Json
$pythonRoot = Join-Path $workspace 'dependencies/python'
$pythonExe = Join-Path $pythonRoot 'python.exe'
if (-not (Test-Path -LiteralPath $pythonExe)) {
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $entry = $lock.packages.python
    $cache = Join-Path $workspace '.downloads/python'
    New-Item -ItemType Directory -Force (Split-Path $cache),$pythonRoot | Out-Null
    if (-not (Test-Path -LiteralPath $cache)) { Invoke-WebRequest -UseBasicParsing -Uri $entry.url -OutFile $cache }
    if ((Get-FileHash -LiteralPath $cache -Algorithm SHA256).Hash.ToLowerInvariant() -ne $entry.sha256) { throw 'Python SHA-256 mismatch' }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::ExtractToDirectory($cache, $pythonRoot)
    # Enable the shared script directory for sibling imports with embedded Python.
    $pth = Get-ChildItem -LiteralPath $pythonRoot -Filter 'python*._pth' | Select-Object -First 1
    Add-Content -LiteralPath $pth.FullName -Value '../../tooling/remake' -Encoding ASCII
    $entry | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $pythonRoot '.remake-package.json') -Encoding UTF8
}
$stamp = Get-Content -LiteralPath (Join-Path $pythonRoot '.remake-package.json') -Raw | ConvertFrom-Json
if ($stamp.sha256 -ne $lock.packages.python.sha256) { throw 'Installed Python differs from lock' }
# Embedded Python omits the executed script directory by default. Restore it
# for sibling imports in game tests and SDK tools, including optimized Python.
$pth = Get-ChildItem -LiteralPath $pythonRoot -Filter 'python*._pth' | Select-Object -First 1
$pthText = Get-Content -LiteralPath $pth.FullName -Raw
if ($pthText -notmatch '(?m)^import site\s*$') { Add-Content -LiteralPath $pth.FullName -Value 'import site' -Encoding ASCII }
Set-Content -LiteralPath (Join-Path $pythonRoot 'sitecustomize.py') -Encoding ASCII -Value 'import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(sys.argv[0])) if sys.argv[0] and not sys.argv[0].startswith("-") else os.getcwd())'
& $pythonExe (Join-Path $PSScriptRoot ($Script + '.py')) @ScriptArgs
exit $LASTEXITCODE
