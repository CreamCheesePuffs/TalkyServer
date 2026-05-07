#include "Zlib.h"
#include "zlib1.2.11/zlib.h"

#include <vector>

bool Compress(const std::string& src, std::string& dst)
{
    if (src.empty()) {
        return false;
    }

    const uLong srcLen = static_cast<uLong>(src.size());
    uLongf outLen = compressBound(srcLen);
    if (outLen == 0) {
        return false;
    }

    std::vector<char> outBuf(outLen);
    int ret = compress(
        reinterpret_cast<Bytef*>(outBuf.data()),
        &outLen,
        reinterpret_cast<const Bytef*>(src.data()),
        srcLen);

    if (ret != Z_OK) {
        return false;
    }

    dst.assign(outBuf.data(), outLen);
    return true;
}

bool Decompress(const std::string& src, std::string& dst, size_t originalSize)
{
    if (src.empty() || originalSize == 0) {
        return false;
    }

    const uLong srcLen = static_cast<uLong>(src.size());
    uLongf outLen = static_cast<uLongf>(originalSize);
    std::vector<char> outBuf(outLen);

    int ret = uncompress(
        reinterpret_cast<Bytef*>(outBuf.data()),
        &outLen,
        reinterpret_cast<const Bytef*>(src.data()),
        srcLen);

    if (ret != Z_OK) {
        return false;
    }

    dst.assign(outBuf.data(), outLen);
    return true;
}
