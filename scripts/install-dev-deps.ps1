<#
.SYNOPSIS
    Instala automaticamente todas las dependencias de desarrollo de Caronte en Windows (MSYS2 UCRT64 + C++20 + CMake + Ninja + Qt 6 + SQLite 3).

.DESCRIPTION
    1. Comprueba si MSYS2 esta instalado en C:\msys64; si no, lo instala con winget.
    2. Actualiza pacman e instala el toolchain UCRT64: g++ (C++20), CMake, Ninja, Qt 6 (Base, Quick/QML, SVG, Charts), SQLite 3 y pkg-config.
    3. Anade C:\msys64\ucrt64\bin al PATH del usuario de Windows (sin duplicar).
    4. Ejecuta scripts/check-dev-env.ps1 -CheckOnly al finalizar para verificar la instalacion.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File .\scripts\install-dev-deps.ps1
#>
[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$msysRoot = 'C:\msys64'
$msysBash = Join-Path $msysRoot 'usr\bin\bash.exe'
$msysUcrtBin = Join-Path $msysRoot 'ucrt64\bin'

Write-Host ''
Write-Host '============================================================' -ForegroundColor Cyan
Write-Host '  Caronte - Instalador de Dependencias de Desarrollo' -ForegroundColor Cyan
Write-Host '============================================================' -ForegroundColor Cyan
Write-Host ''

# 1. Instalar MSYS2 si no existe
if (-not (Test-Path $msysBash)) {
    Write-Host '[1/4] MSYS2 no detectado. Instalando MSYS2 mediante winget...' -ForegroundColor Yellow
    $winget = Get-Command winget -ErrorAction SilentlyContinue
    if (-not $winget) {
        Write-Host 'ERROR: No se encontro winget. Instala MSYS2 manualmente desde https://www.msys2.org/ y vuelve a ejecutar este script.' -ForegroundColor Red
        exit 1
    }

    & winget install --id MSYS2.MSYS2 -e --source winget --accept-package-agreements --accept-source-agreements
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $msysBash)) {
        Write-Host 'ERROR: No se pudo instalar MSYS2 automaticamente.' -ForegroundColor Red
        exit 1
    }
    Write-Host 'MSYS2 instalado correctamente.' -ForegroundColor Green
} else {
    Write-Host "[1/4] MSYS2 ya esta instalado en $msysRoot." -ForegroundColor Green
}

# 2. Actualizar base de paquetes de MSYS2 e instalar dependencias UCRT64
Write-Host '[2/4] Actualizando paquetes base de MSYS2 y descargando toolchain C++20 + Qt 6 + SQLite 3...' -ForegroundColor Yellow
Write-Host '      (La primera vez puede tardar varios minutos segun tu conexion).' -ForegroundColor Gray

# Sincronizar repositorios pacman
& $msysBash -lc 'pacman -Sy --noconfirm'
if ($LASTEXITCODE -ne 0) {
    Write-Host 'ERROR: Fallo al sincronizar repositorios de MSYS2 (pacman -Sy).' -ForegroundColor Red
    exit 1
}

$packages = @(
    'mingw-w64-ucrt-x86_64-toolchain',
    'mingw-w64-ucrt-x86_64-cmake',
    'mingw-w64-ucrt-x86_64-ninja',
    'mingw-w64-ucrt-x86_64-qt6-base',
    'mingw-w64-ucrt-x86_64-qt6-declarative',
    'mingw-w64-ucrt-x86_64-qt6-svg',
    'mingw-w64-ucrt-x86_64-qt6-charts',
    'mingw-w64-ucrt-x86_64-sqlite3',
    'mingw-w64-ucrt-x86_64-pkgconf'
) -join ' '

$maxAttempts = 3
$installedOk = $false
for ($attempt = 1; $attempt -le $maxAttempts; $attempt++) {
    & $msysBash -lc "pacman -S --needed --noconfirm $packages"
    if ($LASTEXITCODE -eq 0) {
        $installedOk = $true
        break
    }
    if ($attempt -lt $maxAttempts) {
        Write-Host "Aviso: fallo temporal de descarga (intento $attempt/$maxAttempts, posible limite 429 del mirror). Reintentando en 5s..." -ForegroundColor Yellow
        Start-Sleep -Seconds 5
    }
}
if (-not $installedOk) {
    Write-Host 'ERROR: Fallo durante la instalacion de paquetes con pacman tras varios intentos.' -ForegroundColor Red
    exit 1
}
Write-Host 'Paquetes de C++20, CMake, Ninja, Qt 6 y SQLite 3 instalados.' -ForegroundColor Green

# 3. Anadir C:\msys64\ucrt64\bin al PATH del usuario
Write-Host "[3/4] Configurando PATH del usuario ($msysUcrtBin)..." -ForegroundColor Yellow
$userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
$segments = @()
if ($userPath) {
    $segments = $userPath -split ';' | Where-Object { $_ -and $_.Trim() -ne '' }
}

if ($segments -notcontains $msysUcrtBin) {
    $newUserPath = (@($segments) + $msysUcrtBin) -join ';'
    [Environment]::SetEnvironmentVariable('Path', $newUserPath, 'User')
    Write-Host "Anadido $msysUcrtBin al PATH del usuario." -ForegroundColor Green
} else {
    Write-Host "$msysUcrtBin ya figuraba en el PATH del usuario." -ForegroundColor Green
}

if ($env:PATH -notlike "*$msysUcrtBin*") {
    $env:PATH = "$msysUcrtBin;$env:PATH"
}

# 4. Verificar entorno tras la instalacion
Write-Host '[4/4] Verificando entorno con check-dev-env.ps1...' -ForegroundColor Yellow
$checkerScript = Join-Path $PSScriptRoot 'check-dev-env.ps1'
& $checkerScript -CheckOnly
$checkCode = $LASTEXITCODE

if ($checkCode -eq 0) {
    Write-Host ''
    Write-Host 'Instalacion completada con exito. Cierra y abre tu terminal si deseas usar g++/cmake directamente en nuevas sesiones.' -ForegroundColor Green
}
exit $checkCode
