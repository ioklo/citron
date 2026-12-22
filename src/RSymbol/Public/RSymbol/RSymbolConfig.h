// @public
#pragma once

#if defined(CITRON_RSYMBOL_EXPORTS) || defined(RSYMBOL_EXPORTS)
    #if defined(_WIN32)
        #define RSYMBOL_API __declspec(dllexport)
    #else
        #define RSYMBOL_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define RSYMBOL_API __declspec(dllimport)
#else
    #define RSYMBOL_API
#endif
