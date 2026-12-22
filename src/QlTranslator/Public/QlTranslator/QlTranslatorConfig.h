// @public
#pragma once

#if defined(CITRON_QLTRANSLATOR_EXPORTS) || defined(QLTRANSLATOR_EXPORTS)
    #if defined(_WIN32)
        #define QLTRANSLATOR_API __declspec(dllexport)
    #else
        #define QLTRANSLATOR_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define QLTRANSLATOR_API __declspec(dllimport)
#else
    #define QLTRANSLATOR_API
#endif
