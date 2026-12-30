#pragma once

// SSE2 è parte della base x64. La variante scalare resta compilabile su
// altre CPU e per i confronti numerici.
#if !defined(PARALLAX_FORCE_SCALAR) && (defined(__SSE2__) || defined(_M_X64))
 #include <emmintrin.h>
 #define PARALLAX_HAS_SSE2 1
#else
 #define PARALLAX_HAS_SSE2 0
#endif
