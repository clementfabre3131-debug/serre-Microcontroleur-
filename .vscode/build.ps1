$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $PSScriptRoot
$gcc = 'C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\12.2 mpacbti-rel1\bin'
$out = Join-Path $root 'build'
$obj = Join-Path $out 'obj'
$include = @(
  "-I$(Join-Path $root 'Core\Inc')",
  "-I$(Join-Path $root 'Drivers\STM32G0xx_HAL_Driver\Inc')",
  "-I$(Join-Path $root 'Drivers\CMSIS\Include')",
  "-I$(Join-Path $root 'Drivers\CMSIS\Device\ST\STM32G0xx\Include')"
)
$defines = @('-DSTM32G031xx', '-DUSE_HAL_DRIVER')
$common = @('-mcpu=cortex-m0plus', '-mthumb', '-mfloat-abi=soft', '-ffunction-sections', '-fdata-sections')
$sources = @(
  'Core\Src\main.c',
  'Core\Src\stm32g0xx_hal_msp.c',
  'Core\Src\stm32g0xx_it.c',
  'Core\Src\system_stm32g0xx.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_cortex.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_dma.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_dma_ex.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_exti.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_flash.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_flash_ex.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_gpio.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_pwr.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_pwr_ex.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_rcc.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_rcc_ex.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_uart.c',
  'Drivers\STM32G0xx_HAL_Driver\Src\stm32g0xx_hal_uart_ex.c',
  'Drivers\CMSIS\Device\ST\STM32G0xx\Source\Templates\gcc\startup_stm32g031xx.s'
)

New-Item -ItemType Directory -Force $out, $obj | Out-Null
$objects = @()
foreach ($source in $sources) {
  $sourcePath = Join-Path $root $source
  $objectPath = Join-Path $obj (([IO.Path]::GetFileNameWithoutExtension($source)) + '.o')
  & (Join-Path $gcc 'arm-none-eabi-gcc.exe') @common @defines @include '-Os' '-g3' '-c' $sourcePath '-o' $objectPath
  if ($LASTEXITCODE -ne 0) { throw "Compilation échouée: $source" }
  $objects += $objectPath
}

$elf = Join-Path $out 'serre.elf'
$mapOption = "-Wl,-Map=$(Join-Path $out 'serre.map')"
& (Join-Path $gcc 'arm-none-eabi-gcc.exe') @common '-T' (Join-Path $PSScriptRoot 'stm32g031k8.ld') '-Wl,--gc-sections' $mapOption $objects '-o' $elf '-specs=nano.specs' '-specs=nosys.specs'
if ($LASTEXITCODE -ne 0) { throw 'Édition des liens échouée' }

& (Join-Path $gcc 'arm-none-eabi-objcopy.exe') '-O' 'binary' $elf (Join-Path $out 'serre.bin')
if ($LASTEXITCODE -ne 0) { throw 'Création du fichier BIN échouée' }

& (Join-Path $gcc 'arm-none-eabi-size.exe') $elf
Write-Host "Firmware créé: $elf"
