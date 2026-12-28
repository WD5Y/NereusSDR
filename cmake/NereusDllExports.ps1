# Generate a complete MSVC module-definition (.def) file for a DLL.
#
# CMake 4.4's `cmake -E __create_def` scan can omit Qt meta-objects and other
# constant data that share a COMDAT section with another exported symbol.  A
# Windows test build then fails to link any test that uses qobject_cast,
# findChild or a class's staticMetaObject.  This script walks the same object
# files and exports every externally defined function and data symbol, while
# skipping compiler-private symbols CMake also leaves out.
#
# Called from CMakeLists.txt (MSVC + NEREUS_AUTO_EXPORT) as a PRE_LINK step.
param(
    [Parameter(Mandatory = $true)][string]$OutFile,
    [Parameter(Mandatory = $true)][string]$ObjectsFile,
    [string]$Linker = "",
    [string[]]$ExtraObjectDirs = @()
)

$ErrorActionPreference = 'Stop'

function Find-Dumpbin([string]$linkerPath) {
    if ($linkerPath) {
        $candidate = Join-Path (Split-Path -Parent $linkerPath) 'dumpbin.exe'
        if (Test-Path -LiteralPath $candidate) { return $candidate }
    }
    $onPath = Get-Command dumpbin.exe -ErrorAction SilentlyContinue
    if ($onPath) { return $onPath.Source }
    $vsRoot = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC'
    if (Test-Path -LiteralPath $vsRoot) {
        $found = Get-ChildItem -LiteralPath $vsRoot -Recurse -Filter dumpbin.exe -ErrorAction SilentlyContinue |
            Where-Object { $_.FullName -match 'Hostx64\\x64' } |
            Sort-Object FullName -Descending |
            Select-Object -First 1
        if ($found) { return $found.FullName }
    }
    throw "dumpbin.exe was not found next to the linker ('$linkerPath') or on PATH."
}

$dumpbin = Find-Dumpbin $Linker
$objectPaths = [System.Collections.Generic.List[string]]::new()
$seenObjects = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)

foreach ($raw in [System.IO.File]::ReadAllLines($ObjectsFile)) {
    foreach ($part in ($raw -split '[;\r\n]+')) {
        $obj = $part.Trim().Trim('"').Trim()
        if (-not $obj) { continue }
        $obj = $obj -replace '/', '\'
        if ($seenObjects.Add($obj)) { $objectPaths.Add($obj) }
    }
}
foreach ($dir in $ExtraObjectDirs) {
    if (-not $dir -or -not (Test-Path -LiteralPath $dir)) { continue }
    foreach ($file in (Get-ChildItem -LiteralPath $dir -Filter '*.obj' -File -ErrorAction SilentlyContinue)) {
        $obj = $file.FullName
        if ($seenObjects.Add($obj)) { $objectPaths.Add($obj) }
    }
}

$seenSymbols = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::Ordinal)
$lines = [System.Collections.Generic.List[string]]::new()
$lines.Add('EXPORTS')

foreach ($obj in $objectPaths) {
    if (-not (Test-Path -LiteralPath $obj)) { continue }
    $output = & $dumpbin /symbols $obj 2>$null
    foreach ($line in $output) {
        if ($line -notmatch '^\s*[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+(\S+)\s+notype\s+(\(\s*\)\s+)?External\s+\|\s+(\S+)') { continue }
        $section = $Matches[1]
        $isFunction = [bool]$Matches[2]
        $name = $Matches[3]
        if ($section -match '^(UNDEF|ABS|AUX)') { continue }
        if (-not $name -or $name.StartsWith('.')) { continue }
        if ($name -match '^\?\?_[CEGS8]') { continue }
        if (-not $seenSymbols.Add($name)) { continue }
        if ($isFunction) { $lines.Add("`t$name") }
        else { $lines.Add("`t$name`t DATA") }
    }
}

$directory = Split-Path -Parent $OutFile
if ($directory -and -not (Test-Path -LiteralPath $directory)) {
    New-Item -ItemType Directory -Path $directory -Force | Out-Null
}
[System.IO.File]::WriteAllLines($OutFile, $lines)
