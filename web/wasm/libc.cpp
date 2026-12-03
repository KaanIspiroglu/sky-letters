// Tiny libc for the freestanding WebAssembly build (no Emscripten needed).
#include <stdarg.h>
#include <stddef.h>

#include "shim/stdio.h"
#include "shim/string.h"

extern "C" {

void* memset(void* d, int c, size_t n) {
  unsigned char* p = (unsigned char*)d;
  while (n--) *p++ = (unsigned char)c;
  return d;
}

void* memcpy(void* d, const void* s, size_t n) {
  unsigned char* a = (unsigned char*)d;
  const unsigned char* b = (const unsigned char*)s;
  while (n--) *a++ = *b++;
  return d;
}

void* memmove(void* d, const void* s, size_t n) {
  unsigned char* a = (unsigned char*)d;
  const unsigned char* b = (const unsigned char*)s;
  if (a < b) {
    while (n--) *a++ = *b++;
  } else {
    a += n;
    b += n;
    while (n--) *--a = *--b;
  }
  return d;
}

int memcmp(const void* x, const void* y, size_t n) {
  const unsigned char* a = (const unsigned char*)x;
  const unsigned char* b = (const unsigned char*)y;
  for (; n; n--, a++, b++)
    if (*a != *b) return *a - *b;
  return 0;
}

size_t strlen(const char* s) {
  size_t n = 0;
  while (s[n]) n++;
  return n;
}

char* strncpy(char* d, const char* s, size_t n) {
  size_t i = 0;
  for (; i < n && s[i]; i++) d[i] = s[i];
  for (; i < n; i++) d[i] = 0;
  return d;
}

// Called by the compiler for pure virtual calls; should never happen.
void __cxa_pure_virtual() { __builtin_trap(); }

// Static destructors never run in a web page, so registering them is a no-op.
int __cxa_atexit(void (*)(void*), void*, void*) { return 0; }
void* __dso_handle = nullptr;

}  // extern "C"

// Nothing is heap-allocated; these only exist for virtual destructors.
void operator delete(void*) noexcept {}
void operator delete(void*, unsigned long) noexcept {}

extern "C" {

struct Out {
  char* buf;
  size_t size, len;
  void put(char c) {
    if (len + 1 < size) buf[len] = c;
    len++;
  }
};

static void putNum(Out& o, unsigned long v, bool neg, int width, bool left) {
  char tmp[24];
  int n = 0;
  do {
    tmp[n++] = (char)('0' + v % 10);
    v /= 10;
  } while (v);
  if (neg) tmp[n++] = '-';
  int pad = width > n ? width - n : 0;
  if (!left)
    while (pad-- > 0) o.put(' ');
  while (n) o.put(tmp[--n]);
  if (left)
    while (pad-- > 0) o.put(' ');
}

int vsnprintf(char* buf, size_t size, const char* fmt, va_list ap) {
  Out o{buf, size, 0};
  for (const char* p = fmt; *p; p++) {
    if (*p != '%') {
      o.put(*p);
      continue;
    }
    p++;
    bool left = false;
    if (*p == '-') {
      left = true;
      p++;
    }
    int width = 0;
    while (*p >= '0' && *p <= '9') width = width * 10 + (*p++ - '0');
    bool isLong = false;
    if (*p == 'l') {
      isLong = true;
      p++;
    }
    switch (*p) {
      case 'd':
      case 'i': {
        long v = isLong ? va_arg(ap, long) : va_arg(ap, int);
        putNum(o, v < 0 ? (unsigned long)(-v) : (unsigned long)v, v < 0, width, left);
        break;
      }
      case 'u': {
        unsigned long v = isLong ? va_arg(ap, unsigned long) : va_arg(ap, unsigned);
        putNum(o, v, false, width, left);
        break;
      }
      case 's': {
        const char* s = va_arg(ap, const char*);
        if (!s) s = "(null)";
        int n = (int)strlen(s);
        int pad = width > n ? width - n : 0;
        if (!left)
          while (pad-- > 0) o.put(' ');
        while (*s) o.put(*s++);
        if (left)
          while (pad-- > 0) o.put(' ');
        break;
      }
      case 'c': o.put((char)va_arg(ap, int)); break;
      case '%': o.put('%'); break;
      case 0: p--; break;
      default:
        o.put('%');
        o.put(*p);
    }
  }
  if (size) buf[o.len < size ? o.len : size - 1] = 0;
  return (int)o.len;
}

int snprintf(char* buf, size_t size, const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(buf, size, fmt, ap);
  va_end(ap);
  return n;
}

}  // extern "C"
