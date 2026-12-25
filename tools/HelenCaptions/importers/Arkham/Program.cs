using System.Text.RegularExpressions;
using HelenCaptions;
using static ArkhamArchive;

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
        string app = title switch { "origins" => "209000", "city" => "200260", "knight" => "208650",
            _ => throw new ArgumentException("Unknown game") };
        string build = title switch { "origins" => "243683", "city" => "3718300", _ => "13250859" };
        uint stamp = title switch { "origins" => 0x008a0327, "city" => 0x00650325, _ => 0x80e3035f };
        string acf = File.ReadAllText(Path.Combine(args[1], "appmanifest_" + app + ".acf"));
        string folder = Field(acf, "installdir");
        if (Field(acf, "appid") != app || Field(acf, "buildid") != build || Field(acf, "StateFlags") != "4" ||
            Path.GetFileName(folder) != folder || folder is "." or "..") {
            throw new InvalidDataException("Wrong Steam edition or incomplete installation");
        }
        string root = Path.Combine(args[1], "common", folder, title == "origins" ? "SinglePlayer" : "", title == "origins" ? "BMGame" : "BmGame");
        string directory = Path.Combine(root, "CookedPCConsole");
        using CaptionDatabase db = CaptionDatabase.Create(args[2], "batman-arkham-" + title, "steam-" + build);
        OriginsNames? names = title is "origins" or "city" ? new OriginsNames(root) : null;
        SpeakerCredits credits = new(names, accessible);
        int inspected = 0;
        foreach (string file in Directory.GetFiles(directory, "*.upk").Order(StringComparer.Ordinal)) {
            string name = Path.GetFileName(file);
            if (name.StartsWith("fonts_", StringComparison.OrdinalIgnoreCase) ||
                name.StartsWith("RefShaderCache-", StringComparison.Ordinal) ||
                name.StartsWith("CombinedShaderCache-", StringComparison.Ordinal) ||
                name is "GlobalPersistentCookerData.upk" or "GuidCache.upk" ||
                title == "city" && name == "UnrealX.upk" ||
                title == "origins" && name == "Playable_BmCash_SF.upk" && new FileInfo(file).Length == 0) {
                Console.WriteLine("Excluded " + name);
                continue;
            }
            try {
                using FileStream stream = File.OpenRead(file);
                byte[] header = new byte[117];
                stream.ReadExactly(header);
                if ((uint)Word(header, 0) != Signature || (uint)Word(header, 4) != stamp) {
                    throw new InvalidDataException("Unexpected UE3 edition");
                }
                ArkhamPackage package = new(stream, header);
                package.Import(db, credits, stream, title, accessible);
                ++inspected;
            } catch (Exception error) {
                Console.Error.WriteLine(name + " " + error);
                return 1;
            }
        }
        int expected = title switch { "origins" => 2365, "city" => 2640, _ => 3259 };
        if (inspected != expected) { throw new InvalidDataException($"Expected {expected} packages, found {inspected}"); }
        if (args.Length >= 4) { MovieSubtitles.Load(db, root, title, credits, stereo); }
        db.Commit();
        Console.WriteLine($"{title} packages inspected: {inspected}");
        return 0;
    }

    /// @brief Read a quoted Steam manifest scalar and reject absent metadata.
    static string Field(string content, string name) {
        Match item = Regex.Match(content, "\"" + name + "\"\\s+\"([^\"]+)\"");
        return item.Success ? item.Groups[1].Value : throw new InvalidDataException("Missing " + name);
    }
}
