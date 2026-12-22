// @public
#pragma once

#if defined(CITRON_ESYMBOL_EXPORTS) || defined(ESYMBOL_EXPORTS)
    #if defined(_WIN32)
        #define ESYMBOL_API __declspec(dllexport)
    #else
        #define ESYMBOL_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define ESYMBOL_API __declspec(dllimport)
#else
    #define ESYMBOL_API
#endif
