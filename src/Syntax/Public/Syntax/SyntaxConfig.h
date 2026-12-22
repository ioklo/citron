// @public
#pragma once

#if defined(CITRON_SYNTAX_EXPORTS) || defined(SYNTAX_EXPORTS)
    #if defined(_WIN32)
        #define SYNTAX_API __declspec(dllexport)
    #else
        #define SYNTAX_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define SYNTAX_API __declspec(dllimport)
#else
    #define SYNTAX_API
#endif
