#include "utf8_utils.h"
#include <cctype>
#include <unordered_map>
#include <algorithm>

namespace utf8 {

uint32_t next_codepoint(const char*& p, const char* end) {
    if (p >= end) return 0;
    unsigned char c = static_cast<unsigned char>(*p++);
    if (c < 0x80) {
        return c;
    } else if ((c >> 5) == 0x06) { // 2 bytes
        if (p >= end) return 0;
        unsigned char c2 = static_cast<unsigned char>(*p++);
        return ((c & 0x1F) << 6) | (c2 & 0x3F);
    } else if ((c >> 4) == 0x0E) { // 3 bytes
        if (p + 1 >= end) return 0;
        unsigned char c2 = static_cast<unsigned char>(*p++);
        unsigned char c3 = static_cast<unsigned char>(*p++);
        return ((c & 0x0F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F);
    } else if ((c >> 3) == 0x1E) { // 4 bytes
        if (p + 2 >= end) return 0;
        unsigned char c2 = static_cast<unsigned char>(*p++);
        unsigned char c3 = static_cast<unsigned char>(*p++);
        unsigned char c4 = static_cast<unsigned char>(*p++);
        return ((c & 0x07) << 18) | ((c2 & 0x3F) << 12) | ((c3 & 0x3F) << 6) | (c4 & 0x3F);
    }
    return 0xFFFD; // replacement char
}

std::string codepoint_to_utf8(uint32_t cp) {
    std::string out;
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x110000) {
        out.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
    return out;
}

std::string from_unicode(uint16_t unicode_val) {
    if (unicode_val == 0) return "";
    return codepoint_to_utf8(unicode_val);
}

size_t length(const std::string& str) {
    size_t count = 0;
    const char* p = str.data();
    const char* end = p + str.size();
    while (p < end) {
        next_codepoint(p, end);
        count++;
    }
    return count;
}

std::vector<std::string> split_chars(const std::string& str) {
    std::vector<std::string> result;
    const char* p = str.data();
    const char* end = p + str.size();
    while (p < end) {
        const char* prev = p;
        next_codepoint(p, end);
        result.emplace_back(prev, p - prev);
    }
    return result;
}

static uint32_t to_upper_cp(uint32_t cp) {
    if (cp >= 'a' && cp <= 'z') {
        return cp - ('a' - 'A');
    }
    // Latin-1 Supplement accented characters
    if (cp >= 0x00E0 && cp <= 0x00F6) { // à to ö
        return cp - 0x20;
    }
    if (cp >= 0x00F8 && cp <= 0x00FE) { // ø to þ
        return cp - 0x20;
    }
    if (cp == 0x00FF) return 0x0178; // ÿ -> Ÿ
    if (cp == 0x0153) return 0x0152; // œ -> Œ
    return cp;
}

static uint32_t to_lower_cp(uint32_t cp) {
    if (cp >= 'A' && cp <= 'Z') {
        return cp + ('a' - 'A');
    }
    if (cp >= 0x00C0 && cp <= 0x00D6) { // À to Ö
        return cp + 0x20;
    }
    if (cp >= 0x00D8 && cp <= 0x00DE) { // Ø to Þ
        return cp + 0x20;
    }
    if (cp == 0x0178) return 0x00FF; // Ÿ -> ÿ
    if (cp == 0x0152) return 0x0153; // Œ -> œ
    return cp;
}

static uint32_t fold_accent_cp(uint32_t cp) {
    cp = to_upper_cp(cp);
    // A variants: À, Á, Â, Ã, Ä, Å, Æ
    if (cp >= 0x00C0 && cp <= 0x00C5) return 'A';
    if (cp == 0x00C6) return 'A'; // Æ
    // C variants: Ç
    if (cp == 0x00C7) return 'C';
    // E variants: È, É, Ê, Ë
    if (cp >= 0x00C8 && cp <= 0x00CB) return 'E';
    // I variants: Ì, Í, Î, Ï
    if (cp >= 0x00CC && cp <= 0x00CF) return 'I';
    // N variants: Ñ
    if (cp == 0x00D1) return 'N';
    // O variants: Ò, Ó, Ô, Õ, Ö, Ø, Œ
    if (cp >= 0x00D2 && cp <= 0x00D6) return 'O';
    if (cp == 0x00D8 || cp == 0x0152) return 'O';
    // U variants: Ù, Ú, Û, Ü
    if (cp >= 0x00D9 && cp <= 0x00DC) return 'U';
    // Y variants: Ý, Ÿ
    if (cp == 0x00DD || cp == 0x0178) return 'Y';
    return cp;
}

std::string to_upper(const std::string& str) {
    std::string result;
    const char* p = str.data();
    const char* end = p + str.size();
    while (p < end) {
        uint32_t cp = next_codepoint(p, end);
        result += codepoint_to_utf8(to_upper_cp(cp));
    }
    return result;
}

std::string to_lower(const std::string& str) {
    std::string result;
    const char* p = str.data();
    const char* end = p + str.size();
    while (p < end) {
        uint32_t cp = next_codepoint(p, end);
        result += codepoint_to_utf8(to_lower_cp(cp));
    }
    return result;
}

std::string strip_accents(const std::string& str) {
    std::string result;
    const char* p = str.data();
    const char* end = p + str.size();
    while (p < end) {
        uint32_t cp = next_codepoint(p, end);
        result += codepoint_to_utf8(fold_accent_cp(cp));
    }
    return result;
}

bool is_alpha(const std::string& str) {
    if (str.empty()) return false;
    const char* p = str.data();
    const char* end = p + str.size();
    while (p < end) {
        uint32_t cp = next_codepoint(p, end);
        uint32_t folded = fold_accent_cp(cp);
        if (folded < 'A' || folded > 'Z') {
            return false;
        }
    }
    return true;
}

bool letters_match(const std::string& a, const std::string& b) {
    return strip_accents(a) == strip_accents(b);
}

bool letter_matches_secret(const std::string& secret_char, const std::string& guess) {
    return strip_accents(secret_char) == strip_accents(guess);
}

std::string trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

} // namespace utf8
