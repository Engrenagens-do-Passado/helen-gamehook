using System.Buffers.Binary;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using HelenCaptions;

/// @brief Import only the subtitle packets from the three verified Steam games' base USM files.
internal static class MovieSubtitles {
    /// @brief Reject bad UTF-8 rather than substituting replacement characters in dialogue.
    static readonly UTF8Encoding Utf8 = new(false, true);

    /// @brief Only these additional campaign files in City 3718300 have fully verified subtitle packets.
    static readonly string[] CityStereoFiles = [
        "0_CW_Intro", "1_01", "1_02", "2_01", "2_03_PT1", "2_03_PT2", "3_04", "3_05", "3_06", "3_07",
        "4_09", "4_10_Pt1", "4_10_Pt2", "5_11", "5_12", "6_13", "6_14", "7_15", "8_16", "8_17"
    ];

    /// @brief Preserve the embedded millisecond clocks, including overlapping and language-specific intervals.
    internal static void Load(CaptionDatabase db, string root, string title, SpeakerCredits credits, bool stereo) {
        CityMovieText? city = title == "city" ? new CityMovieText(root) : null;
        string directory = Path.Combine(root, "Movies");
        IEnumerable<string> movies = Directory.GetFiles(directory, "*.usm").Order(StringComparer.Ordinal);
        if (stereo) {
            if (city == null) { throw new ArgumentException("MoviesStereo requires City 3718300"); }
            Console.Error.WriteLine("City MoviesStereo: 0_01 excluded (conflicting durations and invalid packets). PDLC uses Movies only.");
            movies = movies.Concat(CityStereoFiles.Select(name => Path.Combine(root, "MoviesStereo", name + ".usm")));
        }
        int tracks = 0;
        int english = 0;
        int portuguese = 0;
        foreach (string path in movies) {
            bool campaignMovie = Path.GetDirectoryName(path) != directory;
            string id = "movie:" + Path.GetFileNameWithoutExtension(path);
            using FileStream file = new(path, FileMode.Open, FileAccess.Read, FileShare.Read, 1048576, FileOptions.SequentialScan);
            using IncrementalHash digest = IncrementalHash.CreateHash(HashAlgorithmName.SHA256);
            List<MovieLine> lines = [];
            byte[] header = new byte[32];
            while (file.Position < file.Length) {
                file.ReadExactly(header);
                long end = file.Position - 24 + BinaryPrimitives.ReadUInt32BigEndian(header.AsSpan(4));
                if (end < file.Position || end > file.Length) { throw new InvalidDataException("Invalid packet in " + id); }
                if (header.AsSpan(0, 4).SequenceEqual("@SBT"u8) && header[15] == 0) {
                    int padding = BinaryPrimitives.ReadUInt16BigEndian(header.AsSpan(10));
                    long length = end - file.Position - padding;
                    if (header[9] != 24 || length is < 20 or > 65536) {
                        throw new InvalidDataException("Invalid subtitle extent in " + id);
                    }
                    byte[] bytes = new byte[length];
                    file.ReadExactly(bytes);
                    digest.AppendData(bytes);
                    int language = ArkhamArchive.Word(bytes, 0);
                    string locale = ArkhamLanguages.Movie(title, language);
                    lines.Add(Parse(bytes, locale, title));
                    if (locale == "en") { ++english; } else if (locale == "pt-BR") { ++portuguese; }
                }
                file.Position = end;
            }
            if (campaignMovie && lines.Select(line => line.Locale).Distinct(StringComparer.Ordinal).Count() != 11) {
                throw new InvalidDataException("Missing City campaign subtitle languages in " + id);
            }
            if (lines.Count == 0) { continue; }
            string name = Path.GetFileName(path);
            string subtitleSha256 = Convert.ToHexStringLower(digest.GetHashAndReset());
            db.AddSource(id, campaignMovie
                ? JsonSerializer.Serialize(new { name, subtitleSha256, file.Length, directory = "MoviesStereo" })
                : JsonSerializer.Serialize(new { name, subtitleSha256, file.Length }));
            db.AddEvent(id, id, name, name);
            Dictionary<string, string?> intervals = [];
            foreach (MovieLine line in lines) {
                string key = FormattableString.Invariant($"{line.Start}-{line.End}");
                string? character = null;
                string body = city == null ? line.Text : city.Resolve(line, out character);
                if (intervals.TryAdd(key, character)) {
                    db.AddCue(id, key, "dialogue", line.Start, line.End, credits.Register(db, character, null));
                } else if (intervals[key] != character) {
                    throw new InvalidDataException($"Conflicting speaker for {id} at {key}");
                }
                db.ImportText(id, key, line.Locale, body);
            }
            ++tracks;
        }
        Console.WriteLine($"USM {title}: {tracks} tracks, {english} en, {portuguese} pt-BR");
    }

    /// @brief Decode the CRI little-endian payload independently of the big-endian packet framing.
    internal static MovieLine Parse(ReadOnlySpan<byte> data, string locale, string title) {
        if (data.Length < 21 || ArkhamArchive.Word(data, 4) != 1000 || ArkhamArchive.Word(data, 16) != data.Length - 20 ||
            data[^1] != 0) { throw new InvalidDataException("Invalid USM subtitle"); }
        int start = ArkhamArchive.Word(data, 8);
        int duration = ArkhamArchive.Word(data, 12);
        if (start < 0 || duration <= 0) { throw new InvalidDataException("Invalid USM interval"); }
        string text = Utf8.GetString(data[20..]).TrimEnd('\0');
        if (title != "knight") {
            int separator = text.IndexOf('|');
            if (separator <= 0 || !decimal.TryParse(text.AsSpan(0, separator),
                System.Globalization.NumberStyles.AllowDecimalPoint, System.Globalization.CultureInfo.InvariantCulture,
                out decimal seconds) || Math.Abs(seconds * 1000 - duration) > 1) {
                throw new InvalidDataException($"Inconsistent duration {duration} at {start}");
            }
            text = text[(separator + 1)..];
        }
        if (text.Contains('\0') || string.IsNullOrWhiteSpace(text)) { throw new InvalidDataException("Invalid USM text"); }
        return new MovieLine(locale, start, checked(start + duration), text);
    }
}
