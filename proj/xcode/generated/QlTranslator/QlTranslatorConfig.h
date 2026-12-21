// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_QLTRANSLATOR_EXPORTS)
#    define QLTRANSLATOR_API __declspec(dllexport)
#  else
#    define QLTRANSLATOR_API __declspec(dllimport)
#  endif
#elif defined(CITRON_QLTRANSLATOR_EXPORTS)
#  define QLTRANSLATOR_API __attribute__((visibility("default")))
#else
#  define QLTRANSLATOR_API
#endif
