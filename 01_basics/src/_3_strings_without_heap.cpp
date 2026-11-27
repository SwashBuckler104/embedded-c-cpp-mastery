// 01_basics / _3_strings_without_heap
// Java equivalent: StringTest.java, StringBuilderTest.java, CharTest.java
//
// java.lang.String allocates on the heap. Most firmware avoids the heap, so
// std::string is usually off-limits. Instead we use:
//   - fixed char buffers + snprintf      (like StringBuilder, but bounded)
//   - std::string_view                  (a read-only window, never allocates)
//   - std::from_chars / std::to_chars    (like Integer.parseInt / toString)

#include <array>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string_view>

#include "emb/check.hpp"

// Parse an AT-style command response like "+TEMP:23" -> 23. Returns false on error.
bool parse_temperature(std::string_view line, int& out) {
    constexpr std::string_view prefix = "+TEMP:";
    // >>> SOLUTION: check prefix with starts_with, then std::from_chars on the rest
    if (!line.starts_with(prefix)) {
        return false;
    }
    const std::string_view digits = line.substr(prefix.size());
    const auto result = std::from_chars(digits.data(), digits.data() + digits.size(), out);
    return result.ec == std::errc{} && result.ptr == digits.data() + digits.size();
    // <<< SOLUTION
}

// Keep only letters, like the Java exercise "hdn   % hshd ^ 89" -> "hdnhshd".
// Writes into `out` (capacity N) and always null-terminates. Returns length.
template <std::size_t N>
std::size_t keep_alpha(std::string_view in, std::array<char, N>& out) {
    // >>> SOLUTION: copy alphabetic chars while leaving room for '\0'
    std::size_t len = 0;
    for (char c : in) {
        if (len + 1 >= N) {
            break;
        }
        if (std::isalpha(static_cast<unsigned char>(c)) != 0) {
            out[len++] = c;
        }
    }
    out[len] = '\0';
    return len;
    // <<< SOLUTION
}

// Split "a,b,c" without allocating: calls `fn` with each token view.
template <typename Fn>
void split(std::string_view s, char delim, Fn fn) {
    std::size_t start = 0;
    while (start <= s.size()) {
        const std::size_t end = s.find(delim, start);
        if (end == std::string_view::npos) {
            fn(s.substr(start));
            return;
        }
        fn(s.substr(start, end - start));
        start = end + 1;
    }
}

int main() {
    int t = 0;
    EMB_CHECK(parse_temperature("+TEMP:23", t) && t == 23);
    EMB_CHECK(parse_temperature("+TEMP:-5", t) && t == -5);
    EMB_CHECK(!parse_temperature("+TEMP:2x", t));
    EMB_CHECK(!parse_temperature("+HUM:40", t));

    std::array<char, 16> buf{};
    const auto n = keep_alpha("hdn   % hshd ^ 89", buf);
    EMB_CHECK(n == 7);
    EMB_CHECK(std::strcmp(buf.data(), "hdnhshd") == 0);

    // Bounded "StringBuilder": snprintf never writes past the buffer.
    std::array<char, 32> line{};
    const int written = std::snprintf(line.data(), line.size(), "V=%u.%02u T=%d", 3U, 30U, 25);
    EMB_CHECK(written == 11);  // chars written, excluding the '\0'
    EMB_CHECK(std::string_view(line.data()) == "V=3.30 T=25");

    // Integer -> text without heap (Integer.toString equivalent).
    std::array<char, 12> num{};
    const auto res = std::to_chars(num.data(), num.data() + num.size(), uint32_t{4096});
    EMB_CHECK(std::string_view(num.data(), static_cast<std::size_t>(res.ptr - num.data())) == "4096");

    int tokens = 0;
    split("GPS,12.97,77.59,OK", ',', [&tokens](std::string_view tok) {
        std::printf("token: %.*s\n", static_cast<int>(tok.size()), tok.data());
        ++tokens;
    });
    EMB_CHECK(tokens == 4);

    return emb::report("01_basics/_3_strings_without_heap");
}
