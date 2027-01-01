set -eu
export DEVKITA64=$DEVKITPRO/devkitA64
export PATH="$DEVKITA64/bin:$DEVKITPRO/tools/bin:$DEVKITPRO/portlibs/switch/bin:$PATH"
mkdir -p src stage
tar xf /out/mixer204.tgz --wildcards --no-wildcards-match-slash 'SDL2_mixer-2.0.4/*.c' 'SDL2_mixer-2.0.4/*.h' 'SDL2_mixer-2.0.4/native_midi/native_midi.h' 'SDL2_mixer-2.0.4/COPYING.txt'
if [ ! -f ready ]; then
    tar xf /out/mk.tgz
    tar xf /out/json.tgz -C src
    tar xf /out/curl.tgz -C src --strip-components=2 curl-curl-8_16_0/include/curl
    touch ready
fi
cd stage
prefix=$(tar tf /out/src.tgz | head -1)
tar xf /out/src.tgz --strip-components=1 "${prefix}BackEndLib" "${prefix}DROD" "${prefix}DRODLib" "${prefix}FrontEndLib" "${prefix}Texts"
python3 /repo/desktop/patch.py
python3 /repo/nx/patch.py
python3 /repo/nx/sync.py
cd ../src
# Only platform.cpp changes between the two SD roots.
: >/out/build.log
for app in drod drod-expanded; do
    if [ "$app" = drod ]; then
        expanded=OFF
        title="DROD"
    else
        expanded=ON
        title="DROD Expanded"
    fi
    cmake -S . -B ../build -G Ninja -DCMAKE_TOOLCHAIN_FILE="$DEVKITPRO/cmake/Switch.cmake" -DDROD_EXPANDED=$expanded
    ninja -C ../build -j"${DROD_JOBS:-4}" -k 16 >>/out/build.log 2>&1 || { grep -E "error:|undefined reference|ninja: " /out/build.log | sort -u | head -15; exit 1; }
    aarch64-none-elf-nm ../build/drod.elf > ../build/symbols
    if grep -qi mpg123 ../build/symbols; then echo "Unexpected mpg123 in $app"; exit 1; fi
    for symbol in ov_open_callbacks Mix_LoadMUS_RW Mix_LoadWAV_RW; do
        grep -q " T $symbol$" ../build/symbols || { echo "Missing $symbol in $app"; exit 1; }
    done
    echo "$app: Vorbis and SDL_mixer present, mpg123 absent"
    nacptool --create "$title" "DROD-NX" "0.9.39" ../build/drod.nacp
    elf2nro ../build/drod.elf "/out/$app.nro" --nacp=../build/drod.nacp --icon="/repo/nx/$app.jpg"
done
