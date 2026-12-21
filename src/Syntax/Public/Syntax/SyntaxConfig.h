// @public
#pragma once

#if defined(_MSC_VER)
    #if defined(SYNTAX_EXPORTS)
        #define SYNTAX_API __declspec(dllexport)
    #else
        #define SYNTAX_API __declspec(dllimport)
    #endif
#elif defined(__GNUC__) || defined(__clang__)
    #if defined(SYNTAX_EXPORTS)
        #define SYNTAX_API __attribute__((visibility ("default")))
    #else
        #define SYNTAX_API
    #endif
#endif