#pragma once

/* Needed because bare '_Pragma' does not accept separated string literals. */
#define PAK_TEST_PRAGMA_IMPL(X) _Pragma(#X)

/* If we are on a GCC compiler. */
#if defined(__GNUC__) and not defined(__clang__)

#define PAK_TEST_PUSH_IGNORE_GCC_DIAGNOSTIC(diag) \
    _Pragma("GCC diagnostic push") \
    PAK_TEST_PRAGMA_IMPL(GCC diagnostic ignored #diag)

#else

#define PAK_TEST_PUSH_IGNORE_GCC_DIAGNOSTIC(...)

#endif
