using System.Reflection.PortableExecutable;
using System.Security.Cryptography;

namespace HelenHook.Discovery;

/** @brief Captures bounded PE bytes and serves deterministic identity/layout observations without loading code. */
public sealed class PeImageSnapshot {
    /** @brief Maximum supported input size, checked before allocation or copying. */
    public const int MaximumFileBytes = 256 * 1024 * 1024;
    /** @brief Privately owned immutable snapshot; caller buffers are never retained. */
    private readonly byte[] Bytes;

    /** @brief Stores a fully validated owned buffer and its immutable inspection. */
    private PeImageSnapshot(byte[] bytes, ImageInspection inspection) {
        Bytes = bytes;
        Inspection = inspection;
    }

    /** @brief Describes the same snapshot used by every subsequent RVA observation. */
    public ImageInspection Inspection { get; }

    /** @brief Captures one explicitly selected ordinary file with writing/deletion sharing denied. */
    public static PeImageSnapshot Read(string path) {
        using FileStream input = new(path, FileMode.Open, FileAccess.Read, FileShare.Read);
        long length = input.Length;
        if (length < 64 || length > MaximumFileBytes) { throw new InvalidDataException("Executable size is outside the 64-byte to 256-MiB limit."); }
        byte[] bytes = new byte[checked((int)length)];
        input.ReadExactly(bytes);
        if (input.ReadByte() != -1) { throw new InvalidDataException("Input length changed during capture."); }
        return ParseOwned(bytes);
    }

    /** @brief Copies a caller-owned image before parsing, preventing later caller mutations from changing observations. */
    public static PeImageSnapshot Parse(ReadOnlySpan<byte> bytes) {
        if (bytes.Length < 64 || bytes.Length > MaximumFileBytes) { throw new InvalidDataException("Executable snapshot size is outside the supported limit."); }
        return ParseOwned(bytes.ToArray());
    }

    /** @brief Maps a wholly contained range to captured disk bytes or explicit zero-fill; rejects gaps and mixed backing. */
    public RvaObservation ReadRva(uint rva, int length) {
        if (length < 1 || length > 256) { throw new InvalidDataException("Observation length must be 1 through 256 bytes."); }
        ulong end = (ulong)rva + (uint)length;
        if (end > Inspection.ImageSize) { throw new InvalidDataException("RVA range exceeds image extent."); }
        if (rva < Inspection.HeaderSize) {
            if (end > Inspection.HeaderSize) { throw new InvalidDataException("RVA range crosses the header boundary."); }
            return Observe(rva, length, rva);
        }
        foreach (SectionInfo section in Inspection.Sections) {
            ulong sectionEnd = (ulong)section.Rva + Math.Max(section.VirtualSize, section.RawSize);
            if (rva < section.Rva || (ulong)rva >= sectionEnd) { continue; }
            if (end > sectionEnd) { throw new InvalidDataException("RVA range crosses a section boundary."); }
            ulong delta = (ulong)rva - section.Rva;
            if (delta >= section.RawSize) { return Observe(rva, length, null); }
            if (delta + (uint)length > section.RawSize) { throw new InvalidDataException("RVA range mixes disk bytes and zero-fill."); }
            return Observe(rva, length, checked((long)(section.RawOffset + delta)));
        }
        throw new InvalidDataException("RVA range is not backed by headers or a section.");
    }

    /** @brief Searches exact bytes in section-backed disk data, including overlapping matches but never partial result lists. */
    public PatternSearchReport FindBytes(ReadOnlySpan<byte> pattern, int maximumCandidates) {
        if (pattern.Length < 1 || pattern.Length > 64 || maximumCandidates < 1 || maximumCandidates > 128) {
            throw new InvalidDataException("Patterns require 1 through 64 bytes and a candidate limit of 1 through 128.");
        }
        List<RvaObservation> candidates = new();
        foreach (SectionInfo section in Inspection.Sections) {
            if (section.RawSize == 0) { continue; }
            ReadOnlySpan<byte> data = Bytes.AsSpan(checked((int)section.RawOffset), checked((int)section.RawSize));
            int cursor = 0;
            while (cursor <= data.Length - pattern.Length) {
                int relative = data[cursor..].IndexOf(pattern);
                if (relative < 0) { break; }
                int offset = cursor + relative;
                if (candidates.Count == maximumCandidates) { throw new InvalidDataException("Candidate limit exceeded; narrow the byte pattern. No partial results returned."); }
                candidates.Add(ReadRva(checked(section.Rva + (uint)offset), pattern.Length));
                cursor = offset + 1;
            }
        }
        return new PatternSearchReport {
            Sha256 = Inspection.Sha256, Pattern = Convert.ToHexString(pattern).ToLowerInvariant(), Candidates = candidates.AsReadOnly()
        };
    }

    /** @brief Produces a read-only observation without inventing bytes for uninitialized virtual storage. */
    private RvaObservation Observe(uint rva, int length, long? offset) {
        return new RvaObservation {
            Sha256 = Inspection.Sha256, Rva = rva, Length = length,
            Status = offset.HasValue ? "file-backed" : "zero-fill", FileOffset = offset,
            ExpectedBytes = offset.HasValue ? Convert.ToHexString(Bytes.AsSpan(checked((int)offset.Value), length)).ToLowerInvariant() : null
        };
    }

    /** @brief Validates the framework-parsed layout before publishing any result; normalizes malformed PE errors. */
    private static PeImageSnapshot ParseOwned(byte[] bytes) {
        try {
            using MemoryStream stream = new(bytes, writable: false);
            using PEReader reader = new(stream);
            PEHeaders headers = reader.PEHeaders;
            PEHeader pe = headers.PEHeader ?? throw new InvalidDataException("COFF objects are not executable images.");
            string architecture;
            if (headers.CoffHeader.Machine == Machine.I386 && pe.Magic == PEMagic.PE32) { architecture = "x86"; }
            else if (headers.CoffHeader.Machine == Machine.Amd64 && pe.Magic == PEMagic.PE32Plus) { architecture = "x64"; }
            else { throw new InvalidDataException("Only matching x86/PE32 and x64/PE32+ images are supported."); }
            long tableEnd = headers.CoffHeaderStartOffset + 20L + headers.CoffHeader.SizeOfOptionalHeader + 40L * headers.SectionHeaders.Length;
            if (headers.SectionHeaders.Length < 1 || headers.SectionHeaders.Length > 96 ||
                pe.SizeOfHeaders < tableEnd || pe.SizeOfHeaders > bytes.Length || pe.SizeOfImage < pe.SizeOfHeaders) {
                throw new InvalidDataException("Invalid header or image extent.");
            }
            List<SectionInfo> sections = new();
            foreach (SectionHeader section in headers.SectionHeaders) {
                if (section.VirtualAddress < 0 || section.VirtualSize < 0 || section.PointerToRawData < 0 || section.SizeOfRawData < 0) {
                    throw new InvalidDataException("Section fields exceed supported bounds.");
                }
                SectionInfo info = new() {
                    Name = section.Name, Rva = (uint)section.VirtualAddress, VirtualSize = (uint)section.VirtualSize,
                    RawOffset = (uint)section.PointerToRawData, RawSize = (uint)section.SizeOfRawData,
                    Characteristics = (uint)section.SectionCharacteristics
                };
                ulong extent = Math.Max(info.VirtualSize, info.RawSize);
                if (info.Rva < pe.SizeOfHeaders || (ulong)info.Rva + extent > (uint)pe.SizeOfImage ||
                    (info.RawSize > 0 && (info.RawOffset < pe.SizeOfHeaders || (ulong)info.RawOffset + info.RawSize > (ulong)bytes.Length))) {
                    throw new InvalidDataException("Section extent is outside captured file/image bounds.");
                }
                foreach (SectionInfo previous in sections) {
                    if (Overlaps(info.Rva, extent, previous.Rva, Math.Max(previous.VirtualSize, previous.RawSize)) ||
                        Overlaps(info.RawOffset, info.RawSize, previous.RawOffset, previous.RawSize)) {
                        throw new InvalidDataException("Ambiguous overlapping section extents.");
                    }
                }
                sections.Add(info);
            }
            ImageInspection inspection = new() {
                Sha256 = Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant(), FileSize = bytes.Length,
                Architecture = architecture, PreferredImageBase = $"0x{pe.ImageBase:x}",
                ImageSize = (uint)pe.SizeOfImage, HeaderSize = (uint)pe.SizeOfHeaders, Sections = sections.AsReadOnly()
            };
            return new PeImageSnapshot(bytes, inspection);
        } catch (BadImageFormatException error) { throw new InvalidDataException("Malformed PE image.", error); }
    }

    /** @brief Compares bounded half-open ranges using widened arithmetic; empty ranges never overlap. */
    private static bool Overlaps(ulong first, ulong firstLength, ulong second, ulong secondLength) {
        return firstLength > 0 && secondLength > 0 && first < second + secondLength && second < first + firstLength;
    }
}
