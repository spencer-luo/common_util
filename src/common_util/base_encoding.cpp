#include "base_encoding.h"
#include "inner/logger.h"
#include <array>
#include <exception>

namespace cutl
{
namespace
{

constexpr char base32[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
constexpr char base32hex[] = "0123456789ABCDEFGHIJKLMNOPQRSTUV";
constexpr char base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
constexpr char base64url[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

/**
 * @brief 使用指定字符表将二进制数据编码为 Base32 或 Base64 及其变体。
 *
 * @tparam Bits 每个编码字符表示的位数：Base32 和 Base32hex 为 5，Base64 和 Base64URL 为 6。
 * @param operation 调用方的函数名，用于标识错误日志的来源。
 * @param data 输入数据的起始地址，仅当 size 为 0 时可为 nullptr。
 * @param size 输入数据的字节数。
 * @param alphabet 编码字符表，按索引顺序包含 2 的 Bits 次方个字符。
 * @param pad 是否在末尾用 '=' 补齐最后一个分组，默认为 true。
 * @return 编码后的字符串。空输入返回空字符串；编码失败时记录错误日志并返回空字符串。
 */
template<unsigned Bits>
std::string encode(const char* operation,
                   const uint8_t* data,
                   size_t size,
                   const char* alphabet,
                   bool pad = true) noexcept
try
{
    if (data == nullptr && size != 0)
    {
        CUTL_ERROR(operation << ": nullptr input with nonzero size");
        return {};
    }

    // 每个完整分组的输入长度：Base32 为 5 字节，Base64 为 3 字节。
    constexpr size_t block_bytes = Bits == 5 ? 5 : 3;
    // 每组的输出字符数：Base32 为 40 / 5 = 8，Base64 为 24 / 6 = 4。
    constexpr size_t block_chars = Bits == 5 ? 8 : 4;
    // 构造低 Bits 位全为 1 的掩码，用于提取字符表索引（Base32 为 0x1F，Base64 为 0x3F）。
    constexpr unsigned mask = (1u << Bits) - 1;
    // 先计算完整分组数，若还有剩余字节，则将末尾不足一组的部分也计为一组。
    const size_t blocks = size / block_bytes + (size % block_bytes != 0);
    // 按编码顺序将输出字符追加到结果字符串中。
    std::string result;
    // 用除法检查输出长度是否超过字符串上限，避免直接计算乘积时发生整数溢出。
    if (blocks > result.max_size() / block_chars)
    {
        // 记录出错的接口名称和长度超限的原因。
        CUTL_ERROR(operation << ": Encoded text too large");
        // 无法容纳编码结果，返回空字符串。
        return {};
    }
    // 按包含填充字符的最大输出长度预留空间，避免追加字符时反复扩容。
    result.reserve(blocks * block_chars);

    // 位缓冲区的低位保存尚未编码的数据，高位中已处理的数据可忽略。
    uint32_t buffer = 0;
    // 记录缓冲区中尚未编码的位数。
    unsigned bits = 0;
    // 按输入顺序逐字节读取数据。
    for (size_t i = 0; i < size; ++i)
    {
        // 将已有数据左移 8 位，腾出低 8 位放入当前字节。
        buffer = (buffer << 8) | data[i];
        // 新读入一个字节，待编码位数增加 8。
        bits += 8;
        // 只要剩余位数足够表示一个字符，就继续编码。
        while (bits >= Bits)
        {
            // 扣除本次取出的 Bits 位，剩余位数正好是提取当前索引所需的右移位数。
            bits -= Bits;
            // 右移并掩码，取出待编码数据中最高的 Bits 位，查表后追加对应字符。
            result.push_back(alphabet[(buffer >> bits) & mask]);
        }
    }
    // 检查末尾是否还有不足 Bits 位的数据。
    if (bits != 0)
    {
        // 将剩余位左移，在右侧补零至 Bits 位，再查表生成最后一个数据字符。
        result.push_back(alphabet[(buffer << (Bits - bits)) & mask]);
    }
    // 是否使用 '=' 补齐最后一个分组，与上面的位补零操作无关。
    if (pad)
    {
        // 将字符串补至完整分组的长度；若已对齐，则不追加任何字符。
        result.resize(blocks * block_chars, '=');
    }
    return result;
}
catch (const std::exception& e)
{
    CUTL_ERROR(operation << ": " << e.what());
    return {};
}
catch (...)
{
    CUTL_ERROR(operation << ": Unknown encoding error");
    return {};
}

using DecodeTable = std::array<int8_t, 256>;

DecodeTable make_decode_table(const char* alphabet) noexcept
{
    DecodeTable table;
    table.fill(-1);
    for (int i = 0; alphabet[i] != '\0'; ++i)
    {
        table[static_cast<uint8_t>(alphabet[i])] = static_cast<int8_t>(i);
    }
    return table;
}

template<unsigned Bits>
Bytes decode(const char* operation, const std::string& text, const DecodeTable& table) noexcept
try
{
    // 每个完整分组的字符数：Base32 为 8，Base64 为 4。
    constexpr size_t block_chars = Bits == 5 ? 8 : 4;
    // 初始长度包含末尾可能存在的填充字符。
    size_t length = text.size();
    // 从末尾向前扫描连续的 '='，先检查长度以免下标越界。
    while (length > 0 && text[length - 1] == '=')
    {
        // 每跳过一个填充字符，待解码的长度就减 1，不修改原字符串。
        --length;
    }
    // 原始长度与待解码长度之差就是末尾 '=' 的个数。
    const size_t padding = text.size() - length;
    // 允许省略填充；若有填充，其数量必须小于一组，且总长度必须是分组长度的整数倍。
    if (padding >= block_chars || (padding != 0 && text.size() % block_chars != 0))
    {
        // 记录填充数量或分组长度错误。
        CUTL_ERROR(operation << ": Invalid padding");
        // 填充格式非法，返回空字节数组。
        return {};
    }

    // 保存解码后还原的原始字节。
    Bytes result;
    // 按 length * Bits / 8 向下取整预留空间，拆分商和余数以避免乘法溢出。
    result.reserve(length / 8 * Bits + length % 8 * Bits / 8);
    // 位缓冲区的低位保存尚未输出的数据，高位中已输出的数据可忽略。
    uint32_t buffer = 0;
    // 记录缓冲区中尚未输出的位数。
    unsigned bits = 0;
    // 按顺序读取编码字符，不处理末尾的 '='。
    for (size_t i = 0; i < length; ++i)
    {
        // 将字符转为无符号字节，避免 char 为负时下标越界，再查表得到对应的 5 位或 6 位数值。
        const int value = table[static_cast<uint8_t>(text[i])];
        // 解码表用 -1 标记不属于当前字符表的字符，包括出现在中间的 '='。
        if (value < 0)
        {
            // 记录非法编码字符错误。
            CUTL_ERROR(operation << ": Invalid encoded character");
            // 丢弃已解码的部分数据，返回空字节数组。
            return {};
        }
        // 将已有数据左移 Bits 位，在低位拼接当前字符对应的数值。
        buffer = (buffer << Bits) | static_cast<unsigned>(value);
        // 每个字符为缓冲区新增 Bits 位数据。
        bits += Bits;
        // 凑满 8 位即可输出一个字节；每次最多新增 6 位，因此一次最多输出一个字节。
        if (bits >= 8)
        {
            // 扣除即将输出的 8 位，剩余位数就是提取该字节所需的右移位数。
            bits -= 8;
            // 将待输出数据中最高的 8 位移至低位，转为 uint8_t 后追加到结果中。
            result.push_back(static_cast<uint8_t>(buffer >> bits));
        }
    }
    // 剩余位数必须小于 Bits；用低 bits 位掩码检查编码时补入的位是否全为 0。
    if (bits >= Bits || (buffer & ((1u << bits) - 1)) != 0)
    {
        // 记录编码长度非法或末尾补零位非零的错误。
        CUTL_ERROR(operation << ": Invalid encoded length or nonzero pad bits");
        // 末尾校验失败，丢弃已解码的数据。
        return {};
    }
    // 所有校验通过，返回完整的解码结果。
    return result;
}
catch (const std::exception& e)
{
    CUTL_ERROR(operation << ": " << e.what());
    return {};
}
catch (...)
{
    CUTL_ERROR(operation << ": Unknown decoding error");
    return {};
}

} // namespace

std::string base32_encoding(const uint8_t* data, size_t size) noexcept
{
    return encode<5>(__func__, data, size, base32);
}

Bytes base32_decoding(const std::string& text) noexcept
{
    static const auto table = make_decode_table(base32);
    return decode<5>(__func__, text, table);
}

std::string base32hex_encoding(const uint8_t* data, size_t size) noexcept
{
    return encode<5>(__func__, data, size, base32hex);
}

Bytes base32hex_decoding(const std::string& text) noexcept
{
    static const auto table = make_decode_table(base32hex);
    return decode<5>(__func__, text, table);
}

std::string base64_encoding(const uint8_t* data, size_t size) noexcept
{
    return encode<6>(__func__, data, size, base64);
}

Bytes base64_decoding(const std::string& text) noexcept
{
    static const auto table = make_decode_table(base64);
    return decode<6>(__func__, text, table);
}

std::string base64url_encoding(const uint8_t* data, size_t size) noexcept
{
    return encode<6>(__func__, data, size, base64url, false);
}

Bytes base64url_decoding(const std::string& text) noexcept
{
    static const auto table = make_decode_table(base64url);
    return decode<6>(__func__, text, table);
}

} // namespace cutl
