#!/bin/sh
set -eu

if ! command -v cmake >/dev/null 2>&1; then
    echo "cmake is not installed in this WSL distribution"
    exit 1
fi

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel

printf '[120,123,129,134,142,151,158,154,147,139,132,128]\t1\n' \
    | ./build/econ_udf adf

printf '[120,123,129,134,142,151,158,154,147,139,132,128]\t5\n' \
    | ./build/econ_udf acf

printf '[120,123,129,134,142,151,158,154,147,139,132,128]\t5\n' \
    | ./build/econ_udf pacf

printf '[1,2,3,4]\t[1.1,1.9,3.2,3.8]\t[0.9,2.2,2.8,4.1]\t1\n' \
    | ./build/econ_udf dm
