#pragma once

#include "common.hpp"
#include "common_util/base_encoding.h"

void TestBaseEncoding()
{
    PrintTitle("base_encoding");

    // 选择能同时展示 Base64 的 +、/ 和末尾填充的输入。
    const std::string text = "Hello>World?!";
    const cutl::Bytes data(text.begin(), text.end());
    std::cout << "Original: " << text << std::endl;

    const auto show = [](const char* name, const std::string& encoded, const cutl::Bytes& decoded) {
        std::cout << name << ": " << encoded << " -> "
                  << std::string(decoded.begin(), decoded.end()) << std::endl;
    };

    const auto base32 = cutl::base32_encoding(data.data(), data.size());
    show("Base32", base32, cutl::base32_decoding(base32));

    const auto base32hex = cutl::base32hex_encoding(data.data(), data.size());
    show("Base32hex", base32hex, cutl::base32hex_decoding(base32hex));

    const auto base64 = cutl::base64_encoding(data.data(), data.size());
    show("Base64", base64, cutl::base64_decoding(base64));

    // Base64URL 使用 - 和 _ 替代 + 和 /，并省略末尾的 =。
    const auto base64url = cutl::base64url_encoding(data.data(), data.size());
    show("Base64URL", base64url, cutl::base64url_decoding(base64url));
}
