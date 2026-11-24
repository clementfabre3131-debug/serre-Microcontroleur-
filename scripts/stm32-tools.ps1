param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("binary", "flash", "deploy")]
    [string]$Action
)

$ErrorActionPreference = "Stop"
$projectRoot = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $projectRoot "build\Debug"
$elfPath = Join-Path $buildDir "test--serreMaison.elf"
$binPath = Join-Path $buildDir "test--serreMaison.bin"

function Find-CommandPath {
    param([string]$Name)

    $command = Get-Command $Name -ErrorAction SilentlyContinue
    if ($command -and $command.Source -and (Test-Path -LiteralPath $command.Source)) {
        return $command.Source
    }

    return $null
}

function Find-ToolchainExecutable {
    param([string]$Name)

    $cachePath = Join-Path $buildDir "CMakeCache.txt"
    if (Test-Path -LiteralPath $cachePath) {
        $cacheLine = Get-Content -LiteralPath $cachePath |
            Where-Object { $_ -match "^CMAKE_OBJCOPY:FILEPATH=(.+)$" } |
            Select-Object -First 1
        if ($cacheLine -and $Matches[1] -and (Test-Path -LiteralPath $Matches[1])) {
            return $Matches[1]
        }
    }

    $fromPath = Find-CommandPath $Name
    if ($fromPath) {
        return $fromPath
    }

    $searchRoots = @()
    if ($env:LOCALAPPDATA) {
        $searchRoots += Join-Path $env:LOCALAPPDATA "stm32cube\bundles\gnu-tools-for-stm32"
    }
    $searchRoots += Join-Path ${env:ProgramFiles(x86)} "Arm GNU Toolchain arm-none-eabi"
    $searchRoots += Join-Path $env:ProgramFiles "Arm GNU Toolchain arm-none-eabi"

    foreach ($root in $searchRoots) {
        if (Test-Path -LiteralPath $root) {
            $candidate = Get-ChildItem -LiteralPath $root -Directory |
                Sort-Object Name -Descending |
                ForEach-Object { Join-Path $_.FullName "bin\$Name" } |
                Where-Object { Test-Path -LiteralPath $_ } |
                Select-Object -First 1
            if ($candidate) {
                return $candidate
            }
        }
    }

    throw "Impossible de trouver $Name. Configurez le toolchain ARM GNU ou verifiez l'installation STM32Cube."
}

function Find-ArmCompiler {
    $fromPath = Find-CommandPath "arm-none-eabi-gcc.exe"
    if ($fromPath) {
        return $fromPath
    }

    $root = Join-Path $env:LOCALAPPDATA "stm32cube\bundles\gnu-tools-for-stm32"
    if (Test-Path -LiteralPath $root) {
        $candidate = Get-ChildItem -LiteralPath $root -Directory |
            Sort-Object Name -Descending |
            ForEach-Object { Join-Path $_.FullName "bin\arm-none-eabi-gcc.exe" } |
            Where-Object { Test-Path -LiteralPath $_ } |
            Select-Object -First 1
        if ($candidate) {
            return $candidate
        }
    }

    throw "Impossible de trouver arm-none-eabi-gcc.exe. Installez GNU Tools for STM32."
}

function Find-Programmer {
    $name = "STM32_Programmer_CLI.exe"
    $fromPath = Find-CommandPath $name
    if ($fromPath) {
        return $fromPath
    }

    $searchRoots = @()
    if ($env:LOCALAPPDATA) {
        $searchRoots += Join-Path $env:LOCALAPPDATA "stm32cube\bundles\programmer"
    }
    $searchRoots += Join-Path ${env:ProgramFiles(x86)} "STMicroelectronics\STM32Cube\STM32CubeProgrammer"
    $searchRoots += Join-Path $env:ProgramFiles "STMicroelectronics\STM32Cube\STM32CubeProgrammer"

    foreach ($root in $searchRoots) {
        if (Test-Path -LiteralPath $root) {
            $candidate = Get-ChildItem -LiteralPath $root -Directory |
                Sort-Object Name -Descending |
                ForEach-Object { Join-Path $_.FullName "bin\$name" } |
                Where-Object { Test-Path -LiteralPath $_ } |
                Select-Object -First 1
            if ($candidate) {
                return $candidate
            }

            $directCandidate = Join-Path $root "bin\$name"
            if (Test-Path -LiteralPath $directCandidate) {
                return $directCandidate
            }
        }
    }

    throw "Impossible de trouver $name. Installez STM32CubeProgrammer ou ajoutez-le au PATH."
}

if ($Action -eq "deploy") {
    $compiler = Find-ArmCompiler
    $env:PATH = "$(Split-Path -Parent $compiler);$env:PATH"

    & cmake --preset Debug
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }

    & cmake --build --preset Debug
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

if ($Action -eq "binary" -or $Action -eq "deploy") {
    if (-not (Test-Path -LiteralPath $elfPath)) {
        throw "Fichier ELF introuvable : $elfPath. La compilation a-t-elle reussi ?"
    }

    $objcopy = Find-ToolchainExecutable "arm-none-eabi-objcopy.exe"
    & $objcopy -O binary $elfPath $binPath
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
    Write-Output "Fichier BIN cree : $binPath"
}

if ($Action -eq "flash" -or $Action -eq "deploy") {
    if (-not (Test-Path -LiteralPath $binPath)) {
        throw "Fichier BIN introuvable : $binPath. La creation du binaire a-t-elle reussi ?"
    }

    $programmer = Find-Programmer
    & $programmer -c "port=SWD" -w $binPath "0x08000000" -v -rst
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}
