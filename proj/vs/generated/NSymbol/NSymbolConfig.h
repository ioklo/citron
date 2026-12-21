// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_NSYMBOL_EXPORTS)
#    define NSYMBOL_API __declspec(dllexport)
#  else
#    define NSYMBOL_API __declspec(dllimport)
#  endif
#elif defined(CITRON_NSYMBOL_EXPORTS)
#  define NSYMBOL_API __attribute__((visibility("default")))
#else
#  define NSYMBOL_API
#endif
