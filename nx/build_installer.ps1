param([string]$Cache = "$env:TEMP/drod-compat-review/tiles",
      [string]$Output = "$PSScriptRoot/out")
$ErrorActionPreference = 'Stop'
$out = (Resolve-Path -LiteralPath $Output).Path
$desktop = Join-Path $PSScriptRoot '../desktop'
$work = Join-Path $out 'installer-build'
New-Item -ItemType Directory -Force $work | Out-Null
$python = (Get-Command python.exe).Source
$old = $env:Path
try {
    $env:Path = "C:/msys64/mingw64/bin;$old"
    $mk = "$Cache/metakit-079ae8b"
    $link = @("$Cache/build/src/libmk4_static.a")
    if (!(Test-Path $link[0])) {
        tar.exe -xf "$Cache/mk.tgz" -C $work
        if ($LASTEXITCODE) {throw 'Cannot unpack Metakit'}
        $mk = "$work/metakit-079ae8b"
        # Metakit's generated config for the supported MinGW64 target (LLP64).
        $defines = 'INTTYPES_H','LONG_LONG','MEMMOVE','MEMORY_H','STDINT_H','STDLIB_H',
            'STRINGS_H','STRING_H','SYS_STAT_H','SYS_TYPES_H','UNISTD_H'
        @($defines | ForEach-Object { "#define HAVE_$_ 1" }) + '#define SIZEOF_LONG 4' |
            Set-Content -LiteralPath "$mk/src/config.h" -Encoding ascii
        $link = @(Get-ChildItem "$mk/src/*.cpp" | Where-Object Name -ne 'std.cpp' | ForEach-Object FullName)
    }
    & g++.exe -static -O2 "-I$mk/include" "-I$mk/src" "$desktop/prepare.cpp" @link -o "$out/prepare.exe"
    if ($LASTEXITCODE) {throw 'Static KDD converter build failed'}
} finally { $env:Path = $old }
try {
    # Do not let PyInstaller pick up private copies of UCRT from other software.
    $env:Path = "$(Split-Path $python);$env:SystemRoot\System32;$env:SystemRoot"
    & $python -m PyInstaller --clean --noconfirm --onefile --windowed --noupx --name DROD-NX-Setup --log-level WARN `
        --specpath $work --workpath $work --distpath $out --paths $desktop `
        --add-binary "$out/prepare.exe;." --add-data "$out/drod.nro;." `
        --add-data "$out/drod-expanded.nro;." --add-data "$desktop/ru.tsv;." "$PSScriptRoot/installer.py"
    if ($LASTEXITCODE) {throw 'Installer build failed'}
    & $python -B "$PSScriptRoot/verify_installer.py" "$out/DROD-NX-Setup.exe"
    if ($LASTEXITCODE) {throw 'Installer verification failed'}
} finally { $env:Path = $old }
