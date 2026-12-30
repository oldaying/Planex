/*
 * alloc_passthrough.c — the coverage union's link-time companion
 * (ADR-0122). The union's kernel objects are compiled with the
 * allocation seam (malloc -> fault_malloc &c.) so that the fault
 * battery's counts and every other asset's counts share ONE object
 * set — two builds of the same source with different call names have
 * different control-flow graphs, and gcov cannot merge them
 * (cfg_checksum mismatch). An asset that injects nothing links the
 * seam to the allocator it names; the fault battery links it to its
 * own wrappers. Compiled without the seam (see COV_CC_PLAIN): with
 * the seam in force here, fault_malloc would call itself.
 */
#include <stdlib.h>

void *fault_malloc(size_t n)  { return malloc(n); }
void *fault_calloc(size_t a, size_t b) { return calloc(a, b); }
void *fault_realloc(void *p, size_t n) { return realloc(p, n); }
