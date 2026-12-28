/*
 * ARM EABI 64-bit integer conversion helpers.
 *
 * The Motorola/MediaTek EGL blobs (libGLES_mali.so) reference
 * __aeabi_d2lz, __aeabi_f2lz and __aeabi_f2ulz, which bionic no longer
 * exports.  Algorithms are taken from compiler-rt
 * (external/compiler-rt/lib/builtins), double licensed MIT / Uni. of Illinois.
 */

#include <stdint.h>

static uint64_t fixunsdfdi(double a)
{
	if (a <= 0.0)
		return 0;
	uint32_t high = (uint32_t)(a / 4294967296.0);
	uint32_t low = (uint32_t)(a - (double)high * 4294967296.0);
	return ((uint64_t)high << 32) | low;
}

static uint64_t fixunssfdi(float a)
{
	if (a <= 0.0f)
		return 0;
	double da = a;
	uint32_t high = (uint32_t)(da / 4294967296.0);
	uint32_t low = (uint32_t)(da - (double)high * 4294967296.0);
	return ((uint64_t)high << 32) | low;
}

long long __aeabi_d2lz(double a)
{
	if (a < 0.0)
		return -(long long)fixunsdfdi(-a);
	return (long long)fixunsdfdi(a);
}

long long __aeabi_f2lz(float a)
{
	if (a < 0.0f)
		return -(long long)fixunssfdi(-a);
	return (long long)fixunssfdi(a);
}

unsigned long long __aeabi_f2ulz(float a)
{
	return fixunssfdi(a);
}

/*
 * android::CallStack(const char*, int32_t) / ~CallStack().
 *
 * The MTK EGL blob constructs a CallStack object only to dump a debug stack
 * trace.  A11 keeps these methods but with hidden visibility, so the blob's
 * references stay unresolved.  The blob calls no other CallStack methods
 * (only C1/D1 are undefined), so a no-op is safe.
 */
void _shim_callstack_ctor(void *thiz, const char *logtag, int ignoreDepth)
	__asm__("_ZN7android9CallStackC1EPKci");
void _shim_callstack_ctor(void *thiz, const char *logtag, int ignoreDepth)
{
	(void)thiz;
	(void)logtag;
	(void)ignoreDepth;
}

void _shim_callstack_dtor(void *thiz)
	__asm__("_ZN7android9CallStackD1Ev");
void _shim_callstack_dtor(void *thiz)
{
	(void)thiz;
}
