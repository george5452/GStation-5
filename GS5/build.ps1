$ErrorActionPreference = "Stop"

Set-Location $PSScriptRoot

Write-Host "============================"
Write-Host "   GSTATION 5 BUILD SYSTEM"
Write-Host "============================"

New-Item -ItemType Directory -Force build | Out-Null
New-Item -ItemType Directory -Force build\iso | Out-Null

# Verify tools

foreach ($tool in @("nasm", "clang", "ld.lld")) {
    if (!(Get-Command $tool -ErrorAction SilentlyContinue)) {
        throw "Missing tool: $tool"
    }
}

# Build bootloader

Write-Host "[1] Building bootloader..."

& nasm -f bin boot.asm -o build\boot.bin

if ($LASTEXITCODE -ne 0) {
    throw "Bootloader failed"
}

if ((Get-Item build\boot.bin).Length -ne 512) {
    throw "Bootloader must be exactly 512 bytes"
}

# Build freestanding C kernel

Write-Host "[2] Compiling kernel.c..."

& clang `
    --target=i386-unknown-none-elf `
    -std=c11 `
    -ffreestanding `
    -fno-stack-protector `
    -fno-pic `
    -fno-builtin `
    -O2 `
    -c kernel.c `
    -o build\kernel.o

if ($LASTEXITCODE -ne 0) {
    throw "Kernel compilation failed"
}

Write-Host "[3] Compiling game.c..."

& clang `
    --target=i386-unknown-none-elf `
    -std=c11 `
    -ffreestanding `
    -fno-stack-protector `
    -fno-pic `
    -fno-builtin `
    -O2 `
    -c game.c `
    -o build\game.o

if ($LASTEXITCODE -ne 0) {
    throw "Game compilation failed"
}

# Link the C object files into one kernel

Write-Host "[4] Linking G OS..."

& ld.lld `
    -m elf_i386 `
    -T linker.ld `
    --oformat=binary `
    -o build\kernel.bin `
    build\kernel.o `
    build\game.o

if ($LASTEXITCODE -ne 0) {
    throw "Kernel linking failed"
}

# Our bootloader loads exactly 64 sectors.
# Therefore the kernel cannot exceed 32768 bytes.

$kernelBytes = [IO.File]::ReadAllBytes(
    "$PSScriptRoot\build\kernel.bin"
)

if ($kernelBytes.Length -gt 32768) {
    throw "Kernel too large for current bootloader (32 KB maximum)"
}

# Construct bootable 1.44 MB disk image

Write-Host "[5] Creating bootable image..."

$image = New-Object byte[] 1474560

$bootBytes = [IO.File]::ReadAllBytes(
    "$PSScriptRoot\build\boot.bin"
)

[Array]::Copy(
    $bootBytes,
    0,
    $image,
    0,
    $bootBytes.Length
)

[Array]::Copy(
    $kernelBytes,
    0,
    $image,
    512,
    $kernelBytes.Length
)

[IO.File]::WriteAllBytes(
    "$PSScriptRoot\build\GStation.img",
    $image
)

Copy-Item `
    build\GStation.img `
    build\iso\GStation.img `
    -Force

# Create ISO using an existing ISO authoring tool

Write-Host "[6] Creating ISO..."

# GSTATION 5 - MICROSOFT OSCDIMG ISO BUILDER

Write-Host "[6] Creating GStation ISO..."

$adk = "${env:ProgramFiles(x86)}\Windows Kits\10\Assessment and Deployment Kit"

$tool = Get-ChildItem $adk -Filter oscdimg.exe -Recurse -File -ErrorAction SilentlyContinue |
    Select-Object -First 1

if (-not $tool) {
    throw "OSCDIMG not found in Windows ADK Deployment Tools."
}

$boot = Join-Path $PSScriptRoot "build\GStation.img"
$isoRoot = Join-Path $PSScriptRoot "build\iso"
$output = Join-Path $PSScriptRoot "build\GStation5.iso"

New-Item -ItemType Directory -Force $isoRoot | Out-Null

Copy-Item $boot (Join-Path $isoRoot "GStation.img") -Force

& $tool.FullName -m -p0 "-b$boot" $isoRoot $output

if ($LASTEXITCODE -ne 0) {
    throw "OSCDIMG failed to create ISO."
}

Write-Host "GStation ISO created!" -ForegroundColor Green
Write-Host $output

Write-Host ""
Write-Host "GSTATION 5 BUILD COMPLETE!" -ForegroundColor Green
Write-Host "Image: build\GStation.img"
Write-Host "ISO:   build\GStation5.iso"