#include "common_util/base_encoding.h"

#include <gtest/gtest.h>
#include <limits>

namespace
{

const uint8_t* bytes(const std::string& value)
{
    return reinterpret_cast<const uint8_t*>(value.data());
}

cutl::Bytes byte_vector(const std::string& value)
{
    return cutl::Bytes(value.begin(), value.end());
}

} // namespace

TEST(BaseEncodingTest, PublicFunctionsAreNoexcept)
{
    const std::string text;
    static_assert(noexcept(cutl::base32_encoding(nullptr, 0)), "base32_encoding");
    static_assert(noexcept(cutl::base32_decoding(text)), "base32_decoding");
    static_assert(noexcept(cutl::base32hex_encoding(nullptr, 0)), "base32hex_encoding");
    static_assert(noexcept(cutl::base32hex_decoding(text)), "base32hex_decoding");
    static_assert(noexcept(cutl::base64_encoding(nullptr, 0)), "base64_encoding");
    static_assert(noexcept(cutl::base64_decoding(text)), "base64_decoding");
    static_assert(noexcept(cutl::base64url_encoding(nullptr, 0)), "base64url_encoding");
    static_assert(noexcept(cutl::base64url_decoding(text)), "base64url_decoding");
}

TEST(BaseEncodingTest, Rfc4648Base32Vectors)
{
    const std::string values[] = {"", "f", "fo", "foo", "foob", "fooba", "foobar"};
    const std::string encoded[] = {
        "", "MY======", "MZXQ====", "MZXW6===", "MZXW6YQ=", "MZXW6YTB", "MZXW6YTBOI======"};
    const std::string encoded_hex[] = {
        "", "CO======", "CPNG====", "CPNMU===", "CPNMUOG=", "CPNMUOJ1", "CPNMUOJ1E8======"};

    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i)
    {
        SCOPED_TRACE(values[i]);
        const auto expected = byte_vector(values[i]);
        EXPECT_EQ(cutl::base32_encoding(bytes(values[i]), values[i].size()), encoded[i]);
        EXPECT_EQ(cutl::base32_decoding(encoded[i]), expected);
        EXPECT_EQ(cutl::base32_decoding(encoded[i].substr(0, encoded[i].find('='))), expected);
        EXPECT_EQ(cutl::base32hex_encoding(bytes(values[i]), values[i].size()), encoded_hex[i]);
        EXPECT_EQ(cutl::base32hex_decoding(encoded_hex[i]), expected);
        const auto unpadded_hex = encoded_hex[i].substr(0, encoded_hex[i].find('='));
        EXPECT_EQ(cutl::base32hex_decoding(unpadded_hex), expected);
    }
}

TEST(BaseEncodingTest, Rfc4648Base64Vectors)
{
    const std::string values[] = {"", "f", "fo", "foo", "foob", "fooba", "foobar"};
    const std::string encoded[] = {"", "Zg==", "Zm8=", "Zm9v", "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy"};

    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i)
    {
        SCOPED_TRACE(values[i]);
        const cutl::Bytes expected = byte_vector(values[i]);
        const auto unpadded = encoded[i].substr(0, encoded[i].find('='));
        EXPECT_EQ(cutl::base64_encoding(bytes(values[i]), values[i].size()), encoded[i]);
        EXPECT_EQ(cutl::base64_decoding(encoded[i]), expected);
        EXPECT_EQ(cutl::base64_decoding(unpadded), expected);
        EXPECT_EQ(cutl::base64url_encoding(bytes(values[i]), values[i].size()), unpadded);
        EXPECT_EQ(cutl::base64url_decoding(encoded[i]), expected);
        EXPECT_EQ(cutl::base64url_decoding(unpadded), expected);
    }
}

TEST(BaseEncodingTest, BinaryRoundTripAndUrlAlphabet)
{
    const uint8_t data[] = {0xfb, 0xff, 0xef, 0x00, 0x80};
    const size_t size = sizeof(data);
    const cutl::Bytes expected(data, data + size);

    const std::string base32 = cutl::base32_encoding(data, size);
    const std::string base32hex = cutl::base32hex_encoding(data, size);
    const std::string base64 = cutl::base64_encoding(data, size);
    const std::string base64url = cutl::base64url_encoding(data, size);

    EXPECT_EQ(base32, "7P766AEA");
    EXPECT_EQ(base32hex, "VFVUU040");
    EXPECT_EQ(base64, "+//vAIA=");
    EXPECT_EQ(base64url, "-__vAIA");
    EXPECT_EQ(cutl::base32_decoding(base32), expected);
    EXPECT_EQ(cutl::base32hex_decoding(base32hex), expected);
    EXPECT_EQ(cutl::base64_decoding(base64), expected);
    EXPECT_EQ(cutl::base64url_decoding(base64url), expected);
    EXPECT_EQ(cutl::base64url_decoding("-__vAIA="), expected);
}

TEST(BaseEncodingTest, RoundTripsAllByteValuesAndBlockBoundaries)
{
    cutl::Bytes data;
    for (int i = 0; i < 256; ++i)
    {
        data.push_back(static_cast<uint8_t>(i));
        SCOPED_TRACE(data.size());
        EXPECT_EQ(cutl::base32_decoding(cutl::base32_encoding(data.data(), data.size())), data);
        EXPECT_EQ(cutl::base32hex_decoding(cutl::base32hex_encoding(data.data(), data.size())), data);
        EXPECT_EQ(cutl::base64_decoding(cutl::base64_encoding(data.data(), data.size())), data);
        EXPECT_EQ(cutl::base64url_decoding(cutl::base64url_encoding(data.data(), data.size())), data);
    }
}

TEST(BaseEncodingTest, RejectsInvalidCharactersAndMixedAlphabets)
{
    EXPECT_TRUE(cutl::base32_decoding("M!======").empty());
    EXPECT_TRUE(cutl::base32_decoding("00======").empty());
    EXPECT_TRUE(cutl::base32hex_decoding("WW======").empty());
    EXPECT_TRUE(cutl::base64_decoding("-w==").empty());
    EXPECT_TRUE(cutl::base64_decoding("_w==").empty());
    EXPECT_TRUE(cutl::base64url_decoding("+w==").empty());
    EXPECT_TRUE(cutl::base64url_decoding("/w==").empty());

    for (const auto decode : {cutl::base32_decoding, cutl::base32hex_decoding,
                              cutl::base64_decoding, cutl::base64url_decoding})
    {
        EXPECT_TRUE(decode("AAA AAAA").empty());
        EXPECT_TRUE(decode("AAAAAAA\n").empty());
        EXPECT_TRUE(decode(std::string("AAA\0AAAA", 8)).empty());
        EXPECT_TRUE(decode(std::string(8, static_cast<char>(0xff))).empty());
    }
}

TEST(BaseEncodingTest, RejectsInvalidBase32LengthsAndPadding)
{
    for (const auto text : {"A", "AAA", "AAAAAA", "A=======", "AAA=====", "AAAAAA==",
                            "========", "AA=====", "AA=======", "AA=AAAAA", "AAAAAAAA========"})
    {
        SCOPED_TRACE(text);
        EXPECT_TRUE(cutl::base32_decoding(text).empty());
        EXPECT_TRUE(cutl::base32hex_decoding(text).empty());
    }
}

TEST(BaseEncodingTest, RejectsInvalidBase64LengthsAndPadding)
{
    for (const auto text : {"A", "AAAAA", "A===", "====", "Zg=", "Zg===", "Zg==x",
                            "=AAA", "Zg==AAAA", "AAAA===="})
    {
        SCOPED_TRACE(text);
        EXPECT_TRUE(cutl::base64_decoding(text).empty());
        EXPECT_TRUE(cutl::base64url_decoding(text).empty());
    }
}

TEST(BaseEncodingTest, RejectsNonzeroPadBits)
{
    for (const auto text : {"MZ======", "MZ", "MZXR====", "MZXW7===", "MZXW6YR="})
    {
        SCOPED_TRACE(text);
        EXPECT_TRUE(cutl::base32_decoding(text).empty());
    }
    for (const auto text : {"CP======", "CP", "CPNH====", "CPNMV===", "CPNMUOH="})
    {
        SCOPED_TRACE(text);
        EXPECT_TRUE(cutl::base32hex_decoding(text).empty());
    }
    for (const auto text : {"Zh==", "Zh", "Zm9=", "Zm9"})
    {
        SCOPED_TRACE(text);
        EXPECT_TRUE(cutl::base64_decoding(text).empty());
        EXPECT_TRUE(cutl::base64url_decoding(text).empty());
    }
}

TEST(BaseEncodingTest, HandlesEmptyNullAndOversizedInput)
{
    const uint8_t byte = 0;
    for (const auto encode : {cutl::base32_encoding, cutl::base32hex_encoding,
                              cutl::base64_encoding, cutl::base64url_encoding})
    {
        EXPECT_TRUE(encode(nullptr, 0).empty());
        EXPECT_TRUE(encode(nullptr, 1).empty());
        EXPECT_TRUE(encode(&byte, (std::numeric_limits<size_t>::max)()).empty());
    }
}
