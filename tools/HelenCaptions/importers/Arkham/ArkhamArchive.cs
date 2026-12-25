using System.Buffers.Binary;
using System.IO.Compression;
using helengine.demake.unreal3;

/// @brief Read ranges of the logical UE3 archive without decompressing unrelated graphics and audio.
internal sealed class ArkhamArchive {
    /// @brief Little-endian UE3 package tag used for both file and chunk validation.
    internal const uint Signature = 0x9e2a83c1;
    /// @brief Physical package held open by the caller until the last dialogue export is consumed.
    readonly FileStream File;
    /// @brief Four Int32 values per chunk, beginning with the logical offset.
    readonly byte[] Directory;
    /// @brief Codec 1 is zlib, 2 is LZO1X.
    readonly int Codec;
    /// @brief Last decoded chunk, reused for adjacent exports.
    byte[] Buffer = [];
    /// @brief Directory byte offset of the cached chunk, initially absent.
    int Cached = -1;

    /// @brief Validate the fixed summary variant shared by the supported cooked dialogue packages.
    internal ArkhamArchive(FileStream file, byte[] header) {
        File = file;
        Codec = Word(header, 109);
        int count = Word(header, 113);
        if (Word(header, 12) != 5 || Word(header, 85) != 1 || Codec is not (1 or 2) ||
            count is < 1 or > 65536 || file.Length < 117 + 16L * count) {
            throw new InvalidDataException("Unsupported chunk layout");
        }
        Directory = new byte[16 * count];
        file.Position = 117;
        file.ReadExactly(Directory);
        long logical = Word(header, 29);
        long physical = 117 + Directory.Length;
        for (int i = 0; i < Directory.Length; i += 16) {
            int size = Word(Directory, i + 4);
            int offset = Word(Directory, i + 8);
            int length = Word(Directory, i + 12);
            if (Word(Directory, i) != logical || size is < 1 or > 67108864 ||
                offset < physical || length is < 24 or > 67108864 || offset + (long)length > file.Length) {
                throw new InvalidDataException("Invalid compressed extent");
            }
            logical += size;
            physical = offset + (long)length;
        }
    }

    /// @brief Read a signed little-endian field while enforcing the containing span's bounds.
    internal static int Word(ReadOnlySpan<byte> data, int offset) =>
        BinaryPrimitives.ReadInt32LittleEndian(data[offset..]);

    /// @brief Decode the directory's exact extent and require every block to fill its advertised range.
    void Decode(int index) {
        File.Position = Word(Directory, index + 8);
        byte[] packed = new byte[Word(Directory, index + 12)];
        File.ReadExactly(packed);
        int size = Word(Directory, index + 4);
        const int block = 131072;
        int count = (size + block - 1) / block;
        int cursor = 16 + 8 * count;
        if ((uint)Word(packed, 0) != Signature || Word(packed, 4) != block ||
            Word(packed, 8) != packed.Length - cursor || Word(packed, 12) != size) {
            throw new InvalidDataException("Invalid chunk summary");
        }
        Buffer = new byte[size];
        for (int i = 0; i < count; i++) {
            int length = Word(packed, 16 + 8 * i);
            int raw = Word(packed, 20 + 8 * i);
            if (length < 1 || length > packed.Length - cursor || raw != Math.Min(block, size - i * block)) {
                throw new InvalidDataException("Invalid block length");
            }
            Span<byte> target = Buffer.AsSpan(i * block, raw);
            if (Codec == 2) {
                new LzoBlock(packed.AsSpan(cursor, length), target).Decode();
            } else {
                using MemoryStream input = new(packed, cursor, length, false);
                using ZLibStream decoder = new(input, CompressionMode.Decompress);
                decoder.ReadExactly(target);
                if (decoder.ReadByte() != -1) { throw new InvalidDataException("Excess zlib output"); }
            }
            cursor += length;
        }
        if (cursor != packed.Length) { throw new InvalidDataException("Trailing block data"); }
        Cached = index;
    }

    /// @brief Copy one complete table or export, allowing a record to span adjacent chunks.
    internal byte[] Read(int start, int length) {
        if (start < 0 || length is < 1 or > 67108864) { throw new InvalidDataException("Invalid logical range"); }
        byte[] result = new byte[length];
        int written = 0;
        for (int i = 0; i < Directory.Length; i += 16) {
            long relative = (long)start + written - Word(Directory, i);
            if (relative < 0 || relative >= Word(Directory, i + 4)) { continue; }
            if (Cached != i) { Decode(i); }
            int amount = Math.Min(length - written, Buffer.Length - (int)relative);
            Buffer.AsSpan((int)relative, amount).CopyTo(result.AsSpan(written));
            written += amount;
            if (written == length) { return result; }
        }
        throw new InvalidDataException("Logical read outside archive");
    }
}
