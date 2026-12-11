// Differential checks: two implementations, identical byte streams and options.
#define DP_NO_GLOBAL_USING
#define DP_NO_GLOBAL_ALIASES
#include "dpcalls.h"
#include "dpcalls_C.h"
#include <cassert>
#include <cstdint>
#include <memory>

namespace {
struct Encoding {
    dp::Charset cpp;
    dp_charset c;
};

const Encoding encodings[] = {
    {dp::cs_utf8(), dp_cs_utf8()},
    {dp::cs_utf16le(), dp_cs_utf16le()},
    {dp::cs_utf16be(), dp_cs_utf16be()},
    {dp::cs_utf32le(), dp_cs_utf32le()},
    {dp::cs_utf32be(), dp_cs_utf32be()},
    {dp::cs_cp1251(), dp_cs_cp1251()},
    {dp::cs_cp866(), dp_cs_cp866()},
    {dp::cs_koi8r(), dp_cs_koi8r()},
    {dp::cs_latin1(), dp_cs_latin1()},
    {dp::cs_auto(), dp_cs_auto()},
};

void compare_encoding(const std::string& bytes, const Encoding& encoding)
{
    const std::u32string cpp = dp::decode(bytes, encoding.cpp);
    dp_u32 c = dp_decode(bytes.data(), bytes.size(), encoding.c);
    assert(c.n == cpp.size());
    for (std::size_t i = 0; i < cpp.size(); ++i)
        assert(c.p[i] == cpp[i]);

    for (int bom = 0; bom <= 1; ++bom) {
        const std::string expected = dp::encode(cpp, encoding.cpp, bom != 0);
        dp_bytes actual = dp_encode(&c, encoding.c, bom);
        assert(actual.n == expected.size());
        assert(actual.n == 0 || std::memcmp(actual.p, expected.data(), actual.n) == 0);
        dp_bytes_free(&actual);
    }
    dp_u32_free(&c);
}

void compare_json(const std::string& bytes, const Encoding& encoding, bool relaxed)
{
    dp::JsonError cpp_error;
    dp_json_error c_error;
    const dp::JsonOptions cpp_options = relaxed ? dp::JsonOptions::relaxed() : dp::JsonOptions();
    const dp_json_options c_options = relaxed ? dp_json_options_relaxed() : dp_json_options_default();
    const dp::Json cpp = dp::json_parse_bytes(bytes, encoding.cpp, &cpp_error, cpp_options);
    std::unique_ptr<dp_json, decltype(&dp_json_free)> c(
        dp_json_parse_bytes(bytes.data(), bytes.size(), encoding.c, &c_error, &c_options),
        dp_json_free);
    assert(cpp_error.ok == (c_error.ok != 0));
    assert(cpp_error.ok == (c.get() != nullptr));
    if (!cpp_error.ok) {
        assert(cpp_error.line == c_error.line);
        assert(cpp_error.column == c_error.column);
        assert(cpp_error.offset == c_error.offset);
        return;
    }
    for (int indent : {0, 2}) {
        for (int ascii : {0, 1}) {
            std::unique_ptr<char, decltype(&dp_free)> actual(dp_json_dump(c.get(), indent, ascii), dp_free);
            assert(cpp.dump(indent, ascii != 0) == actual.get());
        }
    }
}
} // namespace

int main()
{
    std::string all;
    for (unsigned i = 0; i < 256; ++i)
        all += static_cast<char>(static_cast<unsigned char>(i));
    std::uint32_t seed = 0x12345678u;
    for (const Encoding& encoding : encodings) {
        compare_encoding("", encoding);
        compare_encoding(all, encoding);
        for (unsigned i = 0; i < 256; ++i) {
            std::string sample;
            for (unsigned j = 0; j < i % 65; ++j) {
                seed = seed * 1664525u + 1013904223u;
                sample += static_cast<char>(static_cast<unsigned char>(seed >> 24));
            }
            compare_encoding(sample, encoding);
        }
    }

    const std::string documents[] = {
        "null", "[true,false,0,-1,1.25,9007199254740993]",
        "{\"ключ\":\"Привет\",\"emoji\":\"\\ud83d\\ude00\",\"zero\":\"\\u0000\"}",
        "{\"dup\":1,\"dup\":2,\"empty\":[]}",
        "/* comment */ [1,2,]", "{\n\"a\": 01}", "[", "1e", "true false",
        "1." + std::string(600, '0') + "e2",
        std::string("null\0false", 10)
    };
    for (const Encoding& encoding : encodings) {
        for (const std::string& document : documents) {
            const std::string bytes = dp::encode(dp::utf8_to_u32(document), encoding.cpp, true);
            compare_json(bytes, encoding, false);
            compare_json(bytes, encoding, true);
        }
    }
    std::cout << "C/C++ parity tests passed\n";
}
