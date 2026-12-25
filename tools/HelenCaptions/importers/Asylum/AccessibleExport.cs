using System.Globalization;
using System.Text;
using System.Text.Json;
using HelenCaptions;

/// @brief Export plain English text for assistive reading and independent timed tracks without touching Bink files.
internal static class AccessibleExport {
    /// @brief Format native milliseconds without rounding, culture-dependent separators or time-zone conversion.
    static string Timestamp(long milliseconds) {
        return FormattableString.Invariant($"{milliseconds / 3600000:D2}:{milliseconds / 60000 % 60:D2}:{milliseconds / 1000 % 60:D2}.{milliseconds % 1000:D3}");
    }

    /// @brief Keep cue bodies as text. Original wrapped lines must not introduce an empty WebVTT block.
    static string Plain(string body) => body.ReplaceLineEndings(" ").Trim();

    /// @brief Repeated package exports remain separate. Event order is archival, not an invented playthrough.
    static void Speech(TextWriter reader, CaptionDatabase db, JsonElement packages, AsylumNames names) {
        reader.WriteLine("Gameplay by package and export ID. Alternate recordings and repeated lines are included.");
        reader.WriteLine("Names are from the English interface. Square brackets mark an exact character ID when the interface has no matching name.");
        reader.WriteLine("Radio and thought labels come from game actions. Unidentified speakers remain unlabeled.");
        reader.WriteLine();
        foreach (JsonElement package in packages.EnumerateArray()) {
            string source = package.GetProperty("localized").GetString()!;
            bool started = false;
            foreach (JsonElement wave in package.GetProperty("waves").EnumerateArray()) {
                if (wave.GetProperty("subtitleCount").GetInt32() == 0) continue;
                int id = wave.GetProperty("id").GetInt32();
                string key = FormattableString.Invariant($"wave:{source}#{id}");
                foreach (Caption cue in db.Read(key, "en")) {
                    if (!started) {
                        reader.WriteLine("Package " + source);
                        started = true;
                    }
                    string channel = cue.Kind switch {
                        "thought" => "[Thought] ", "radio" => "[Radio] ", "dialogue" => "",
                        _ => throw new InvalidDataException($"Unexpected channel at {key}")
                    };
                    string label = "";
                    if (cue.Name != null && cue.SpeakerId != null) {
                        label = names.IsRaw(cue.SpeakerId) ? "[" + cue.SpeakerId + "] " : cue.Name + " — ";
                    }
                    reader.WriteLine(id.ToString(CultureInfo.InvariantCulture) + ". " + channel + label + Plain(cue.Text));
                    reader.WriteLine();
                }
            }
        }
    }

    /// @brief Preserve cue overlaps and explicit boundaries. Never schedule unused or untimed text.
    static void Movies(TextWriter reader, CaptionDatabase db, EnglishCoverage coverage, string folder) {
        reader.WriteLine("Cinematics in file order");
        foreach (KeyValuePair<string, string> movie in coverage.Movies) {
            if (movie.Value != "dialogue") continue;
            IReadOnlyList<Caption> cues = db.Read("movie:" + movie.Key, "en");
            reader.WriteLine();
            reader.WriteLine(movie.Key);
            using StreamWriter track = Create(Path.Combine(folder, movie.Key + ".en.vtt"));
            track.NewLine = "\n";
            track.WriteLine("WEBVTT");
            track.WriteLine();
            foreach (Caption cue in cues) {
                if (cue.StartMs is not long start || cue.EndMs is not long end) continue;
                string body = Plain(cue.Text);
                reader.WriteLine(Timestamp(start) + "  " + body);
                track.WriteLine(cue.Id);
                track.WriteLine(Timestamp(start) + " --> " + Timestamp(end));
                track.WriteLine(body.Replace("&", "&amp;").Replace("<", "&lt;").Replace(">", "&gt;"));
                track.WriteLine();
            }
        }
    }

    /// @brief Refuse existing output files, even if the directory was created concurrently.
    static StreamWriter Create(string path) => new(new FileStream(path, FileMode.CreateNew, FileAccess.Write), new UTF8Encoding(false));

    /// @brief Read the same uncommitted SQLite transaction that produced the validated report.
    public static void Write(string folder, CaptionDatabase db, JsonElement packages, EnglishCoverage coverage, AsylumNames names) {
        if (Path.Exists(folder)) throw new IOException("Choose a new directory for the caption export.");
        Directory.CreateDirectory(folder);
        using StreamWriter gameplay = Create(Path.Combine(folder, "Gameplay.en.txt"));
        using StreamWriter movies = Create(Path.Combine(folder, "Cinematics.en.txt"));
        Speech(gameplay, db, packages, names);
        Movies(movies, db, coverage, folder);
    }
}