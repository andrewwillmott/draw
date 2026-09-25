//
// Defs.hpp
//
// shared definitions (shims for HL3)
//

#ifndef DD_DEFS_H
#define DD_DEFS_H

#include <vector>
#include <string>
#include <stdarg.h>

#define HL_ASSERT(X)
#define HL_ASSERT_F(...)
#define HL_SIZE(X) (sizeof(X) / sizeof(X[0]))
#define HL_MOVE(...) static_cast<decltype(__VA_ARGS__)&&>(__VA_ARGS__)

namespace DD
{
    template<typename T> using Array = std::vector<T>;
    typedef std::string String;
    template <typename T> inline int size_i(const T& container) { return (int) container.size(); }

    inline int VFormat(DD::String* s, const char* format, va_list args)
    {
        va_list argsCopy;
        va_copy(argsCopy, args);

        char bufferStack[1024];
        int length = vsnprintf(bufferStack, HL_SIZE(bufferStack), format, args);

        if (length <= 0)
            s->clear();
        else if (length < int(HL_SIZE(bufferStack)))      // length does not include terminator, so <
            s->assign(bufferStack);
        else
        {
            s->resize(length);
            length = vsnprintf(&s->front(), length + 1, format, argsCopy);
        }

        return length;
    }
}

#endif