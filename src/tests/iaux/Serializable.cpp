#include <iaux/iaux.h>
#include <iaux/test/iaTest.h>

#include <iaux/data/iaSerializable.h>
#include <iaux/data/iaString.h>
using namespace iaux;

#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>

namespace
{
    const char *kTempFile = "/tmp/iaux_test_serializable.bin";

    struct TempFileGuard
    {
        ~TempFileGuard()
        {
            std::remove(kTempFile);
        }
    };
}

IAUX_TEST(SerializableTests, PrimitivesRoundTrip)
{
    TempFileGuard guard;

    const uint8 u8 = 200;
    const int8 i8 = -100;
    const uint16 u16 = 60000;
    const int16 i16 = -30000;
    const uint32 u32 = 3000000000U;
    const int32 i32 = -1500000000;
    const uint64 u64 = 12345678901234567890ULL;
    const int64 i64 = -9000000000000000000LL;
    const float32 f32 = -123.456f;
    const float64 f64 = 3.141592653589793;

    {
        std::ofstream out(kTempFile, std::ios::binary);
        IAUX_EXPECT_TRUE(out.is_open());
        IAUX_EXPECT_TRUE(iaSerializable::writeUInt8(out, u8));
        IAUX_EXPECT_TRUE(iaSerializable::writeInt8(out, i8));
        IAUX_EXPECT_TRUE(iaSerializable::writeUInt16(out, u16));
        IAUX_EXPECT_TRUE(iaSerializable::writeInt16(out, i16));
        IAUX_EXPECT_TRUE(iaSerializable::writeUInt32(out, u32));
        IAUX_EXPECT_TRUE(iaSerializable::writeInt32(out, i32));
        IAUX_EXPECT_TRUE(iaSerializable::writeUInt64(out, u64));
        IAUX_EXPECT_TRUE(iaSerializable::writeInt64(out, i64));
        IAUX_EXPECT_TRUE(iaSerializable::writeFloat32(out, f32));
        IAUX_EXPECT_TRUE(iaSerializable::writeFloat64(out, f64));
    }

    {
        std::ifstream in(kTempFile, std::ios::binary);
        IAUX_EXPECT_TRUE(in.is_open());

        uint8 ru8 = 0;
        int8 ri8 = 0;
        uint16 ru16 = 0;
        int16 ri16 = 0;
        uint32 ru32 = 0;
        int32 ri32 = 0;
        uint64 ru64 = 0;
        int64 ri64 = 0;
        float32 rf32 = 0.0f;
        float64 rf64 = 0.0;

        IAUX_EXPECT_TRUE(iaSerializable::readUInt8(in, ru8));
        IAUX_EXPECT_TRUE(iaSerializable::readInt8(in, ri8));
        IAUX_EXPECT_TRUE(iaSerializable::readUInt16(in, ru16));
        IAUX_EXPECT_TRUE(iaSerializable::readInt16(in, ri16));
        IAUX_EXPECT_TRUE(iaSerializable::readUInt32(in, ru32));
        IAUX_EXPECT_TRUE(iaSerializable::readInt32(in, ri32));
        IAUX_EXPECT_TRUE(iaSerializable::readUInt64(in, ru64));
        IAUX_EXPECT_TRUE(iaSerializable::readInt64(in, ri64));
        IAUX_EXPECT_TRUE(iaSerializable::readFloat32(in, rf32));
        IAUX_EXPECT_TRUE(iaSerializable::readFloat64(in, rf64));

        IAUX_EXPECT_EQUAL(ru8, u8);
        IAUX_EXPECT_EQUAL(ri8, i8);
        IAUX_EXPECT_EQUAL(ru16, u16);
        IAUX_EXPECT_EQUAL(ri16, i16);
        IAUX_EXPECT_EQUAL(ru32, u32);
        IAUX_EXPECT_EQUAL(ri32, i32);
        IAUX_EXPECT_EQUAL(ru64, u64);
        IAUX_EXPECT_EQUAL(ri64, i64);
        IAUX_EXPECT_NEAR(rf32, f32, 0.0001f);
        IAUX_EXPECT_NEAR(rf64, f64, 1e-15);
    }
}

IAUX_TEST(SerializableTests, VariableWidthIntsBufferAndUTF8)
{
    TempFileGuard guard;

    const char rawOut[5] = {'I', 'G', 'O', 'R', '!'};
    const iaString strEmpty;
    const iaString strAscii(L"Hello Igor 123");

    {
        std::ofstream out(kTempFile, std::ios::binary);
        IAUX_EXPECT_TRUE(iaSerializable::writeUInt(out, 42ULL, 1));
        IAUX_EXPECT_TRUE(iaSerializable::writeUInt(out, 1000ULL, 2));
        IAUX_EXPECT_TRUE(iaSerializable::writeUInt(out, 100000ULL, 4));
        IAUX_EXPECT_TRUE(iaSerializable::writeUInt(out, 10000000000ULL, 8));
        IAUX_EXPECT_TRUE(iaSerializable::writeInt(out, -42LL, 1));
        IAUX_EXPECT_TRUE(iaSerializable::writeInt(out, -1000LL, 2));
        IAUX_EXPECT_TRUE(iaSerializable::writeInt(out, -100000LL, 4));
        IAUX_EXPECT_TRUE(iaSerializable::writeInt(out, -10000000000LL, 8));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, rawOut, 5));
        IAUX_EXPECT_TRUE(iaSerializable::writeUTF8(out, strEmpty));
        IAUX_EXPECT_TRUE(iaSerializable::writeUTF8(out, strAscii));
    }

    {
        std::ifstream in(kTempFile, std::ios::binary);
        uint64 vu1 = 0, vu2 = 0, vu4 = 0, vu8 = 0;
        int64 vi1 = 0, vi2 = 0, vi4 = 0, vi8 = 0;
        char rawIn[5] = {0};
        iaString rEmpty;
        iaString rAscii;

        IAUX_EXPECT_TRUE(iaSerializable::readUInt(in, vu1, 1));
        IAUX_EXPECT_TRUE(iaSerializable::readUInt(in, vu2, 2));
        IAUX_EXPECT_TRUE(iaSerializable::readUInt(in, vu4, 4));
        IAUX_EXPECT_TRUE(iaSerializable::readUInt(in, vu8, 8));
        IAUX_EXPECT_TRUE(iaSerializable::readInt(in, vi1, 1));
        IAUX_EXPECT_TRUE(iaSerializable::readInt(in, vi2, 2));
        IAUX_EXPECT_TRUE(iaSerializable::readInt(in, vi4, 4));
        IAUX_EXPECT_TRUE(iaSerializable::readInt(in, vi8, 8));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rawIn, 5));
        IAUX_EXPECT_TRUE(iaSerializable::readUTF8(in, rEmpty));
        IAUX_EXPECT_TRUE(iaSerializable::readUTF8(in, rAscii));

        IAUX_EXPECT_EQUAL(vu1, 42ULL);
        IAUX_EXPECT_EQUAL(vu2, 1000ULL);
        IAUX_EXPECT_EQUAL(vu4, 100000ULL);
        IAUX_EXPECT_EQUAL(vu8, 10000000000ULL);
        IAUX_EXPECT_EQUAL(vi1, -42LL);
        IAUX_EXPECT_EQUAL(vi2, -1000LL);
        IAUX_EXPECT_EQUAL(vi4, -100000LL);
        IAUX_EXPECT_EQUAL(vi8, -10000000000LL);
        IAUX_EXPECT_EQUAL(std::memcmp(rawIn, rawOut, 5), 0);
        IAUX_EXPECT_TRUE(rEmpty.isEmpty());
        IAUX_EXPECT_EQUAL(rAscii, strAscii);
    }
}

IAUX_TEST(SerializableTests, ColorsVectorsAndKeyFrameGraphs)
{
    TempFileGuard guard;

    const iaColor3f c3f(0.1f, 0.2f, 0.3f);
    const iaColor3c c3c(10, 20, 30);
    const iaColor4f c4f(0.4f, 0.5f, 0.6f, 0.7f);
    const iaVector2f v2(1.5f, -2.5f);
    const iaVector3f v3(3.5f, -4.5f, 5.5f);
    const iaVector4f v4(6.5f, -7.5f, 8.5f, -9.5f);

    iaKeyFrameGraphf gf;
    gf.setValue(0.0, 1.0f);
    gf.setValue(1.0, 5.0f);

    iaKeyFrameGraphui gui;
    gui.setValue(0.0, 10u);
    gui.setValue(2.0, 30u);

    iaKeyFrameGraphVector2f gv2;
    gv2.setValue(0.0, iaVector2f(1.0f, 2.0f));
    gv2.setValue(1.0, iaVector2f(3.0f, 4.0f));

    iaKeyFrameGraphVector3f gv3;
    gv3.setValue(0.0, iaVector3f(1.0f, 2.0f, 3.0f));
    gv3.setValue(1.0, iaVector3f(4.0f, 5.0f, 6.0f));

    iaKeyFrameGraphColor4f gc4;
    gc4.setValue(0.0, iaColor4f::black);
    gc4.setValue(1.0, iaColor4f::white);

    iaKeyFrameGraphf emptyGraph;

    {
        std::ofstream out(kTempFile, std::ios::binary);
        IAUX_EXPECT_TRUE(iaSerializable::write(out, c3f));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, c3c));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, c4f));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, v2));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, v3));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, v4));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, gf));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, gui));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, gv2));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, gv3));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, gc4));
        IAUX_EXPECT_TRUE(iaSerializable::write(out, emptyGraph));
    }

    {
        std::ifstream in(kTempFile, std::ios::binary);
        iaColor3f rc3f;
        iaColor3c rc3c;
        iaColor4f rc4f;
        iaVector2f rv2;
        iaVector3f rv3;
        iaVector4f rv4;
        iaKeyFrameGraphf rgf;
        iaKeyFrameGraphui rgui;
        iaKeyFrameGraphVector2f rgv2;
        iaKeyFrameGraphVector3f rgv3;
        iaKeyFrameGraphColor4f rgc4;
        iaKeyFrameGraphf rEmptyGraph;

        IAUX_EXPECT_TRUE(iaSerializable::read(in, rc3f));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rc3c));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rc4f));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rv2));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rv3));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rv4));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rgf));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rgui));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rgv2));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rgv3));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rgc4));
        IAUX_EXPECT_TRUE(iaSerializable::read(in, rEmptyGraph));

        IAUX_EXPECT_EQUAL(rc3f, c3f);
        IAUX_EXPECT_EQUAL(rc3c, c3c);
        IAUX_EXPECT_EQUAL(rc4f, c4f);
        IAUX_EXPECT_EQUAL(rv2, v2);
        IAUX_EXPECT_EQUAL(rv3, v3);
        IAUX_EXPECT_EQUAL(rv4, v4);

        IAUX_EXPECT_EQUAL(rgf.getValueCount(), 2u);
        IAUX_EXPECT_NEAR(rgf.getValue(0.5), 3.0f, 0.0001f);
        IAUX_EXPECT_EQUAL(rgui.getValueCount(), 2u);
        IAUX_EXPECT_EQUAL(rgui.getValue(1.0), 20u);
        IAUX_EXPECT_EQUAL(rgv2.getValueCount(), 2u);
        IAUX_EXPECT_NEAR(rgv2.getValue(0.5)._x, 2.0f, 0.0001f);
        IAUX_EXPECT_EQUAL(rgv3.getValueCount(), 2u);
        IAUX_EXPECT_NEAR(rgv3.getValue(0.5)._z, 4.5f, 0.0001f);
        IAUX_EXPECT_EQUAL(rgc4.getValueCount(), 2u);
        IAUX_EXPECT_NEAR(rgc4.getValue(0.5)._r, 0.5f, 0.0001f);
        IAUX_EXPECT_TRUE(rEmptyGraph.isEmpty());
    }
}

IAUX_TEST(SerializableTests, ReadEmptyUTF8ClearsValue)
{
    TempFileGuard guard;
    {
        std::ofstream out(kTempFile, std::ios::binary);
        IAUX_EXPECT_TRUE(out.is_open());
        IAUX_EXPECT_TRUE(iaSerializable::writeUTF8(out, iaString(L"previous value")));
        IAUX_EXPECT_TRUE(iaSerializable::writeUTF8(out, iaString(L"")));
        IAUX_EXPECT_TRUE(iaSerializable::writeUTF8(out, iaString(L"following value")));
    }
    {
        std::ifstream in(kTempFile, std::ios::binary);
        IAUX_EXPECT_TRUE(in.is_open());
        iaString value;
        IAUX_EXPECT_TRUE(iaSerializable::readUTF8(in, value));
        IAUX_EXPECT_EQUAL(value, L"previous value");

        IAUX_EXPECT_TRUE(iaSerializable::readUTF8(in, value));
        IAUX_EXPECT_TRUE(value.isEmpty());
        IAUX_EXPECT_EQUAL(value.getLength(), 0);

        IAUX_EXPECT_TRUE(iaSerializable::readUTF8(in, value));
        IAUX_EXPECT_EQUAL(value, L"following value");
    }
}
