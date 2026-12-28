#ifndef VICRA_EXPORTS_H
#define VICRA_EXPORTS_H
#include <stddef.h>
#include <stdint.h>
/* Firmware functions and data that games may use, in ABI order. */
extern const uintptr_t host_services[];
extern const size_t host_services_bytes;
#endif
