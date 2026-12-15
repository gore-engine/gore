#include "BitWriter.h"

namespace gore
{
BitWriter::BitWriter(void* data, size_t size) :
    m_AllowResize(false),
    m_Index(0)
{
    m_Data.assign(static_cast<uint8_t*>(data), static_cast<uint8_t*>(data) + size);
}

BitWriter::BitWriter(size_t maxByteCount, bool allowResize) :
    m_AllowResize(allowResize),
    m_Index(0)
{
    m_Data.resize(maxByteCount);
}

void BitWriter::WriteUInt8(uint8_t value)
{
    Write(value);
}

void BitWriter::WriteUInt16(uint16_t value)
{
    const uint8_t bytes[] = {static_cast<uint8_t>(value), static_cast<uint8_t>(value >> 8)};
    Write(bytes);
}

void BitWriter::WriteUInt32(uint32_t value)
{
    const uint8_t bytes[] = {
        static_cast<uint8_t>(value),
        static_cast<uint8_t>(value >> 8),
        static_cast<uint8_t>(value >> 16),
        static_cast<uint8_t>(value >> 24)};
    Write(bytes);
}

} // namespace gore
