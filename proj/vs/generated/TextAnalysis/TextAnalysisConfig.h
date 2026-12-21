// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_TEXTANALYSIS_EXPORTS)
#    define TEXTANALYSIS_API __declspec(dllexport)
#  else
#    define TEXTANALYSIS_API __declspec(dllimport)
#  endif
#elif defined(CITRON_TEXTANALYSIS_EXPORTS)
#  define TEXTANALYSIS_API __attribute__((visibility("default")))
#else
#  define TEXTANALYSIS_API
#endif
