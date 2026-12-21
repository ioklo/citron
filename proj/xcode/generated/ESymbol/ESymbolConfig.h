// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_ESYMBOL_EXPORTS)
#    define ESYMBOL_API __declspec(dllexport)
#  else
#    define ESYMBOL_API __declspec(dllimport)
#  endif
#elif defined(CITRON_ESYMBOL_EXPORTS)
#  define ESYMBOL_API __attribute__((visibility("default")))
#else
#  define ESYMBOL_API
#endif
