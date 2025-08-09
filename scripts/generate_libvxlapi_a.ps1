param(
    [string]$QtMinGw64 = "C:\Qt\6.9.1\mingw_64",
    [string]$VectorBin = "C:\Users\Public\Documents\Vector\XL Driver Library 25.20.14.0\bin",
    [string]$OutDir = "$PSScriptRoot\..\libs"
)

$ErrorActionPreference = 'Stop'

function Resolve-Tool([string]$toolName, [string]$qtPath) {
    $candidates = @()
    if ($qtPath -and (Test-Path $qtPath)) {
        $qtBin = Join-Path $qtPath 'bin'
        $candidates += (Join-Path $qtBin "$toolName.exe")
    }
    $candidates += @(
        "C:\msys64\mingw64\bin\$toolName.exe",
        "C:\msys64\usr\bin\$toolName.exe"
    )
    foreach ($c in $candidates) { if (Test-Path $c) { return $c } }
    $found = (Get-Command $toolName -ErrorAction SilentlyContinue)
    if ($found) { return $found.Path }
    return $null
}

function Fail($msg) { Write-Error $msg; exit 1 }

# Pick the 64-bit DLL if available
$dllPath = Join-Path $VectorBin 'vxlapi64.dll'
if (!(Test-Path $dllPath)) {
    $dllPath = Join-Path $VectorBin 'vxlapi.dll'
}
if (!(Test-Path $dllPath)) { Fail "Could not find vxlapi64.dll or vxlapi.dll in '$VectorBin'" }

$gendef = Resolve-Tool 'gendef' $QtMinGw64
$dlltool = Resolve-Tool 'dlltool' $QtMinGw64
if (-not $dlltool) { Fail "dlltool not found. Ensure MinGW (from Qt or MSYS2) is installed and on PATH." }
if (-not $gendef)  { Fail "gendef not found. Install MSYS2 'mingw-w64-x86_64-tools' or put gendef.exe on PATH." }

# Working directory
$tempRoot = Join-Path $PSScriptRoot '..\build\tools\vector_gen'
if (!(Test-Path $tempRoot)) { New-Item -ItemType Directory -Path $tempRoot | Out-Null }
$tempResolved = Resolve-Path $tempRoot
Push-Location $tempResolved

try {
    $dllName = Split-Path $dllPath -Leaf
    Write-Host "Generating DEF from $dllName ..."
    & $gendef $dllPath | Out-Null

    $defName = [System.IO.Path]::ChangeExtension($dllName, '.def')
    $defPath = Join-Path (Get-Location) $defName
    if (!(Test-Path $defPath)) { Fail "gendef did not produce DEF file: $defPath" }

    if (!(Test-Path $OutDir)) { New-Item -ItemType Directory -Path $OutDir | Out-Null }
    $outLib = Join-Path $OutDir 'libvxlapi.a'

    Write-Host "Creating MinGW import library: $(Split-Path $outLib -Leaf) ..."
    & $dlltool -d $defPath -l $outLib -D $dllName

    if (!(Test-Path $outLib)) { Fail "Failed to create $outLib" }

    Write-Host "Success: $outLib generated."
}
finally {
    Pop-Location
}
