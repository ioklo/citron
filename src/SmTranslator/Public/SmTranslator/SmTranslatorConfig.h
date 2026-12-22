// @public
#pragma once

#if defined(CITRON_SMTRANSLATOR_EXPORTS) || defined(SMTRANSLATOR_EXPORTS)
    #if defined(_WIN32)
        #define SMTRANSLATOR_API __declspec(dllexport)
    #else
        #define SMTRANSLATOR_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define SMTRANSLATOR_API __declspec(dllimport)
#else
    #define SMTRANSLATOR_API
#endif
