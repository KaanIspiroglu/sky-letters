#pragma once
// Minimal snprintf: supports %d %i %u %ld %lu %s %c %% with optional '-' flag and width.
#include <stdarg.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
int vsnprintf(char* buf, size_t size, const char* fmt, va_list ap);
int snprintf(char* buf, size_t size, const char* fmt, ...);
#ifdef __cplusplus
}
#endif
