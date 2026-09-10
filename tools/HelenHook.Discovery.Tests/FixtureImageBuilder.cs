using System.Buffers.Binary;

namespace HelenHook.Discovery.Tests;

/** @brief Builds deterministic PE fixtures in memory; their bytes are never loaded or executed as code. */
internal static class FixtureImageBuilder {
    /** @brief Creates a two-section x86 or x64 image with a known file-backed value and a zero-fill tail. */
    public static byte[] Create(bool x64) {
        byte[] bytes = new byte[1536];
        Write16(bytes, 0, 0x5A4D);
        Write32(bytes, 0x3C, 0x80);
        Write32(bytes, 0x80, 0x4550);
        Write16(bytes, 0x84, x64 ? (ushort)0x8664 : (ushort)0x14C);
        Write16(bytes, 0x86, 2);
        Write16(bytes, 0x94, x64 ? (ushort)240 : (ushort)224);
        Write16(bytes, 0x96, 2);
        Write16(bytes, 0x98, x64 ? (ushort)0x20B : (ushort)0x10B);
        if (x64) { BinaryPrimitives.WriteUInt64LittleEndian(bytes.AsSpan(0xB0), 0x140000000); }
        else { Write32(bytes, 0xB4, 0x400000); }
        Write32(bytes, 0xB8, 0x1000);
        Write32(bytes, 0xBC, 0x200);
        Write32(bytes, 0xD0, 0x4000);
        Write32(bytes, 0xD4, 0x200);
        Write16(bytes, 0xDC, 3);
        Write32(bytes, x64 ? 0x104 : 0xF4, 16);
        int section = x64 ? 0x188 : 0x178;
        WriteSection(bytes, section, 0x1000, 0x200);
        WriteSection(bytes, section + 40, 0x3000, 0x400);
        bytes[0x200] = 0x2A;
        return bytes;
    }

    /** @brief Emits one section header with 512 disk bytes and 768 virtual bytes. */
    private static void WriteSection(byte[] bytes, int offset, uint rva, uint raw) {
        ".data"u8.CopyTo(bytes.AsSpan(offset));
        Write32(bytes, offset + 8, 0x300);
        Write32(bytes, offset + 12, rva);
        Write32(bytes, offset + 16, 0x200);
        Write32(bytes, offset + 20, raw);
        Write32(bytes, offset + 36, 0xC0000040);
    }

    /** @brief Writes a known little-endian field for fixture mutations without host-layout assumptions. */
    public static void Write32(byte[] bytes, int offset, uint value) {
        BinaryPrimitives.WriteUInt32LittleEndian(bytes.AsSpan(offset), value);
    }

    /** @brief Writes a bounded fixture header word in PE byte order. */
    private static void Write16(byte[] bytes, int offset, ushort value) {
        BinaryPrimitives.WriteUInt16LittleEndian(bytes.AsSpan(offset), value);
    }
}
