#ifndef UTF8_UTILS_H
#define UTF8_UTILS_H

#include <string>
#include <vector>
#include <cstdint>

namespace utf8 {

// Returns the number of Unicode codepoints in a UTF-8 string
size_t length(const std::string& str);

// Splits a UTF-8 string into a vector of individual codepoint strings (glyphs)
std::vector<std::string> split_chars(const std::string& str);

// Converts a UTF-8 string to uppercase, including accented French characters
std::string to_upper(const std::string& str);

// Converts a UTF-8 string to lowercase, including accented French characters
std::string to_lower(const std::string& str);

// Folds accents for Hangman comparison (e.g. É, È, Ê, Ë -> E; À, Â -> A; Ç -> C; etc.)
std::string strip_accents(const std::string& str);

// Checks if the UTF-8 string contains only alphabetic letters (including French accented letters)
bool is_alpha(const std::string& str);

// Checks if two UTF-8 letters match in Hangman (case-insensitive and accent-folded)
bool letters_match(const std::string& a, const std::string& b);

// Checks if a guessed letter matches a character in the secret word
bool letter_matches_secret(const std::string& secret_char, const std::string& guess);

// Converts a UCS-2 / UTF-16 code (such as from SDL_keysym.unicode) to UTF-8 string
std::string from_unicode(uint16_t unicode_val);

// Encodes a single Unicode codepoint into a UTF-8 string
std::string codepoint_to_utf8(uint32_t cp);

// Decodes the next codepoint from a UTF-8 buffer and advances the pointer
uint32_t next_codepoint(const char*& p, const char* end);

// Trims whitespace and newlines from both ends of a UTF-8 string
std::string trim(const std::string& str);

} // namespace utf8

#endif // UTF8_UTILS_H
