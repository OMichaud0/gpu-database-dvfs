# Host-device experiment

This is a simple experiment that tests how host to device data transfers behave under DVFS.

## Execution

```
python3 test_gpu_freqs.py --gpu_freqs 1530 1500 1402 1297 1200 1102 997 900 877 802 697 600 502 397 300 --task h2d --h2d_num_ops_per_iteration 10 --h2d_numel 67108864
```

