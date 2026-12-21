// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_INFRA_EXPORTS)
#    define INFRA_API __declspec(dllexport)
#  else
#    define INFRA_API __declspec(dllimport)
#  endif
#elif defined(CITRON_INFRA_EXPORTS)
#  define INFRA_API __attribute__((visibility("default")))
#else
#  define INFRA_API
#endif
