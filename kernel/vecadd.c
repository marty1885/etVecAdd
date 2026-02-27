/*-------------------------------------------------------------------------
 * et-testdrive: Minimal Hello World device kernel
 *-------------------------------------------------------------------------*/

#include <stdint.h>
#include "etsoc/isa/hart.h"
#include "etsoc/common/utils.h"

#define VECTORIZE

// The same kernel struct declared on the host side
typedef struct {
    int64_t size;
    int64_t numThreads;
    int* a;
    int* b;
    int* c;
} KernelParameters;

int64_t entry_point(KernelParameters* params, void* env);
int64_t entry_point(KernelParameters* params, void* env)
{
    int64_t threadId = get_hart_id();
    int64_t workChunkSize = params->size / params->numThreads;
    int64_t baseIdx = workChunkSize * threadId;
    int* a = params->a;
    int* b = params->b;
    int* c = params->c;

#ifndef VECTORIZE
    // Due to the processor is not cache coherent. All writing
    // working sets must be aligned to cacheline bountery
    for(int64_t i=0; i<workChunkSize;i++) {
        c[i+baseIdx] = a[i+baseIdx] + b[i+baseIdx];
    }
#else
    // Set the mask register m0 to 0xFF (all 8 lanes active)
    // MOV.M.X moves an X register ORed with an 8-bit immediate into an M register.
    asm volatile ("mov.m.x m0, zero, 0xFF");

    // The vectorized verion of the loop. Only works if problem size is a multiple
    // of 8. Howeverm, because cache coherency the multiplier is 16 so it works out
    for (int64_t i=baseIdx; i <= baseIdx+workChunkSize - 8; i += 8) {
        asm volatile (
            "flq2    f0, 0(%0)\n\t"     // Unmasked 256-bit load from array a
            "flq2    f1, 0(%1)\n\t"     // Unmasked 256-bit load from array b
            "fadd.pi f2, f0, f1\n\t"    // Packed Integer Add (under control of m0)
            "fsq2    f2, 0(%2)\n\t"     // Unmasked 256-bit store to array c
            : // No output operands
            : "r"(a + i), "r"(b + i), "r"(c + i)
            : "f0", "f1", "f2", "memory"
        );
    }
#endif

    return 0;
}
