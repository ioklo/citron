// @public
#pragma once

#if defined(CITRON_MQTRANSLATOR_EXPORTS) || defined(MQTRANSLATOR_EXPORTS)
    #if defined(_WIN32)
        #define MQTRANSLATOR_API __declspec(dllexport)
    #else
        #define MQTRANSLATOR_API __attribute__((visibility("default")))
    #endif
#elif defined(_WIN32)
    #define MQTRANSLATOR_API __declspec(dllimport)
#else
    #define MQTRANSLATOR_API
#endif
