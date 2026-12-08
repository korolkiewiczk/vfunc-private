[CmdletBinding(SupportsShouldProcess = $true)]
param(
    [Parameter(Mandatory=$true)][string]$Project,
    [ValidateSet('Build','Dist','All','Cache','Qa')][string]$Scope = 'Build'
)
$ErrorActionPreference = 'Stop'
$projectRoot = [IO.Path]::GetFullPath($Project).TrimEnd('\', '/')
foreach ($required in 'project.json', 'CMakeLists.txt', 'src') {
    if (-not (Test-Path -LiteralPath (Join-Path $projectRoot $required))) {
        throw "Cannot identify remake project: $projectRoot (missing $required)"
    }
}

function Assert-SafeTree([string]$Path) {
    $full = [IO.Path]::GetFullPath($Path)
    if (-not $full.StartsWith($projectRoot + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
        throw "Cleanup target outside project: $full"
    }
    $ancestor = $full
    while ($ancestor -and $ancestor -ne (Split-Path $projectRoot -Parent)) {
        if (Test-Path -LiteralPath $ancestor) {
            if ((Get-Item -LiteralPath $ancestor -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {
                throw "Cleanup refuses link/junction: $ancestor"
            }
        }
        $ancestor = Split-Path $ancestor -Parent
    }
    if (Test-Path -LiteralPath $full) { Assert-NoLinks (Get-Item -LiteralPath $full -Force) }
}

function Assert-NoLinks($Item) {
    if ($Item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw "Cleanup refuses link/junction: $($Item.FullName)"
    }
    if ($Item.PSIsContainer) {
        foreach ($child in Get-ChildItem -LiteralPath $Item.FullName -Force) { Assert-NoLinks $child }
    }
}

$relative = switch ($Scope) {
    'Build' { 'build' }
    'Dist' { 'dist' }
    'All' { 'build'; 'dist' }
    'Cache' { 'build/emscripten-cache' }
    'Qa' { 'build/qa'; 'build/verification'; 'build/web-validation' }
}
$targets = @($relative | ForEach-Object { [IO.Path]::GetFullPath((Join-Path $projectRoot $_)) })
# Check every target before removing anything. Recursive enumeration refuses
# junctions before traversing their contents; shared dependencies are never targets.
foreach ($target in $targets) { Assert-SafeTree $target }
foreach ($target in $targets) {
    if (Test-Path -LiteralPath $target) {
        if ($PSCmdlet.ShouldProcess($target, 'Remove generated files')) {
            Assert-SafeTree $target
            Remove-Item -LiteralPath $target -Recurse -Force
            Write-Output "Removed: $target"
        }
    } else { Write-Output "Nothing to clean: $target" }
}
