// @public
#pragma once

#if defined(CITRON_TEXTANALYSIS_EXPORTS) || defined(TEXTANALYSIS_EXPORTS)
    #if defined(_WIN32)
        #define TEXTANALYSIS_API __declspec(dllexport)
    #else
        #define TEXTANALYSIS_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define TEXTANALYSIS_API __declspec(dllimport)
#else
    #define TEXTANALYSIS_API
#endif
