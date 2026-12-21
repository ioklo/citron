// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_QEVALUATOR_EXPORTS)
#    define QEVALUATOR_API __declspec(dllexport)
#  else
#    define QEVALUATOR_API __declspec(dllimport)
#  endif
#elif defined(CITRON_QEVALUATOR_EXPORTS)
#  define QEVALUATOR_API __attribute__((visibility("default")))
#else
#  define QEVALUATOR_API
#endif
