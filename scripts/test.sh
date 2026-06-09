#!/bin/bash

function set_freq() {
        local f=$1
        sudo /mnt/nobackup/omicha1/test-nvml/set_clocks "${f}"
	sudo nvidia-smi -i 0 --lock-gpu-clocks=0,${f}
}

function reset_freq() {
	sudo nvidia-smi -i 0 --reset-gpu-clocks
}

function start_geepafs() {
        local max_time=$1
        sudo timeout -s 2 ${max_time} ../geepafs/dvfs mod Assure p95 > /dev/null 2>&1 &
}

queries_file=$1

destination=$2

log_file="./build/release/log/sirius_$(date '+%Y-%m-%d').log"

# Test no throttling
./build/release/duckdb TPC-H-S30.duckdb -f ${queries_file}
mv probes.csv ${destination}/no-throttling.csv
mv ${log_file} ${destination}/no-throttling.log
# mv frequency_measurements.csv ${destination}/no-throttling-freq-measurements.csv

# Test throttling
sudo ENABLE_FORCE_THROTTLING=true ENABLE_THROTTLING_PLAN=true ./build/release/duckdb TPC-H-S30.duckdb -f ${queries_file}
mv probes.csv ${destination}/throttling-plan.csv
mv ${log_file} ${destination}/throttling-plan.log
# mv frequency_measurements.csv ${destination}/throttling-plan-freq-measurements.csv

# Test throttling
sudo ENABLE_FORCE_THROTTLING=true ENABLE_THROTTLING_PLAN=true ENABLE_MEMCPY_THROTTLING=true ENABLE_IDLE_THROTTLING=true ./build/release/duckdb TPC-H-S30.duckdb -f ${queries_file}
mv probes.csv ${destination}/throttling-plan-mem-idle.csv
mv ${log_file} ${destination}/throttling-plan-mem-idle.log

# Test throttling
sudo ENABLE_FORCE_THROTTLING=true ENABLE_THROTTLING_PLAN=true ENABLE_MEMCPY_THROTTLING=true ENABLE_IDLE_THROTTLING=true DEFAULT_FREQUENCY=1200 ./build/release/duckdb TPC-H-S30.duckdb -f ${queries_file}
mv probes.csv ${destination}/throttling-plan-mem-idle-1200.csv
mv ${log_file} ${destination}/throttling-plan-mem-idle-1200.log

# Constant throttling 1200MHz
set_freq 1200
./build/release/duckdb TPC-H-S30.duckdb -f ${queries_file}
mv probes.csv ${destination}/constant-throttling-1200.csv
mv ${log_file} ${destination}/constant-throttling-1200.log

# Constant throttling 900MHz
set_freq 900
./build/release/duckdb TPC-H-S30.duckdb -f ${queries_file}
mv probes.csv ${destination}/constant-throttling-900.csv
mv ${log_file} ${destination}/constant-throttling-900.log

# Test with Geepafs
start_geepafs "300s" # A duration that exceeds that of the benchmark.
./build/release/duckdb TPC-H-S30.duckdb -f ${queries_file}
mv probes.csv ${destination}/geepafs.csv
mv ${log_file} ${destination}/geepafs.log
wait

reset_freq
