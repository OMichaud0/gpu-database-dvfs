#!/bin/bash

script_dir=$(dirname -- "${BASH_SOURCE[0]}")

num_runs=$1
queries_file=$2
destination=$3

full_probes_file="${destination}/full.csv"

echo "id,category,notes,cpu_duration_ms,cuda_duration_ms,gpu_energy_mj,frequency,type,run" > ${full_probes_file}

for ((i=1;i<=num_runs;i++)); do
    run_dir="${destination}/run-${i}"
    mkdir ${run_dir}
    ${script_dir}/test.sh ${queries_file} ${run_dir}
    tail -n+2 ${run_dir}/constant-throttling-1500.csv | sed "s/\$/,constant-throttling-1500,${i}/" >> ${full_probes_file}
    tail -n+2 ${run_dir}/constant-throttling-2205.csv | sed "s/\$/,constant-throttling-2205,${i}/" >> ${full_probes_file}
    tail -n+2 ${run_dir}/no-throttling.csv | sed "s/\$/,no-throttling,${i}/" >> ${full_probes_file}
    tail -n+2 ${run_dir}/throttling-plan.csv | sed "s/\$/,throttling-plan,${i}/" >> ${full_probes_file}
    tail -n+2 ${run_dir}/throttling-plan-mem-idle.csv | sed "s/\$/,throttling-plan-mem-idle,${i}/" >> ${full_probes_file}
    tail -n+2 ${run_dir}/throttling-plan-mem-idle-2205.csv | sed "s/\$/,throttling-plan-mem-idle-2205,${i}/" >> ${full_probes_file}
    tail -n+2 ${run_dir}/geepafs.csv | sed "s/\$/,geepafs,${i}/" >> ${full_probes_file}
done
