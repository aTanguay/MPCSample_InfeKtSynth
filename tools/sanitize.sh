set -eu
source tools/flags.sh
export UBSAN_OPTIONS=halt_on_error=1
for t in library_test recall audit; do
clang $flags -DCART_TEST -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer "${src[@]}" $host $t.c -o build/$t-san
build/$t-san >build/$t-san.out 2>build/$t-san.log
echo "$t done"
done
