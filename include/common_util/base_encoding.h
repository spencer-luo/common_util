/**
 * @copyright Copyright (c) 2026, Spencer.Luo. All Rights Reserved.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *       http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software distributed under the
 * License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either
 * express or implied. See the License for the specific language governing permissions and
 * limitations.
 *
 * @file base_encoding.h
 * @brief RFC 4648 Base32, Base32hex, Base64, and Base64URL encoding and decoding.
 * @author spencer.luo
 * @date 2026-12-25
 *
 * All functions return an empty result for empty input. On failure, they log an error
 * and return an empty result without throwing an exception.
 *
 * Decoders accept both padded and unpadded input. They reject characters outside the
 * specified alphabet (including whitespace), invalid lengths, misplaced or incorrect
 * padding, and nonzero pad bits.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace cutl
{

/** @brief A sequence of bytes that may include embedded null bytes. */
using Bytes = std::vector<uint8_t>;

/**
 * @brief Encode binary data using the Base32 alphabet (A-Z, 2-7).
 *
 * @param data Pointer to the input bytes. May be nullptr only if size is zero.
 * @param size Number of bytes to encode.
 * @return std::string The Base32 text, padded with '=' to a multiple of eight characters.
 */
std::string base32_encoding(const uint8_t* data, size_t size) noexcept;

/**
 * @brief Decode Base32 text into binary data.
 *
 * @param text Base32 text using uppercase letters A-Z and digits 2-7, with optional '=' padding.
 * @return Bytes The decoded bytes, or an empty vector on failure.
 */
Bytes base32_decoding(const std::string& text) noexcept;

/**
 * @brief Encode binary data using the Base32 extended hex alphabet (0-9, A-V).
 *
 * @param data Pointer to the input bytes. May be nullptr only if size is zero.
 * @param size Number of bytes to encode.
 * @return std::string The Base32hex text, padded with '=' to a multiple of eight characters.
 */
std::string base32hex_encoding(const uint8_t* data, size_t size) noexcept;

/**
 * @brief Decode Base32hex text into binary data.
 *
 * @param text Base32hex text using digits 0-9 and uppercase letters A-V, with optional '=' padding.
 * @return Bytes The decoded bytes, or an empty vector on failure.
 */
Bytes base32hex_decoding(const std::string& text) noexcept;

/**
 * @brief Encode binary data using the standard Base64 alphabet (A-Z, a-z, 0-9, '+', '/').
 *
 * @param data Pointer to the input bytes. May be nullptr only if size is zero.
 * @param size Number of bytes to encode.
 * @return std::string The Base64 text, padded with '=' to a multiple of four characters.
 */
std::string base64_encoding(const uint8_t* data, size_t size) noexcept;

/**
 * @brief Decode standard Base64 text into binary data.
 *
 * @param text Base64 text with optional '=' padding. The Base64URL characters '-' and '_' are invalid.
 * @return Bytes The decoded bytes, or an empty vector on failure.
 */
Bytes base64_decoding(const std::string& text) noexcept;

/**
 * @brief Encode binary data using the URL- and filename-safe Base64 alphabet.
 *
 * @param data Pointer to the input bytes. May be nullptr only if size is zero.
 * @param size Number of bytes to encode.
 * @return std::string Unpadded Base64URL text using '-' and '_' instead of '+' and '/'.
 */
std::string base64url_encoding(const uint8_t* data, size_t size) noexcept;

/**
 * @brief Decode Base64URL text into binary data.
 *
 * @param text Base64URL text with optional '=' padding. The standard Base64 characters '+' and '/'
 *             are invalid.
 * @return Bytes The decoded bytes, or an empty vector on failure.
 */
Bytes base64url_decoding(const std::string& text) noexcept;

} // namespace cutl
