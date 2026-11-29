/*
 * msvc_compat.h - force-included into every source file by the Visual Studio
 * project (C/C++ > Advanced > Forced Include File).
 *
 * Maps the few GCC-only constructs used by ogg-winmm onto MSVC equivalents
 * so the upstream sources can be built unchanged (apart from one
 * __declspec(align) line in player.c). Has no effect under GCC or clang-cl.
 */
#ifndef OGG_WINMM_MSVC_COMPAT_H
#define OGG_WINMM_MSVC_COMPAT_H

#if defined(_MSC_VER) && !defined(__clang__)

#include <intrin.h>
#pragma intrinsic(_ReturnAddress)

/* GCC attributes (only "aligned" is used; handled by __declspec in player.c) */
#ifndef __attribute__
#define __attribute__(x)
#endif

/* stubs.c uses this to find which module called waveOutWrite */
#define __builtin_return_address(level) _ReturnAddress()

#endif /* _MSC_VER && !__clang__ */

#endif /* OGG_WINMM_MSVC_COMPAT_H */
