#!/bin/bash
set -e
source tools/flags.sh
clang $flags "${src[@]}" audit.c -o build/audit
build/audit >build/reference.raw 2>build/audit.log
