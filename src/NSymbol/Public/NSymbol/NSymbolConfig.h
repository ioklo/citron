// @public
#pragma once

#if defined(CITRON_NSYMBOL_EXPORTS) || defined(NSYMBOL_EXPORTS)
    #if defined(_WIN32)
        #define NSYMBOL_API __declspec(dllexport)
    #else
        #define NSYMBOL_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define NSYMBOL_API __declspec(dllimport)
#else
    #define NSYMBOL_API
#endif
