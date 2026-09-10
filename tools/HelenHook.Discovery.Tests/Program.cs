using System.Security.Cryptography;
using HelenHook.Discovery;

namespace HelenHook.Discovery.Tests;

/** @brief Runs dependency-free offline parser and RVA regression fixtures with console-only failures. */
internal static class Program {
    /** @brief Verifies captured identity, both PE architectures and rejected ambiguous/malformed observations. */
    private static int Main(string[] arguments) {
        try {
            foreach (bool x64 in new[] { false, true }) {
                byte[] bytes = FixtureImageBuilder.Create(x64);
                PeImageSnapshot image = PeImageSnapshot.Parse(bytes);
                Require(image.Inspection.Sha256 == Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant(), "snapshot hash");
                Require(image.Inspection.Architecture == (x64 ? "x64" : "x86"), "architecture");
                Require(image.Inspection.PreferredImageBase == (x64 ? "0x140000000" : "0x400000"), "preferred base");
                Require(image.Inspection.Sections.Count == 2, "section count");
                RvaObservation observed = image.ReadRva(0x1000, 1);
                Require(observed.FileOffset == 0x200 && observed.ExpectedBytes == "2a" && observed.Status == "file-backed", "RVA mapping");
                Require(image.ReadRva(0, 2).ExpectedBytes == "4d5a", "header mapping");
                RvaObservation zero = image.ReadRva(0x1200, 16);
                Require(zero.Status == "zero-fill" && zero.FileOffset is null && zero.ExpectedBytes is null, "zero-fill is not disk data");
                bytes[0x200] = 0;
                Require(image.ReadRva(0x1000, 1).ExpectedBytes == "2a", "snapshot ownership");
                RejectRange(image, 0x11FF, 2);
                RejectRange(image, 0x1300, 1);
                RejectRange(image, 0x1FF, 2);
                RejectRange(image, uint.MaxValue, 2);
                RejectRange(image, 0x1000, 0);
                RejectRange(image, 0x1000, 257);
                byte[] valid = FixtureImageBuilder.Create(x64);
                for (int length = 0; length < valid.Length; length++) { Reject(valid[..length]); }
                byte[] overlap = FixtureImageBuilder.Create(x64);
                FixtureImageBuilder.Write32(overlap, (x64 ? 0x188 : 0x178) + 40 + 12, 0x1100);
                Reject(overlap);
                byte[] rawOverlap = FixtureImageBuilder.Create(x64);
                FixtureImageBuilder.Write32(rawOverlap, (x64 ? 0x188 : 0x178) + 40 + 20, 0x200);
                Reject(rawOverlap);
                byte[] outside = FixtureImageBuilder.Create(x64);
                FixtureImageBuilder.Write32(outside, (x64 ? 0x188 : 0x178) + 12, 0xFFFFFF00);
                Reject(outside);
                byte[] malformed = FixtureImageBuilder.Create(x64);
                malformed[0] = 0;
                Reject(malformed);
                byte[] smallHeaders = FixtureImageBuilder.Create(x64);
                FixtureImageBuilder.Write32(smallHeaders, 0xD4, 64);
                Reject(smallHeaders);
                byte[] searchBytes = FixtureImageBuilder.Create(x64);
                PeImageSnapshot search = PeImageSnapshot.Parse(searchBytes);
                Require(search.FindBytes(new byte[] { 0x2A }, 4).Status == "unique-candidate", "unique byte search");
                searchBytes[0x400] = 0x2A;
                PatternSearchReport repeated = PeImageSnapshot.Parse(searchBytes).FindBytes(new byte[] { 0x2A }, 4);
                Require(repeated.Status == "ambiguous" && repeated.CandidateCount == 2 && repeated.Candidates[1].Rva == 0x3000, "multiple sections");
                Require(search.FindBytes(new byte[] { 0xFE, 0xFF }, 4).Status == "none", "missing pattern");
                searchBytes[0x210] = 0xAB; searchBytes[0x211] = 0xAB; searchBytes[0x212] = 0xAB;
                PatternSearchReport overlapping = PeImageSnapshot.Parse(searchBytes).FindBytes(new byte[] { 0xAB, 0xAB }, 4);
                Require(overlapping.CandidateCount == 2 && overlapping.Candidates[0].Rva == 0x1010 && overlapping.Candidates[1].Rva == 0x1011, "overlapping matches");
                RejectSearch(search, Array.Empty<byte>(), 4);
                RejectSearch(search, new byte[65], 4);
                RejectSearch(search, new byte[] { 0 }, 2);
                RejectSearch(search, new byte[] { 0x2A }, 0);
                RejectSearch(search, new byte[] { 0x2A }, 129);
                byte[] excluded = new byte[1540];
                FixtureImageBuilder.Create(x64).CopyTo(excluded, 0);
                excluded[0x60] = 0xFE; excluded[0x61] = 0xED;
                excluded[1536] = 0xFE; excluded[1537] = 0xED;
                excluded[0x3FF] = 0xAA; excluded[0x400] = 0xBB;
                PeImageSnapshot excludedImage = PeImageSnapshot.Parse(excluded);
                Require(excludedImage.FindBytes(new byte[] { 0xFE, 0xED }, 4).CandidateCount == 0, "headers and overlay excluded");
                Require(excludedImage.FindBytes(new byte[] { 0xAA, 0xBB }, 4).CandidateCount == 0, "cross-section pattern excluded");
            }
            using StringWriter output = new();
            using StringWriter errors = new();
            int invalidCommand = DiscoveryCommand.Run(new[] { "write", "ignored.exe" }, output, errors);
            Require(invalidCommand != 0 && output.ToString().Length == 0 && errors.ToString().Contains("invalid-request"), "strict CLI refusal");
            foreach (string path in arguments) { CheckFile(path); }
            Console.WriteLine("{\"suite\":\"OfflineDiscovery\",\"outcome\":\"Pass\"}");
            return 0;
        } catch (Exception error) {
            Console.Error.WriteLine(error);
            return 1;
        }
    }

    /** @brief Exercises actual file capture and CLI JSON against explicitly supplied generated native artifacts. */
    private static void CheckFile(string path) {
        using StringWriter output = new();
        using StringWriter errors = new();
        Require(DiscoveryCommand.Run(new[] { "inspect", path }, output, errors) == 0 && errors.ToString().Length == 0, "CLI inspect");
        using System.Text.Json.JsonDocument report = System.Text.Json.JsonDocument.Parse(output.ToString());
        Require(report.RootElement.GetProperty("sha256").GetString() == Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(path))).ToLowerInvariant(), "CLI captured hash");
        output.GetStringBuilder().Clear();
        Require(DiscoveryCommand.Run(new[] { "read-rva", path, "0", "2" }, output, errors) == 0, "CLI RVA read");
        using System.Text.Json.JsonDocument observation = System.Text.Json.JsonDocument.Parse(output.ToString());
        Require(observation.RootElement.GetProperty("expectedBytes").GetString() == "4d5a", "CLI header bytes");
        output.GetStringBuilder().Clear();
        Require(DiscoveryCommand.Run(new[] { "read-rva", path, "ffffffff", "256" }, output, errors) != 0 && output.ToString().Length == 0, "CLI invalid RVA");
        output.GetStringBuilder().Clear();
        errors.GetStringBuilder().Clear();
        PeImageSnapshot image = PeImageSnapshot.Read(path);
        uint firstRva = image.Inspection.Sections[0].Rva;
        string pattern = image.ReadRva(firstRva, 64).ExpectedBytes ?? throw new InvalidOperationException("Expected generated code section");
        Require(DiscoveryCommand.Run(new[] { "find-bytes", path, pattern, "128" }, output, errors) == 0, "CLI byte search");
        using System.Text.Json.JsonDocument matches = System.Text.Json.JsonDocument.Parse(output.ToString());
        Require(matches.RootElement.GetProperty("candidateCount").GetInt32() >= 1, "CLI search evidence");
        output.GetStringBuilder().Clear();
        Require(DiscoveryCommand.Run(new[] { "find-bytes", path, "zz", "128" }, output, errors) == 2 && output.ToString().Length == 0, "CLI malformed pattern");
    }

    /** @brief Requires a malformed image to fail explicitly rather than return a partial inspection. */
    private static void Reject(byte[] bytes) {
        try { PeImageSnapshot.Parse(bytes); }
        catch (InvalidDataException) { return; }
        throw new InvalidOperationException("Invalid image was accepted");
    }

    /** @brief Requires an invalid or mixed-backing observation to fail without synthesizing bytes. */
    private static void RejectRange(PeImageSnapshot image, uint rva, int length) {
        try { image.ReadRva(rva, length); }
        catch (InvalidDataException) { return; }
        throw new InvalidOperationException("Invalid RVA range was accepted");
    }

    /** @brief Ensures search limits fail explicitly rather than emitting incomplete candidate evidence. */
    private static void RejectSearch(PeImageSnapshot image, byte[] pattern, int maximum) {
        try { image.FindBytes(pattern, maximum); }
        catch (InvalidDataException) { return; }
        throw new InvalidOperationException("Invalid or over-budget search was accepted");
    }

    /** @brief Raises a named regression failure while preserving the original assertion context. */
    private static void Require(bool condition, string name) {
        if (!condition) { throw new InvalidOperationException(name); }
    }
}
