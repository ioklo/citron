// @public
#pragma once

#if defined(CITRON_LOGGING_EXPORTS) || defined(LOGGING_EXPORTS)
    #if defined(_WIN32)
        #define LOGGING_API __declspec(dllexport)
    #else
        #define LOGGING_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define LOGGING_API __declspec(dllimport)
#else
    #define LOGGING_API
#endif
