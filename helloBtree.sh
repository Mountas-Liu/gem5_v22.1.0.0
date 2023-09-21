#!/bin/bash

if [[ "$1" == "-j" ]]; then
    echo "jump gem5 complie"
else
    echo "[(TCAMSim): Building gem5... ]"
    /usr/bin/env python3 $(which scons) -j16 build/X86/gem5.opt
fi

echo "\033[33m(TCAMSim): Compiling hellopim program... \033[0m"

g++ -o btree -O0 btree.cc 

echo "\033[33m(TCAMSim): Running... \033[0m"

./build/X86/gem5.opt \
configs/example/se.py \
--cpu-type=TimingSimpleCPU \
--cpu-clock=2GHz \
--caches --l2cache --l1d_size=32kB --l1i_size=32kB --l2_size=512kB --l1d_assoc=4 --l1i_assoc=4 --l2_assoc=8 \
--mem-size=1024MB \
-c ./btree