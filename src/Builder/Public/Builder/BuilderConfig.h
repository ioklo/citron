// @public
#pragma once

#if defined(CITRON_BUILDER_EXPORTS) || defined(BUILDER_EXPORTS) || defined(BUILDER_EXPORT)
    #if defined(_WIN32)
        #define BUILDER_API __declspec(dllexport)
    #else
        #define BUILDER_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define BUILDER_API __declspec(dllimport)
#else
    #define BUILDER_API
#endif
