<#
.SYNOPSIS
    Comprueba si el equipo dispone de todas las herramientas necesarias para desarrollar y compilar Caronte.

.DESCRIPTION
    Verifica Git, compilador C++20 (MinGW g++ o MSVC), CMake, Ninja, Qt 6 (Core, Quick/QML, SVG, Charts)
    y SQLite 3. Si falta alguna dependencia, ofrece lanzar automaticamente scripts/install-dev-deps.ps1.

.PARAMETER AutoInstall
    Si falta alguna dependencia, ejecuta automaticamente install-dev-deps.ps1 sin pedir confirmacion.

.PARAMETER CheckOnly
    Solo comprueba e informa (no pregunta ni instala). Devuelve codigo de salida 0 si todo esta listo o 1 si falta algo.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\scripts\check-dev-env.ps1
    powershell -ExecutionPolicy Bypass -File .\scripts\check-dev-env.ps1 -CheckOnly
    powershell -ExecutionPolicy Bypass -File .\scripts\check-dev-env.ps1 -AutoInstall
#>
[CmdletBinding()]
param(
    [switch]$AutoInstall,
    [switch]$CheckOnly
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

# Anadir temporalmente C:\msys64\ucrt64\bin a la sesion si existe, para detectarlo aunque no se haya reiniciado la terminal
$msysUcrtBin = 'C:\msys64\ucrt64\bin'
if ((Test-Path $msysUcrtBin) -and ($env:PATH -notlike "*$msysUcrtBin*")) {
    $env:PATH = "$msysUcrtBin;$env:PATH"
}

function Find-Tool {
    param([string[]]$Names)
    foreach ($name in $Names) {
        $cmd = Get-Command $name -ErrorAction SilentlyContinue
        if ($cmd) {
            return $cmd.Source
        }
    }
    return ''
}

function Test-Qt6Module {
    param(
        [string]$ModuleName,
        [AllowEmptyString()][string]$QtPrefix
    )
    if ($QtPrefix) {
        $cmakeConfig = Join-Path $QtPrefix "lib\cmake\$ModuleName\${ModuleName}Config.cmake"
        if (Test-Path $cmakeConfig) { return $true }
    }
    $msysConfig = "C:\msys64\ucrt64\lib\cmake\$ModuleName\${ModuleName}Config.cmake"
    return (Test-Path $msysConfig)
}

function Get-QtPrefix {
    $qtpaths = Find-Tool @('qtpaths6', 'qtpaths')
    if ($qtpaths) {
        try {
            $firstLine = & $qtpaths --query QT_INSTALL_PREFIX 2>$null | Select-Object -First 1
            if ($firstLine) {
                $prefix = $firstLine.Trim()
                if ($prefix -and (Test-Path $prefix)) { return $prefix }
            }
        } catch {}
    }
    if (Test-Path 'C:\msys64\ucrt64\lib\cmake\Qt6\Qt6Config.cmake') {
        return 'C:\msys64\ucrt64'
    }
    return ''
}

function Test-Sqlite3Dev {
    $headerMsys = 'C:\msys64\ucrt64\include\sqlite3.h'
    if (Test-Path $headerMsys) { return $headerMsys }

    $pkgConfig = Find-Tool @('pkg-config')
    if ($pkgConfig) {
        & $pkgConfig --exists sqlite3 2>$null
        if ($LASTEXITCODE -eq 0) {
            return 'pkg-config (sqlite3)'
        }
    }
    return ''
}

$qtPrefix = Get-QtPrefix
$checks = New-Object System.Collections.Generic.List[object]

function Add-Check {
    param(
        [string]$Name,
        [bool]$Ok,
        [AllowEmptyString()][AllowNull()][string]$Detail,
        [string]$Requirement
    )
    $shownDetail = if ($Ok -and $Detail) { $Detail } else { 'No detectado' }
    $checks.Add([PSCustomObject]@{
        Dependencia = $Name
        Estado      = if ($Ok) { 'OK' } else { 'FALTA' }
        Detalle     = $shownDetail
        Requisito   = $Requirement
        IsOk        = $Ok
    })
}

# 1. Git
$gitPath = Find-Tool @('git')
Add-Check -Name 'Git' -Ok ([bool]$gitPath) -Detail $gitPath -Requirement 'Control de versiones'

# 2. Compilador C++20
$cxxPath = Find-Tool @('g++', 'clang++', 'cl')
Add-Check -Name 'Compilador C++20' -Ok ([bool]$cxxPath) -Detail $cxxPath -Requirement 'RNF-08'

# 3. CMake
$cmakePath = Find-Tool @('cmake')
Add-Check -Name 'CMake' -Ok ([bool]$cmakePath) -Detail $cmakePath -Requirement 'RNF-08'

# 4. Ninja
$ninjaPath = Find-Tool @('ninja')
Add-Check -Name 'Ninja' -Ok ([bool]$ninjaPath) -Detail $ninjaPath -Requirement 'RNF-08'

# 5. Qt 6 Base + QML + SVG + Charts
$hasQtCore   = Test-Qt6Module -ModuleName 'Qt6Core'   -QtPrefix $qtPrefix
$hasQtQuick  = Test-Qt6Module -ModuleName 'Qt6Quick'  -QtPrefix $qtPrefix
$hasQtSvg    = Test-Qt6Module -ModuleName 'Qt6Svg'    -QtPrefix $qtPrefix
$hasQtCharts = Test-Qt6Module -ModuleName 'Qt6Charts' -QtPrefix $qtPrefix

Add-Check -Name 'Qt 6 Core (Base)' -Ok $hasQtCore   -Detail $qtPrefix -Requirement 'RUI-01 / RNF-08'
Add-Check -Name 'Qt 6 Quick (QML)' -Ok $hasQtQuick  -Detail $qtPrefix -Requirement 'RUI-01 / RUI-02'
Add-Check -Name 'Qt 6 SVG'         -Ok $hasQtSvg    -Detail $qtPrefix -Requirement 'RUI-02 / RUI-04'
Add-Check -Name 'Qt 6 Charts'      -Ok $hasQtCharts -Detail $qtPrefix -Requirement 'RF-20..RF-22'

# 6. SQLite 3 (cabeceras de desarrollo)
$sqlitePath = Test-Sqlite3Dev
Add-Check -Name 'SQLite 3 (dev)' -Ok ([bool]$sqlitePath) -Detail $sqlitePath -Requirement 'RNF-02 / RNF-04'

Write-Host ''
Write-Host '============================================================' -ForegroundColor Cyan
Write-Host '  Caronte - Comprobador de Entorno de Desarrollo (Windows)' -ForegroundColor Cyan
Write-Host '============================================================' -ForegroundColor Cyan
Write-Host ''

foreach ($item in $checks) {
    $tag = if ($item.IsOk) { '[ OK  ]' } else { '[FALTA]' }
    $color = if ($item.IsOk) { 'Green' } else { 'Red' }
    Write-Host -NoNewline "$tag " -ForegroundColor $color
    Write-Host ("{0,-20} | {1,-20} | {2}" -f $item.Dependencia, $item.Requisito, $item.Detalle)
}

$missing = @($checks | Where-Object { -not $_.IsOk })

Write-Host ''
if ($missing.Count -eq 0) {
    Write-Host 'Todo listo. Tu equipo tiene todas las dependencias para compilar y desarrollar Caronte.' -ForegroundColor Green
    exit 0
}

Write-Host ("Faltan {0} dependencia(s) para poder compilar Caronte." -f $missing.Count) -ForegroundColor Yellow

if ($CheckOnly) {
    Write-Host 'Modo -CheckOnly activo: no se instalara nada. Ejecuta .\scripts\install-dev-deps.ps1 para instalarlas.' -ForegroundColor Gray
    exit 1
}

$installerScript = Join-Path $PSScriptRoot 'install-dev-deps.ps1'
if (-not (Test-Path $installerScript)) {
    Write-Host "ERROR: No se encontro el script instalador en $installerScript" -ForegroundColor Red
    exit 1
}

$shouldInstall = $false
if ($AutoInstall) {
    $shouldInstall = $true
} else {
    $answer = Read-Host 'Quieres ejecutar ahora scripts/install-dev-deps.ps1 para instalar las dependencias faltantes? (S/N)'
    if ($answer -match '^[sSyY]') {
        $shouldInstall = $true
    }
}

if ($shouldInstall) {
    Write-Host ''
    Write-Host 'Lanzando instalador de dependencias de desarrollo...' -ForegroundColor Cyan
    & $installerScript
    exit $LASTEXITCODE
} else {
    Write-Host 'Instalacion cancelada por el usuario. Cuando quieras instalarlas, ejecuta:' -ForegroundColor Gray
    Write-Host '  powershell -ExecutionPolicy Bypass -File .\scripts\install-dev-deps.ps1' -ForegroundColor White
    exit 1
}
