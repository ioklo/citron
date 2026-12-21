// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_LOGGING_EXPORTS)
#    define LOGGING_API __declspec(dllexport)
#  else
#    define LOGGING_API __declspec(dllimport)
#  endif
#elif defined(CITRON_LOGGING_EXPORTS)
#  define LOGGING_API __attribute__((visibility("default")))
#else
#  define LOGGING_API
#endif
