#!/bin/sh
# Builds and runs the pure-logic tests on this computer. Needs only a C compiler.
set -e
cd "$(dirname "$0")"
${CC:-cc} -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -I../components/pad_core/include test_core.c ../components/pad_core/*.c -lm -o /tmp/pad_test
/tmp/pad_test
