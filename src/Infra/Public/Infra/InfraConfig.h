// @public
#pragma once

#if defined(CITRON_INFRA_EXPORTS) || defined(INFRA_EXPORTS)
    #if defined(_WIN32)
        #define INFRA_API __declspec(dllexport)
    #else
        #define INFRA_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define INFRA_API __declspec(dllimport)
#else
    #define INFRA_API
#endif
