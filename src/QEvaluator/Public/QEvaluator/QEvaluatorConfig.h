// @public
#pragma once

#if defined(CITRON_QEVALUATOR_EXPORTS) || defined(QEVALUATOR_EXPORTS)
    #if defined(_WIN32)
        #define QEVALUATOR_API __declspec(dllexport)
    #else
        #define QEVALUATOR_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define QEVALUATOR_API __declspec(dllimport)
#else
    #define QEVALUATOR_API
#endif
