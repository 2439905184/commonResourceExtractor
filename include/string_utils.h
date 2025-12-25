// string_utils.h
#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include <string>
#include <algorithm>

namespace string_utils {
    bool endsWith(const std::string& str, const std::string& suffix);
    bool endsWithIgnoreCase(const std::string& str, const std::string& suffix);
    bool hasExtension(const std::string& filename, const std::string& extension);
}

#endif