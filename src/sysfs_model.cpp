#include "sysfs_model.hpp"

namespace sysfs_model {
namespace {
std::size_t length_of(const char* text) {
    if (text == nullptr)
        return 0;

    std::size_t length = 0;

    while (text[length] != '\0') {
        ++length;
    }

    return length;
}

bool copy_range(const char* begin, const char* end, char* out, std::size_t capacity) {
    const std::size_t length = static_cast<std::size_t>(end - begin);

    if (capacity == 0 || length + 1 > capacity)
        return false;

    for (std::size_t i = 0; i < length; ++i) {
        out[i] = begin[i];
    }

    out[length] = '\0';

    return true;
}

bool equal_range(const char* begin, const char* end, const char* text) {
    const std::size_t length = static_cast<std::size_t>(end - begin);

    if (length != length_of(text))
        return false;

    for (std::size_t i = 0; i < length; ++i) {
        if (begin[i] != text[i])
            return false;
    }

    return true;
}

bool decimal(value_kind kind, const char* text, std::size_t length, std::uint64_t& value) {
    if (length == 0)
        return false;

    std::uint64_t result = 0;

    for (std::size_t i = 0; i < length; ++i) {
        if (text[i] < '0' || text[i] > '9')
            return false;

        const std::uint64_t digit = static_cast<std::uint64_t>(text[i] - '0');

        if (result > (~std::uint64_t{0} - digit) / 10)
            return false;

        result = result * 10 + digit;
    }

    if (kind == value_kind::u32 && result > 0xffffffffull)
        return false;

    value = result;

    return true;
}
} // namespace

bool dotted_path(const char* path, char* out, std::size_t capacity) {
    if (path == nullptr || out == nullptr || capacity == 0)
        return false;

    const char* cursor = path;

    if (*cursor == '/')
        ++cursor;

    std::size_t used = 0;

    bool previous_separator = true;

    for (; *cursor != '\0'; ++cursor) {
        const char input = *cursor;
        if (input == '/') {
            if (previous_separator)
                return false;

            if (used + 1 >= capacity)
                return false;

            out[used++] = '.';
            previous_separator = true;

            continue;
        }

        if (input == '.')
            return false;

        if (used + 1 >= capacity)
            return false;

        out[used++] = input;
        previous_separator = false;
    }

    if (previous_separator && used != 0)
        return false;

    out[used] = '\0';

    return used != 0;
}

bool child_name(const char* dotted, const char* directory, char* out, std::size_t capacity,
                bool& directory_child) {
    if (dotted == nullptr || directory == nullptr || out == nullptr || capacity == 0)
        return false;

    const char* path = dotted;

    if (directory[0] == '/') {
        if (directory[1] != '\0') {
            const std::size_t directory_length = length_of(directory) - 1;

            if (length_of(path) <= directory_length ||
                !equal_range(path, path + directory_length, directory + 1) ||
                path[directory_length] != '.')
                return false;

            path += directory_length + 1;
        }
    } else {
        return false;
    }

    const char* separator = path;

    while (*separator != '\0' && *separator != '.') {
        ++separator;
    }

    if (!copy_range(path, separator, out, capacity))
        return false;

    directory_child = *separator == '.';

    return *path != '\0';
}

bool format_scalar(value_kind kind, std::uint64_t value, char* out, std::size_t capacity,
                   std::size_t& length) {
    if (out == nullptr || capacity == 0 || kind == value_kind::string)
        return false;

    if (kind == value_kind::boolean)
        value = value == 0 ? 0 : 1;

    char reverse[32]{};

    std::size_t used = 0;

    do {
        reverse[used++] = static_cast<char>('0' + value % 10);
        value /= 10;
    } while (value != 0 && used < sizeof reverse);

    if (used + 1 > capacity)
        return false;

    for (std::size_t i = 0; i < used; ++i) {
        out[i] = reverse[used - i - 1];
    }

    out[used] = '\0';
    length = used;

    return true;
}

bool parse_scalar(value_kind kind, const char* text, std::size_t length, std::uint64_t& value) {
    if (kind == value_kind::boolean) {
        if ((length == 1 && text[0] == '0') ||
            (length == 5 && text[0] == 'f' && text[1] == 'a' && text[2] == 'l' && text[3] == 's' &&
             text[4] == 'e')) {
            value = 0;

            return true;
        }

        if ((length == 1 && text[0] == '1') ||
            (length == 4 && text[0] == 't' && text[1] == 'r' && text[2] == 'u' && text[3] == 'e')) {
            value = 1;

            return true;
        }

        return false;
    }

    return decimal(kind, text, length, value);
}

bool access_allowed(std::uint16_t mode, std::uint32_t owner, std::uint32_t group,
                    std::uint32_t caller_uid, std::uint32_t caller_gid, bool write) {
    if (caller_uid == 0)
        return true;

    std::uint16_t bits = 0;

    if (caller_uid == owner)
        bits = static_cast<std::uint16_t>((mode >> 6) & 7);
    else if (caller_gid == group)
        bits = static_cast<std::uint16_t>((mode >> 3) & 7);
    else
        bits = static_cast<std::uint16_t>(mode & 7);

    return (bits & (write ? 2 : 4)) != 0;
}
} // namespace sysfs_model
