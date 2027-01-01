param([string]$Cache = "$env:TEMP/drod-compat-review",
      [string]$Output = "$PSScriptRoot/out")
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/..").Path
New-Item -ItemType Directory -Force $Output | Out-Null
$Output = (Resolve-Path $Output).Path
$mixer = Join-Path $Cache 'mixer204.tgz'
if (!(Test-Path -LiteralPath $mixer)) {
    curl.exe -fsSL https://www.libsdl.org/projects/SDL_mixer/release/SDL2_mixer-2.0.4.tar.gz -o $mixer
    if ($LASTEXITCODE) {throw 'SDL2_mixer download failed'}
}
if ((Get-FileHash -LiteralPath $mixer -Algorithm SHA256).Hash -ne 'B4CF5A382C061CD75081CF246C2AA2F9DF8DB04BDDA8DCDC6B6CCA55BEDE2419') {
    throw 'Unexpected SDL2_mixer archive'
}
foreach ($file in 'src.tgz','json.tgz','mk.tgz','curl.tgz','mixer204.tgz') {
    if (!(Test-Path "$Cache/$file")) {throw "Missing $Cache/$file. Run desktop/build.ps1 first."}
    Copy-Item "$Cache/$file" $Output
}
$image = 'devkitpro/devkita64@sha256:1fc388c3a0d34bd2045a6dadcb1020e069d5f876a187fd705de14b4440c00282'
docker run --rm --network none -v "${root}:/repo:ro" -v "${Output}:/out" -v drod-nx-work:/work -w /work $image bash /repo/nx/build.sh
if ($LASTEXITCODE) {throw "Switch build failed. See $Output/build.log"}
python "$PSScriptRoot/verify.py" "$Output/drod.nro"
if ($LASTEXITCODE) {throw 'Invalid NRO'}
python "$PSScriptRoot/verify.py" "$Output/drod-expanded.nro" drod-expanded
if ($LASTEXITCODE) {throw 'Invalid expanded NRO'}
