using HelenCaptions;
using Microsoft.Data.Sqlite;
using System.Globalization;
using System.Net;
using System.Text.Json;

/// @brief Check accessibility metadata without accepting inferred speakers or rewriting any English subtitle.
internal static class AccessibleChecks {
    /// @brief Compare an observable result against a requirement of the verified English release.
    static void Check(bool valid, string reason) {
        if (!valid) throw new InvalidDataException(reason);
    }

    /// @brief Assert presentation metadata and all native rows against the strict database from the same build.
    public static void Verify(string native, string accessible, string folder) {
        using CaptionDatabase db = CaptionDatabase.Open(accessible);
        using SqliteConnection connection = new(new SqliteConnectionStringBuilder {
            DataSource = accessible, Mode = SqliteOpenMode.ReadOnly, Pooling = false
        }.ToString());
        connection.Open();
        using SqliteCommand sql = connection.CreateCommand();
        sql.CommandText = "ATTACH DATABASE $file AS original";
        sql.Parameters.AddWithValue("$file", Path.GetFullPath(native));
        sql.ExecuteNonQuery();
        foreach (string projection in new[] {
            "event_id, cue_id, locale, origin, body FROM wording",
            "event_id, id, start_ms, end_ms, speaker_id FROM cue",
            "* FROM event"
        }) {
            string baseline = projection.Replace("FROM ", "FROM original.");
            sql.CommandText = $"SELECT count(*) FROM (SELECT {projection} EXCEPT SELECT {baseline})";
            Check((long)sql.ExecuteScalar()! == 0, "Unexpected changes to " + projection);
            sql.CommandText = $"SELECT count(*) FROM (SELECT {baseline} EXCEPT SELECT {projection})";
            Check((long)sql.ExecuteScalar()! == 0, "Missing native " + projection);
        }
        sql.CommandText = "SELECT count(name) FROM localized_cue";
        Check((long)sql.ExecuteScalar()! == 1086, "Names must have native identities");
        sql.CommandText = "SELECT count(*) FROM localized_cue WHERE name IS NOT NULL AND speaker_id IS NULL";
        Check((long)sql.ExecuteScalar()! == 0, "Unattributed line labeled");
        sql.CommandText = "SELECT provenance FROM source WHERE id='audit:english'";
        using JsonDocument report = JsonDocument.Parse((string)sql.ExecuteScalar()!);
        JsonElement info = report.RootElement.GetProperty("accessibility");
        Check(info.GetProperty("names").GetProperty("localized").GetInt32() == 1018 &&
              info.GetProperty("names").GetProperty("raw").GetInt32() == 68, "Label provenance");
        Check(info.GetProperty("disabledWithText").GetArrayLength() == 21, "Suppressed text links");
        foreach (JsonElement key in info.GetProperty("disabledWithText").EnumerateArray()) {
            Check(db.Read(key.GetString()!, "en").Count > 0, "Missing suppressed text");
        }
        Check(db.Read("wave:Maps/Max/Max_B3_LOC_INT.upk#6", "en").Count == 0, "Text invented for missing wave");
        Check(db.Read("wave:Maps/Max/Max_B5_LOC_INT.upk#5", "en").Single().Kind == "dialogue", "Ambiguous thought");
        Check(db.Read("wave:Maps/Admin/Admin_A_LOC_INT.upk#5", "en").Single().Kind == "thought", "Thought flag");
        Check(db.Read("wave:Maps/Admin/Admin_B3_LOC_INT.upk#9", "en").Single().Kind == "radio", "Radio action");
        Caption joker = db.Read("wave:Maps/Max/Max_IntroParty_LOC_INT.upk#14", "en").Single();
        Caption batman = db.Read("wave:Maps/Max/Max_IntroParty_LOC_INT.upk#15", "en").Single();
        Check(joker.Name == "The Joker" && batman.Name == "Batman" && joker.Rgb != batman.Rgb, "Frontend identity");
        Check(db.Read("wave:Maps/Max/Max_IntroParty_LOC_INT.upk#14", "pt-BR").Count == 0, "Language leakage");
        sql.CommandText = "SELECT DISTINCT rgb FROM speaker";
        using SqliteDataReader colors = sql.ExecuteReader();
        while (colors.Read()) {
            int color = colors.GetInt32(0);
            double luminance = 0.2126 * Linear(color >> 16) + 0.7152 * Linear(color >> 8) + 0.0722 * Linear(color);
            Check((luminance + 0.05) / 0.05 >= 7, "Insufficient contrast on black");
        }
        string[] lines = File.ReadAllLines(Path.Combine(folder, "Gameplay.en.txt"));
        Check(lines.Count(s => s.Length > 0 && char.IsAsciiDigit(s[0])) == 3862, "Gameplay transcript coverage");
        Check(lines.Count(s => s.Contains(". [Thought] ")) == 165 && lines.Count(s => s.Contains(". [Radio] ")) == 152,
            "Channel labels");
        VerifyMovies(folder, db);
        Console.WriteLine("Accessible names, channels, dark-background contrast, transcripts and all 237 timed cues passed.");
    }

    /// @brief Convert a single eight-bit sRGB component to linear light for text contrast checks.
    static double Linear(int channel) {
        double value = (channel & 255) / 255d;
        return value <= 0.04045 ? value / 12.92 : Math.Pow((value + 0.055) / 1.055, 2.4);
    }

    /// @brief Compare every WebVTT interval, cue ID and escaped body with its exact timed SQLite record.
    static void VerifyMovies(string folder, CaptionDatabase db) {
        string[] tracks = Directory.GetFiles(folder, "*.en.vtt");
        Check(tracks.Length == 26, "Video track count");
        int total = 0;
        foreach (string path in tracks) {
            string movie = Path.GetFileName(path)[..^".en.vtt".Length];
            Caption[] cues = db.Read("movie:" + movie, "en").Where(c => c.EndMs.HasValue).ToArray();
            string[] blocks = File.ReadAllText(path).TrimEnd().Split("\n\n");
            Check(blocks[0] == "WEBVTT" && blocks.Length == cues.Length + 1 && cues.Length > 0, movie);
            for (int i = 0; i < cues.Length; ++i) {
                string[] fields = blocks[i + 1].Split('\n');
                Check(fields.Length == 3 && fields[0] == cues[i].Id, movie);
                string[] interval = fields[1].Split(" --> ");
                Check(interval.Length == 2 && Milliseconds(interval[0]) == cues[i].StartMs &&
                    Milliseconds(interval[1]) == cues[i].EndMs, movie);
                Check(WebUtility.HtmlDecode(fields[2]) == cues[i].Text.ReplaceLineEndings(" ").Trim(), movie);
                ++total;
            }
        }
        Check(total == 237, "Scheduled an unverified interval");
    }

    /// @brief Parse fixed-format millisecond clocks without accepting time-zone offsets.
    static long Milliseconds(string text) => TimeSpan.ParseExact(text, @"hh\:mm\:ss\.fff",
        CultureInfo.InvariantCulture).Ticks / TimeSpan.TicksPerMillisecond;
}