using System.Buffers.Binary;
using System.IO.Compression;
using System.Security.Cryptography;
using System.Text;

/// @brief Read only the DIN outlines and advances from the original Knight 13250859 English font.
internal sealed class KnightHudFont {
    /// @brief Asset identity covers both compressed layers and the exact offsets used below.
    const string Digest = "6849BECB7013C5B699F95545B671C398E96011C3E77AA8592CFC0D16D5D84037";
    /// @brief Native glyph em height at 1280 by 720, divided by DefineFont3 units per em.
    internal const double Scale = 16.875 / 20480;
    /// @brief Code points and original outlines, decoded once per index creation.
    readonly Dictionary<char,KnightHudGlyph> Glyphs = [];

    /// @brief Validate the installed package before reading the two compressed blocks containing its CFX stream.
    internal KnightHudFont(string package) {
        byte[] bytes = File.ReadAllBytes(package);
        if (Convert.ToHexString(SHA256.HashData(bytes)) != Digest) { throw new InvalidDataException("Wrong Knight fonts_en.upk"); }
        byte[] asset = new byte[210778];
        int input = 474 + 32;
        for (int i = 0; i < 2; ++i) {
            int size = ArkhamArchive.Word(bytes, 474 + 16 + 8 * i);
            using MemoryStream packed = new(bytes, input, size, false);
            using ZLibStream decoder = new(packed, CompressionMode.Decompress);
            decoder.ReadExactly(asset.AsSpan(i * 131072, ArkhamArchive.Word(bytes, 474 + 20 + 8 * i)));
            input += size;
        }
        if (!asset.AsSpan(34,3).SequenceEqual("CFX"u8)) { throw new InvalidDataException("Missing font movie"); }
        byte[] tags = new byte[ArkhamArchive.Word(asset,38) - 8];
        using MemoryStream compressed = new(asset, 42, asset.Length - 42, false);
        using ZLibStream swf = new(compressed, CompressionMode.Decompress);
        swf.ReadExactly(tags);
        int pos = (5 + 4 * (tags[0] >> 3) + 7) / 8 + 4;
        while (pos < tags.Length) {
            int header = BinaryPrimitives.ReadUInt16LittleEndian(tags.AsSpan(pos));
            pos += 2;
            int length = header & 63;
            if (length == 63) { length = ArkhamArchive.Word(tags,pos); pos += 4; }
            if (header >> 6 == 75 && tags[pos] == 3) {
                Load(tags.AsSpan(pos,length));
                return;
            }
            pos += length;
        }
        throw new InvalidDataException("Missing Knight HUD font");
    }

    /// @brief Accept only the expected DefineFont3 variant with wide codes, offsets and layout metrics.
    void Load(ReadOnlySpan<byte> data) {
        int table = data[4] + 7;
        if (data[2] != 0x8c || Encoding.ASCII.GetString(data.Slice(5,data[4])).TrimEnd('\0') != "DIN Next LT Pro Condensed") {
            throw new InvalidDataException("Unexpected Knight HUD font");
        }
        int count = BinaryPrimitives.ReadUInt16LittleEndian(data[(table-2)..]);
        int codes = table + ArkhamArchive.Word(data, table + 4 * count);
        for (int i = 0; i < count; ++i) {
            char code = (char)BinaryPrimitives.ReadUInt16LittleEndian(data[(codes + 2*i)..]);
            if (code < ' ' || code > 127 && "’‘…“”–—".IndexOf(code) < 0) { continue; }
            int start = table + ArkhamArchive.Word(data, table + 4*i);
            int end = table + ArkhamArchive.Word(data, table + 4*i + 4);
            int advance = BinaryPrimitives.ReadInt16LittleEndian(data[(codes + 2*count + 6 + 2*i)..]);
            Glyphs.Add(code,new KnightHudGlyph(data[start..end].ToArray(),advance));
        }
    }

    /// @brief Return the native advance only for a supported single-line literal, without text substitution.
    internal double Measure(string text) {
        if (!text.All(Glyphs.ContainsKey) || text.IndexOfAny(['<','>']) >= 0) { return 0; }
        return text.Sum(c => Glyphs[c].Advance) * Scale;
    }

    /// @brief Encode sixteen vertical samples per column at two horizontal positions a half pixel apart.
    internal void WriteMask(BinaryWriter writer, string text, double length) {
        int width = (int)Math.Ceiling(length);
        writer.Write(length);
        for (int phase = 0; phase < 2; ++phase) {
            byte[] result = new byte[width * 20];
            double origin = phase * 0.5;
            foreach (char c in text) {
                Glyphs[c].Draw(result, width, origin);
                origin += Glyphs[c].Advance * Scale;
            }
            for (int x = 0; x < width; ++x) {
                int column = 0;
                for (int y = 0; y < 16; ++y) {
                    if (result[(y + 3) * width + x] >= 32) { column |= 1 << y; }
                }
                writer.Write((ushort)column);
            }
        }
    }
}
