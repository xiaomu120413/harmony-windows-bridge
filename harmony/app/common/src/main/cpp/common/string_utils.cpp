#include "common/string_utils.h"

#include "common/net_utils.h"

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <sstream>
#include <sys/stat.h>

namespace rdp_bridge {

bool IsAutoResolution(const std::string& value)
{
    const std::string normalized = ToLowerAscii(TrimAscii(value));
    return normalized.empty() || normalized == "auto" || normalized == "window";
}

std::string ToLowerAscii(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

std::string TrimAscii(const std::string& value)
{
    size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }

    size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }
    return value.substr(start, end - start);
}

std::string JoinPath(const std::string& base, const std::string& child)
{
    if (base.empty()) {
        return child;
    }
    if (child.empty()) {
        return base;
    }
    if (base.back() == '/') {
        return base + child;
    }
    return base + "/" + child;
}

bool EnsureDirectory(const std::string& path, std::string& error)
{
    if (path.empty()) {
        error = "empty directory path";
        return false;
    }
    std::string current;
    size_t index = 0;
    if (path[0] == '/') {
        current = "/";
        index = 1;
    }
    while (index <= path.size()) {
        const size_t next = path.find('/', index);
        const std::string part = path.substr(index, next == std::string::npos ? std::string::npos : next - index);
        if (!part.empty()) {
            if (!current.empty() && current.back() != '/') {
                current += "/";
            }
            current += part;
            if (mkdir(current.c_str(), 0700) != 0 && errno != EEXIST) {
                error = "mkdir " + current + " failed: " + SystemErrorMessage(errno);
                return false;
            }
        }
        if (next == std::string::npos) {
            break;
        }
        index = next + 1;
    }
    return true;
}

std::string Hex32(uint32_t value)
{
    std::ostringstream stream;
    stream << "0x" << std::hex << std::uppercase << std::setw(8) << std::setfill('0') << value;
    return stream.str();
}

std::string SafeCString(const char* value)
{
    return value == nullptr ? "" : value;
}

} // namespace rdp_bridge
