// @public
#pragma once

#if defined(CITRON_QIR_EXPORTS) || defined(QIR_EXPORTS)
    #if defined(_WIN32)
        #define QIR_API __declspec(dllexport)
    #else
        #define QIR_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define QIR_API __declspec(dllimport)
#else
    #define QIR_API
#endif
