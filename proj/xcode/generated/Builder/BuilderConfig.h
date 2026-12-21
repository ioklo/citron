// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_BUILDER_EXPORTS)
#    define BUILDER_API __declspec(dllexport)
#  else
#    define BUILDER_API __declspec(dllimport)
#  endif
#elif defined(CITRON_BUILDER_EXPORTS)
#  define BUILDER_API __attribute__((visibility("default")))
#else
#  define BUILDER_API
#endif
