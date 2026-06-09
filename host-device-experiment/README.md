# Host-device experiment

This is a simple experiment that tests how host to device data transfers behave under DVFS.

## Execution

```
python3 test_gpu_freqs.py --gpu_freqs 3105 2895 2700 2595 2505 2400 2295 2205 2100 1995 1905 1695 1500 1305 1095 795 495 210 --task h2d --h2d_num_ops_per_iteration 15 --h2d_numel 536870912
```

