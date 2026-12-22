#!/bin/bash
set -eu
mkdir -p build
python3 tools/embed_factory_banks.py --check
clang++ -std=c++17 -O2 -Isrc extract.cpp src/patch/*.cpp -o build/extract
build/extract >build/raw
python3 generate.py
python3 cart/font.py
python3 mpc/tools/gen_vst.py "$PWD/vst.json" --params-h
source tools/flags.sh
clang $flags "${src[@]}" $host mpc/tools/host_test.c -o build/test
"${ZIG:-zig}" cc -target aarch64-linux-gnu.2.31 -fvisibility=hidden -fPIC -shared $flags "${src[@]}" $host -lpthread -lm -ldl -Wl,-z,defs -s -o build/infekt.so
"${ZIG:-zig}" cc -target wasm32-wasi -mexec-model=reactor $flags "${src[@]}" web.c -Wl,--export-dynamic -Wl,-z,stack-size=1048576 -o build/infekt.wasm
build/test >build/host.log
clang $flags "${src[@]}" audit.c -o build/audit
build/audit >build/reference.raw 2>build/audit.log
clang $flags "${src[@]}" $host recall.c -o build/recall
build/recall
clang $flags -DCART_TEST "${src[@]}" $host library_test.c -o build/library_test
build/library_test
python3 panel.py
python3 preview.py
clang++ -std=c++17 -Isdk sdk-check.cpp -o build/sdk
build/sdk < "build/CartRack - VST - InfeKt/sample-pages.json"
node verify.cjs
