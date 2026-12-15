#include "TestPrefix.h"
#ifdef ENABLE_TEST

#include "../Utilities/BitReader.h"
#include "../Utilities/BitWriter.h"

namespace gore
{
struct BitWriterTest
{
    static constexpr size_t capacity = 16;
    BitWriter bitWriter{capacity, true};
};

struct TestStruct
{
    uint8_t a;
    uint16_t b;
    uint32_t c;
};

TEST_CASE_METHOD(BitWriterTest, "BitWriter Initialization", "[BitWriter]")
{
    REQUIRE(bitWriter.GetByteCount() == capacity);
    REQUIRE(bitWriter.GetByteWritten() == 0);
    REQUIRE(bitWriter.GetByteRemaining() == capacity);
}

TEST_CASE_METHOD(BitWriterTest, "BitWriter WriteUInt8", "[BitWriter]")
{
    bitWriter.WriteUInt8(0xFF);
    REQUIRE(bitWriter.GetByteWritten() == 1);
    REQUIRE(bitWriter.GetByteRemaining() == capacity - 1);
}

TEST_CASE_METHOD(BitWriterTest, "BitWriter WriteUInt16", "[BitWriter]")
{
    bitWriter.WriteUInt16(0xFFFF);
    REQUIRE(bitWriter.GetByteWritten() == 2);
    REQUIRE(bitWriter.GetByteRemaining() == capacity - 2);
}

TEST_CASE_METHOD(BitWriterTest, "BitWriter WriteUInt32", "[BitWriter]")
{
    bitWriter.WriteUInt32(0xFFFFFFFF);
    REQUIRE(bitWriter.GetByteWritten() == 4);
    REQUIRE(bitWriter.GetByteRemaining() == capacity - 4);
}

TEST_CASE_METHOD(BitWriterTest, "BitWriter AllowResize", "[BitWriter]")
{
    REQUIRE(bitWriter.IsAllowResize() == true);
}

TEST_CASE_METHOD(BitWriterTest, "BitWriter Write Struct", "[BitWriter]")
{
    TestStruct testStruct = {0x01, 0x0203, 0x04050607};
    bitWriter.Write(testStruct);
    REQUIRE(bitWriter.GetByteWritten() == sizeof(TestStruct));
    REQUIRE(bitWriter.GetByteRemaining() == capacity - sizeof(TestStruct));
}

TEST_CASE("Integer streams grow from zero and round-trip unaligned little-endian values", "[BitWriter][BitReader]")
{
    BitWriter writer(size_t{0}, true);
    writer.WriteUInt8(0xAB);
    writer.WriteUInt16(0x1234);
    writer.WriteUInt32(0xFEDCBA98);

    const uint8_t expected[] = {0xAB, 0x34, 0x12, 0x98, 0xBA, 0xDC, 0xFE};
    REQUIRE(writer.GetByteWritten() == sizeof(expected));
    REQUIRE(std::memcmp(writer.GetData(), expected, sizeof(expected)) == 0);

    BitReader reader(writer.GetData(), writer.GetByteWritten());
    REQUIRE(reader.ReadUInt8() == 0xAB);
    REQUIRE(reader.ReadUInt16() == 0x1234);
    REQUIRE(reader.ReadUInt32() == 0xFEDCBA98);
    REQUIRE(reader.GetBitsRemaining() == 0);
}

TEST_CASE("Insufficient space leaves the stream unchanged", "[BitWriter][BitReader]")
{
    BitWriter writer(3);
    writer.WriteUInt8(0xAB);
    REQUIRE_THROWS_AS(writer.WriteUInt32(0x12345678), std::runtime_error);
    REQUIRE(writer.GetByteWritten() == 1);
    REQUIRE(writer.GetData()[1] == 0);
    REQUIRE(writer.GetData()[2] == 0);
    writer.WriteUInt16(0x1234);
    REQUIRE_THROWS_AS(writer.WriteUInt8(0), std::runtime_error);

    BitReader reader(writer.GetData(), writer.GetByteWritten());
    REQUIRE_THROWS_AS(reader.ReadUInt32(), std::out_of_range);
    REQUIRE(reader.GetBitsRead() == 0);
    REQUIRE(reader.ReadUInt8() == 0xAB);
    REQUIRE(reader.ReadUInt16() == 0x1234);
}

class BitReaderTest
{
public:
    BitReaderTest() :
        data(10, 0),
        bitReader(data.data(), data.size())
    {
        data[0] = 0x10; // 00010000
        data[1] = 0x20; // 00100000
        data[2] = 0x40; // 01000000
        data[3] = 0x80; // 10000000
    }

    std::vector<uint8_t> data;
    BitReader bitReader;
};

TEST_CASE_METHOD(BitReaderTest, "BitReader Initialization", "[BitReader]")
{
    REQUIRE(bitReader.GetBitsCount() == 80);
    REQUIRE(bitReader.GetBitsRead() == 0);
    REQUIRE(bitReader.GetBitsRemaining() == 80);
}

TEST_CASE_METHOD(BitReaderTest, "BitReader ReadUInt8", "[BitReader]")
{
    REQUIRE(bitReader.ReadUInt8() == 16);
    REQUIRE(bitReader.GetBitsRead() == 8);
    REQUIRE(bitReader.GetBitsRemaining() == 72);
}

TEST_CASE_METHOD(BitReaderTest, "BitReader ReadUInt16", "[BitReader]")
{
    REQUIRE(bitReader.ReadUInt16() == 0x2010);
    REQUIRE(bitReader.GetBitsRead() == 16);
    REQUIRE(bitReader.GetBitsRemaining() == 64);
}

TEST_CASE_METHOD(BitReaderTest, "BitReader ReadUInt32", "[BitReader]")
{
    REQUIRE(bitReader.ReadUInt32() == 0x80402010);
    REQUIRE(bitReader.GetBitsRead() == 32);
    REQUIRE(bitReader.GetBitsRemaining() == 48);
}

TEST_CASE_METHOD(BitReaderTest, "BitReader Read Struct", "[BitReader]")
{
    TestStruct testStruct = {0x01, 0x0203, 0x04050607};
    std::memcpy(data.data(), &testStruct, sizeof(TestStruct));
    TestStruct readStruct = bitReader.Read<TestStruct>();
    REQUIRE(readStruct.a == 0x01);
    REQUIRE(readStruct.b == 0x0203);
    REQUIRE(readStruct.c == 0x04050607);
    REQUIRE(bitReader.GetBitsRead() == sizeof(TestStruct) * 8);
    REQUIRE(bitReader.GetBitsRemaining() == 80 - sizeof(TestStruct) * 8);
}

} // namespace gore
#endif // ENABLE_TEST
