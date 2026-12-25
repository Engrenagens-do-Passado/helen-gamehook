using HelenCaptions;
using helengine.demake.unreal3;
using System.Buffers.Binary;
using System.Text.Json;

/// @brief Account for every INT wave and every video independently of what was observed in gameplay.
internal sealed class EnglishCoverage {
    /// @brief Group byte-identical PC payloads for counting only. Each export keeps its original metadata.
    readonly SortedDictionary<string, List<string>> Recordings = new(StringComparer.Ordinal);
    /// @brief An absent English subtitle says nothing about the audible contents of a wave.
    readonly HashSet<string> Missing = new(StringComparer.Ordinal);
    /// @brief Count wave texts carrying a native character identifier from the conversation graph.
    int Identified;
    /// @brief Inventory includes loading tips, empty timing tables and videos without timing data.
    public SortedDictionary<string, string> Movies { get; } = new(StringComparer.Ordinal);
    /// @brief These texts have a confirmed video key but the game specifies no interval.
    public List<string> Untimed { get; } = new();
    /// @brief Unreferenced localization keys are preserved verbatim as evidence without assigning them to a scene.
    public SortedDictionary<string, string> Unbound { get; } = new(StringComparer.Ordinal);
    /// @brief Count nonempty wave subtitles before any deduplication.
    public int NativeLines { get; private set; }
    /// @brief Count only positive, complete intervals linked by the game to a video and a nonempty INT string.
    public int TimedLines { get; private set; }

    /// @brief Hash only the encoded PC audio after validating the bulk descriptor and its absolute package offset.
    static string AudioHash(TaggedProperties properties) {
        ReadOnlySpan<byte> tail = properties.NativeTail.Span;
        if (tail.Length <= 64 || BinaryPrimitives.ReadInt32LittleEndian(tail[16..]) != 0 ||
            BinaryPrimitives.ReadInt32LittleEndian(tail[20..]) != tail.Length - 64 ||
            BinaryPrimitives.ReadInt32LittleEndian(tail[24..]) != tail.Length - 64 ||
            BinaryPrimitives.ReadInt32LittleEndian(tail[28..]) != properties.End + 32) {
            throw new InvalidDataException("Invalid GOTY PC speech bulk descriptor");
        }
        return PackageTable.Hash(tail[32..^32]);
    }

    /// @brief Index the exact event, including silent or uncaptioned exports, without copying text across recordings.
    public void Track(string eventId, string? actor, TaggedProperties properties, int count) {
        string hash = AudioHash(properties);
        if (!Recordings.TryGetValue(hash, out List<string>? events)) {
            events = new();
            Recordings.Add(hash, events);
        }
        events.Add(eventId);
        NativeLines += count;
        if (actor != null) Identified += count;
        if (count == 0) Missing.Add(eventId);
    }

    /// @brief A localization row with neither timestamp remains available only as untimed evidence.
    public void MovieLine(string eventId, string key, long? start) {
        if (start == null) Untimed.Add(eventId + "/" + key);
        else ++TimedLines;
    }

    /// @brief Validate this edition and keep the same report in SQLite and the optional standalone JSON.
    public string Finish(CaptionDatabase db, AsylumSpeech? speech) {
        int exports = Recordings.Values.Sum(group => group.Count);
        var gaps = Recordings.Where(p => p.Value.Any(Missing.Contains)).Select(p => new {
            sha256 = p.Key, events = p.Value.Where(Missing.Contains).ToArray()
        }).ToArray();
        if (exports != 4184 || NativeLines != 3862 || Identified != 1086 || Missing.Count != 322 ||
            gaps.Length != 235 || Movies.Count != 45 || TimedLines != 237 || Untimed.Count != 2 || Unbound.Count != 13) {
            throw new InvalidDataException($"Unexpected GOTY INT inventory: {exports} exports, {NativeLines} texts, " +
                $"{Identified} native credits, {Missing.Count} missing across {gaps.Length} recordings, " +
                $"{Movies.Count} movies, {TimedLines} timed, {Untimed.Count} untimed, {Unbound.Count} unbound");
        }
        string report = JsonSerializer.Serialize(new {
            edition = "GOTY-PC-576-21-INT", locale = "en",
            speech = new { exports, recordings = Recordings.Count, native = NativeLines, nativeCharacter = Identified,
                withoutText = Missing.Count, recordingsWithoutText = gaps.Length },
            cinema = new { timed = TimedLines, untimed = Untimed, unbound = Unbound, videos = Movies }, gaps,
            accessibility = speech?.Report()
        }, new JsonSerializerOptions {
            WriteIndented = true, DefaultIgnoreCondition = System.Text.Json.Serialization.JsonIgnoreCondition.WhenWritingNull
        });
        db.AddSource("audit:english", report);
        return report;
    }
}