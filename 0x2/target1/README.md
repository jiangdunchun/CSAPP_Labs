## (Fix CS:APP Attack Lab Segmentation Fault on Newest Ubuntu 22.04)[https://blog.rijuyuezhu.top/posts/db646f34/]

```
LD_PRELOAD=./printf.so ./ctarget -q
```

Set LD_PRELOAD in gdb
```
set environment LD_PRELOAD=./printf.so
```

## Debug with gdb

Generate the bin file
```
cat 01.txt | ./hex2raw > raw_input.bin
```

Run in gdb, -q for not commit to grade system
```
r -q -i raw_input.bin
```