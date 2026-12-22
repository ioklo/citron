// @public
#pragma once

#if defined(CITRON_MIR_EXPORTS) || defined(MIR_EXPORTS)
    #if defined(_WIN32)
        #define MIR_API __declspec(dllexport)
    #else
        #define MIR_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define MIR_API __declspec(dllimport)
#else
    #define MIR_API
#endif
