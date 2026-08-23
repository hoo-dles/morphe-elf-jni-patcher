/**
 * Copyright 2026 Hoo-dles
 * https://github.com/hoo-dles/morphe-elf-jni-patcher
 */

#include <cstdio>

#if defined(__ANDROID__) && __ANDROID_API__ < 28
extern "C"
{
    // Expose fwrite_unlocked C symbol so libspdlogd.a can link against it on API < 28
    size_t fwrite_unlocked(const void *ptr, size_t size, size_t n, FILE *stream)
    {
        return fwrite(ptr, size, n, stream);
    }
}
#endif