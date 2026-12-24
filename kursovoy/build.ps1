# build.ps1 — сборка и запуск MiniOS на Windows без make
#
#   .\build.ps1            собрать build\os.img
#   .\build.ps1 run        собрать и запустить в QEMU (как дискета)
#   .\build.ps1 run-hdd    собрать и запустить в QEMU (как жёсткий диск)
#   .\build.ps1 clean      удалить build\
#
# Нужны: nasm и clang + ld.lld (LLVM) либо переносимый Zig вместо LLVM;
# для запуска — qemu-system-i386.
param([ValidateSet('build', 'run', 'run-hdd', 'clean')][string]$Target = 'build')
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

$Build   = Join-Path $PSScriptRoot 'build'
$ImgSize = 1474560          # 1.44 МБ: образ грузится и как дискета, и как жёсткий диск

# Где ещё искать переносимые инструменты (распакованные архивы, без установки):
# kursovoy\tools\{nasm,zig}, E:\kursovoy-tools\{nasm,zig} или папка из $env:MINIOS_TOOLS.
$ToolDirs = @((Join-Path $PSScriptRoot 'tools'), 'E:\kursovoy-tools')
if ($env:MINIOS_TOOLS) { $ToolDirs = @($env:MINIOS_TOOLS) + $ToolDirs }

function Find-Tool([string]$name, [string[]]$dirs, [switch]$Optional) {
    $cmd = Get-Command $name -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    foreach ($d in $dirs) {
        $p = Join-Path $d "$name.exe"
        if (Test-Path $p) { return $p }
    }
    if ($Optional) { return $null }
    throw "Не найден $name. Установите его или распакуйте в kursovoy\tools (см. README.md)."
}

# $cmd — массив: сам exe и, для Zig, подкоманда (clang / ld.lld)
function Invoke-Tool([string[]]$cmd, [string[]]$arguments) {
    $exe = $cmd[0]
    $all = @($cmd | Select-Object -Skip 1) + $arguments
    Write-Host "  $(Split-Path $exe -Leaf) $(($all -join ' ').Replace("$PSScriptRoot\", ''))"
    & $exe @all
    if ($LASTEXITCODE -ne 0) { throw "Ошибка: $(Split-Path $exe -Leaf) завершился с кодом $LASTEXITCODE" }
}

if ($Target -eq 'clean') {
    if (Test-Path $Build) { Remove-Item $Build -Recurse -Force }
    Write-Host 'build\ удалён'
    return
}

$nasm = Find-Tool 'nasm' (@("$env:ProgramFiles\NASM", "$env:LOCALAPPDATA\bin\NASM") + ($ToolDirs | ForEach-Object { "$_\nasm" }))

# Компилятор: clang + ld.lld из LLVM, а если LLVM не установлен — переносимый Zig,
# внутри которого есть те же clang и ld.lld (zig clang ..., zig ld.lld ...).
$llvmClang = Find-Tool 'clang' @("$env:ProgramFiles\LLVM\bin") -Optional
$llvmLld   = Find-Tool 'ld.lld' @("$env:ProgramFiles\LLVM\bin") -Optional
if ($llvmClang -and $llvmLld) {
    $clang = @($llvmClang); $lld = @($llvmLld)
} else {
    $zig = Find-Tool 'zig' ($ToolDirs | ForEach-Object { "$_\zig" })
    $clang = @($zig, 'clang'); $lld = @($zig, 'ld.lld')
}

New-Item -ItemType Directory -Force $Build | Out-Null

$cflags = @('--target=i386-unknown-none-elf', '-m16', '-march=i386',
            '-ffreestanding', '-fno-builtin', '-nostdlib', '-nostdinc',
            '-fno-pic', '-fno-pie', '-fno-stack-protector',
            '-fno-asynchronous-unwind-tables', '-fno-unwind-tables',
            '-mno-sse', '-mno-mmx', '-mno-80387',
            '-Os', '-Wall', '-Wextra', '-Werror', '-std=c99')

Write-Host '[1/4] Точка входа ядра (NASM, ELF32)'
Invoke-Tool $nasm @('-f', 'elf32', 'kernel\entry.asm', '-o', "$Build\entry.o")

Write-Host '[2/4] Ядро на C (clang -m16, freestanding)'
$objs = @("$Build\entry.o")
foreach ($src in Get-ChildItem 'kernel\*.c') {
    $obj = Join-Path $Build ($src.BaseName + '.o')
    Invoke-Tool $clang ($cflags + @('-c', $src.FullName, '-o', $obj))
    $objs += $obj
}

Write-Host '[3/4] Компоновка в плоский двоичный файл с адреса 0x8000'
Invoke-Tool $lld (@('-m', 'elf_i386', '-T', 'kernel\linker.ld', '--oformat=binary',
                   "-Map=$Build\kernel.map", '-o', "$Build\kernel.bin") + $objs)
$kernelSize = (Get-Item "$Build\kernel.bin").Length
$sectors = [math]::Ceiling($kernelSize / 512)

Write-Host "[4/4] Загрузчик (KERNEL_SECTORS=$sectors) и образ диска"
Invoke-Tool $nasm @('-f', 'bin', "-DKERNEL_SECTORS=$sectors", 'boot\boot.asm', '-o', "$Build\boot.bin")
$boot = [IO.File]::ReadAllBytes("$Build\boot.bin")
if ($boot.Length -ne 512 -or $boot[510] -ne 0x55 -or $boot[511] -ne 0xAA) {
    throw 'Загрузочный сектор должен быть 512 байт с сигнатурой 55 AA'
}
$kernel = [IO.File]::ReadAllBytes("$Build\kernel.bin")
$img = New-Object byte[] $ImgSize           # нули по умолчанию
[Array]::Copy($boot, 0, $img, 0, 512)       # сектор 0 — загрузчик
[Array]::Copy($kernel, 0, $img, 512, $kernel.Length)   # секторы 1..n — ядро
[IO.File]::WriteAllBytes("$Build\os.img", $img)

Write-Host ''
Write-Host "Загрузчик: 512 байт, сигнатура 55 AA"
Write-Host "Ядро:      $kernelSize байт = $sectors секторов (LBA 1..$sectors)"
Write-Host "Образ:     build\os.img ($ImgSize байт)"

if ($Target -like 'run*') {
    $qemu = Find-Tool 'qemu-system-i386' @("$env:ProgramFiles\qemu")
    if ($Target -eq 'run') {
        & $qemu -drive "format=raw,file=$Build\os.img,if=floppy" -boot a
    } else {
        & $qemu -drive "format=raw,file=$Build\os.img" -boot c
    }
}
