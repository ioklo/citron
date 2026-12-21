// @public
#pragma once

#if defined(_WIN32)
#  if defined(CITRON_SYNTAX_EXPORTS)
#    define SYNTAX_API __declspec(dllexport)
#  else
#    define SYNTAX_API __declspec(dllimport)
#  endif
#elif defined(CITRON_SYNTAX_EXPORTS)
#  define SYNTAX_API __attribute__((visibility("default")))
#else
#  define SYNTAX_API
#endif
