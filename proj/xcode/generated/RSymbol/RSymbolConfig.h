// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_RSYMBOL_EXPORTS)
#    define RSYMBOL_API __declspec(dllexport)
#  else
#    define RSYMBOL_API __declspec(dllimport)
#  endif
#elif defined(CITRON_RSYMBOL_EXPORTS)
#  define RSYMBOL_API __attribute__((visibility("default")))
#else
#  define RSYMBOL_API
#endif
