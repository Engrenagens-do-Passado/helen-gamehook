using HelenCaptions;

/// @brief Build one isolated HelenCaptions database for a supported base-game Steam installation.
internal static class Program {
    /// @brief Bind the package layout to a specific Steam manifest before reading localized dialogue.
    static int Main(string[] args) {
        try {
            return Run(args);
        } catch (Exception error) when (error is IOException or InvalidDataException or ArgumentException or UnauthorizedAccessException or Microsoft.Data.Sqlite.SqliteException) {
            Console.Error.WriteLine(error.Message);
            return 1;
        }
    }

    /// @brief Select the installed game and publish the database only after the package census agrees.
    static int Run(string[] args) {
        if (args is ["--audit-visuals", ..]) { return ArkhamVisualAudit.Run(args); }
        if (args is ["--audit-gaps", ..]) { return GapAudit.Run(args); }
        if (args is ["--audit-asylum-gaps", ..]) { return AsylumGapAudit.Run(args); }
        if (args is ["--coverage", ..]) {
            return ArkhamCoverage.Run(args);
        }
        if (args is ["--knight-hud", string folderPath, string database, string indexPath]) {
            return KnightHudIndex.Build(folderPath, database, indexPath);
        }
        bool stereo = args is ["city", _, _, "--accessible" or "--movies", "--stereo"];
        bool accessible = args is [_, _, _, "--accessible", ..];
        if (args.Length != 3 && !stereo && args is not [_, _, _, "--accessible" or "--movies"]) {
            throw new ArgumentException("Arkham <origins|city|knight> <steamapps> <new.db> [--movies|--accessible] [--stereo (city only)] or Arkham --knight-hud <BmGame> <catalog.db> <new.hkh>");
        }
        string title = args[0];
        ArkhamInstallation installation = new(title, args[1]);
        using CaptionDatabase db = CaptionDatabase.Create(args[2], "batman-arkham-" + title, "steam-" + installation.Build);
        OriginsNames? names = title is "origins" or "city" ? new OriginsNames(installation.Root) : null;
        SpeakerCredits credits = new(names, accessible);
        int inspected = installation.Inspect((package, stream) => package.Import(db, credits, stream, title, accessible));
        if (args.Length >= 4) { MovieSubtitles.Load(db, installation.Root, title, credits, stereo); }
        db.Commit();
        Console.WriteLine($"{title} packages inspected: {inspected}");
        return 0;
    }
}
