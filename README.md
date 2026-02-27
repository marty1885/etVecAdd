# etVecAdd: Vector Addition on the ET-SoC-1

A minimal project that demonstrates passing executions parameters and data to the compute kernel and performing vector addition (scalar and vectorized).

## What it does

- **Device kernel** (`kernel/vecadd.c`): Every hart calls `et_printf("Hello World from hart %d\n", get_hart_id())` and returns 0.
- **Host program** (`host/main.cpp`): Creates a SysEmu device, loads the kernel, launches it on shire 0x1 with full user tracing, copies the trace buffer back, decodes it, and prints each string entry.

## Building

Requires a completed et-platform build with packages installed to `/opt/et`. See [et-platform](https://github.com/aifoundry-org/et-platform) for setup instructions

```bash
cd ~/Documents/et-testdrive
cmake -B build -DCMAKE_PREFIX_PATH=/opt/et -Wno-dev
cmake --build build
```

This builds both the RISC-V device kernel (cross-compiled via ExternalProject) and the x86 host program in a single command.

## Running

```bash
./build/host/vecadd_host ./build/kernel/vecadd.elf
```

## Remarks

The ET-SoC-1 is a non cache choerent processosr. The kernel design reflects that: all writing working sets must be aligned to the cache boundery. The following works:

```c
for(int64_t i=0; i<workChunkSize;i++) {
    c[i+baseIdx] = a[i+baseIdx] + b[i+baseIdx];
}
```

but the does not

```c
for(int64_t i=threadId; i<totalSize;i+=numThreads) {
    c[i] = a[i] + b[i];
}
```
