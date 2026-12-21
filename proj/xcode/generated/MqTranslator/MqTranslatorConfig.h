// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_MQTRANSLATOR_EXPORTS)
#    define MQTRANSLATOR_API __declspec(dllexport)
#  else
#    define MQTRANSLATOR_API __declspec(dllimport)
#  endif
#elif defined(CITRON_MQTRANSLATOR_EXPORTS)
#  define MQTRANSLATOR_API __attribute__((visibility("default")))
#else
#  define MQTRANSLATOR_API
#endif
