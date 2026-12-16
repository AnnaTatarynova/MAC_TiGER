#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
mkdir -p build latest
flags=(-std=c++17 -O3)
libs=(-lcrypto)
if [ -n "${LOCAL_SSL:-}" ]; then
 flags+=("-I$LOCAL_SSL/include")
 libs=("$LOCAL_SSL/libcrypto.a" -ldl -pthread)
fi
for v in base sparse; do
 opt=()
 if [ "$v" = sparse ]; then opt=(-DTIGER_SPARSE); fi
 g++ "${flags[@]}" "${opt[@]}" kat_test.cpp -o build/kat_"$v" "${libs[@]}"
 ./build/kat_"$v" > latest/kat_"$v".txt
 cat latest/kat_"$v".txt
done
g++ "${flags[@]}" experiment.cpp -o build/experiment "${libs[@]}"
cd latest
{ uname -smr; grep -m1 'model name' /proc/cpuinfo || true; g++ --version | head -1; echo 'C++17 -O3, 1 thread, 5 warmups, 100 trials'; } > environment.txt
../build/experiment > run.log
cat run.log
cat run.log >> environment.txt
python3 ../analyse.py
