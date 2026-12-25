using HelenCaptions;
using Microsoft.Data.Sqlite;

/// @brief Exercise public editing, lookup and rollback in an explicit scratch directory.
internal static class Checks {
    /// @brief Report the first violated invariant as a failing exit code.
    static void Require(bool value, string reason) {
        if (!value) {
            throw new InvalidDataException(reason);
        }
    }

    /// @brief Verify the expected error type without accepting other failures.
    static void Reject<T>(Action action) where T : Exception {
        try {
            action();
        } catch (T) {
            return;
        }
        throw new InvalidDataException("Expected " + typeof(T).Name);
    }

    /// @brief Create a clean test database per invocation and optionally check a real import in read-only mode.
    static int Main(string[] args) {
        if (args is ["--audit-visuals", string scratch]) {
            VisualAuditChecks.Verify(scratch);
            return 0;
        }
        if (args is ["--coverage", string directory]) {
            CoverageChecks.Verify(directory);
            return 0;
        }
        if (args is ["--arkham" or "--city-stereo", string original, string accessible]) {
            try {
                if (args[0] == "--city-stereo") {
                    CityStereoChecks.Verify(original, accessible);
                } else {
                    ArkhamChecks.Verify(original, accessible);
                }
                return 0;
            } catch (Exception error) when (error is SqliteException or InvalidDataException or IOException) {
                Console.Error.WriteLine(error.Message);
                return 1;
            }
        }
        if (args.Length is not (1 or 2 or 3 or 5) || !Directory.Exists(args[0])) {
            throw new ArgumentException("Pass an existing scratch directory and optionally the Asylum database and its coverage report, then the accessible database and export directory.");
        }
        string file = Path.Combine(args[0], Guid.NewGuid().ToString("N") + ".db");
        using (CaptionDatabase abandoned = CaptionDatabase.Create(file, "abandoned", "1")) {
            abandoned.AddEvent("unfinished", "author", "a", "a");
        }
        Require(!File.Exists(file), "Interrupted import created an empty output.");
        using (CaptionDatabase db = CaptionDatabase.Create(file, "silent", "1")) {
            db.AddEvent("door", "author", "door", "door");
            db.AddCue("door", "fx", "sound", 50, 500, null);
            db.SetText("door", "fx", "pt-BR", "[Portão se fechando]");
            db.AddCue("door", "line", "radio", 100, 700, "guide");
            db.ImportText("door", "line", "en", "Original");
            db.SetText("door", "line", "pt-BR", "É aqui.");
            db.SetSpeaker("guide", "pt-BR", "Guia", 0xAA44FF);
            db.SetText("door", "line", "en", "Revised");
            db.AddEvent("voice", "author", "variant", "voice", voiceType: "shared");
            db.AddCue("voice", "native", "dialogue", 0, null, null);
            db.ImportText("voice", "native", "en", "Unknown");
            Reject<SqliteException>(() => db.AddCue("door", "bad", "sound", 5, 5, null));
            Reject<SqliteException>(() => db.SetSpeaker("guide", "pt-BR", "Guia", 0x1000000));
            Reject<SqliteException>(() => db.SetText("door", "missing", "en", "No reference"));
            Reject<ArgumentException>(() => db.SetText("door", "line", "en", "  "));
            db.Commit();
        }
        Reject<IOException>(() => CaptionDatabase.Create(file, "another", "1").Dispose());
        using (CaptionDatabase edit = CaptionDatabase.Open(file, true)) {
            edit.SetText("door", "fx", "pt-BR", "Rollback");
        }
        using (CaptionDatabase db = CaptionDatabase.Open(file)) {
            Require(db.Read("door", "pt-BR", 49).Count == 0, "Early start");
            Require(db.Read("door", "pt-br", 50).Single().Text == "[Portão se fechando]", "Rollback or Unicode");
            Require(db.Read("door", "pt-BR", 100).Count == 2, "Overlapping lines");
            Caption line = db.Read("door", "pt-BR", 500).Single();
            Require(line.Name == "Guia" && line.Rgb == 0xAA44FF && line.Text == "É aqui.", "Speaker style");
            Require(db.Read("door", "pt-BR", 700).Count == 0, "Exclusive end");
            Require(db.Read("door", "de").Count == 0, "Cross-locale leakage");
            Require(db.Read("door", "en").Single().Text == "Revised", "Revision precedence");
            Require(db.Read("voice", "en", 0).Count == 0, "Untimed line cannot run indefinitely");
            Caption unknown = db.Read("voice", "en").Single();
            Require(unknown.SpeakerId == null && unknown.VoiceType == "shared", "Voice is not identity");
            Reject<InvalidOperationException>(() => db.SetText("door", "fx", "en", "Read-only"));
        }
        if (args.Length >= 2) {
            VerifyGame(args[1]);
        }
        if (args.Length >= 3) {
            NativeEnglishChecks.Verify(args[1], args[2]);
        }
        if (args.Length == 5) AccessibleChecks.Verify(args[1], args[3], args[4]);
        Console.WriteLine("Caption checks passed.");
        return 0;
    }

    /// @brief Check the elevator exchange and original movie overlap without duplicating copyrighted dialogue.
    static void VerifyGame(string file) {
        using CaptionDatabase db = CaptionDatabase.Open(file);
        string[] speakers = ["Joker", "Batman", "Joker", "Frank_Boles", "Joker", "Batman", "Joker", "Joker"];
        for (int i = 0; i < speakers.Length; ++i) {
            string key = $"wave:Maps/Max/Max_IntroParty_LOC_INT.upk#{14 + i}";
            Caption cue = db.Read(key, "en").Single();
            Require(cue.SpeakerId == speakers[i] && cue.EndMs == null, key);
        }
        const string movie = "movie:106_Joker_escapes";
        Require(db.Read(movie, "en", 6825).Count == 1, "Before overlap");
        Require(db.Read(movie, "en", 6826).Count == 2, "During overlap");
        Require(db.Read(movie, "en", 7400).Count == 1, "After overlap");
        Console.WriteLine("Asylum elevator and movie checks passed.");
    }
}
