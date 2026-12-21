// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_QIR_EXPORTS)
#    define QIR_API __declspec(dllexport)
#  else
#    define QIR_API __declspec(dllimport)
#  endif
#elif defined(CITRON_QIR_EXPORTS)
#  define QIR_API __attribute__((visibility("default")))
#else
#  define QIR_API
#endif
