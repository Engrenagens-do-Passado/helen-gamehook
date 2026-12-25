using System.Text.RegularExpressions;
using static ArkhamArchive;

/// @brief Bind both imports and gap audits to the same Steam edition, package exclusions and census.
internal sealed class ArkhamInstallation {
    /// @brief Version marker serialized in every supported UE3 package header for this title.
    readonly uint Stamp;
    /// @brief Short game name selecting the release-specific package layout.
    readonly string Title;
    /// @brief Verified Steam build number, without a catalog prefix.
    internal string Build { get; }
    /// @brief Directory containing the entire installation, including the single-player directory if present.
    internal string Installation { get; }
    /// @brief Game content directory under the edition-specific root.
    internal string Root { get; }

    /// @brief Refuse unknown games, incomplete installations and unexpected manifest versions.
    internal ArkhamInstallation(string title, string steamapps) {
        Title = title;
        string app = title switch { "origins" => "209000", "city" => "200260", "knight" => "208650",
            _ => throw new ArgumentException("Unknown game") };
        Build = title switch { "origins" => "243683", "city" => "3718300", _ => "13250859" };
        Stamp = title switch { "origins" => 0x008a0327, "city" => 0x00650325, _ => 0x80e3035f };
        string manifest = File.ReadAllText(Path.Combine(steamapps, "appmanifest_" + app + ".acf"));
        string folder = Field(manifest, "installdir");
        if (Field(manifest, "appid") != app || Field(manifest, "buildid") != Build || Field(manifest, "StateFlags") != "4" ||
            Path.GetFileName(folder) != folder || folder is "." or "..") {
            throw new InvalidDataException("Wrong Steam edition or incomplete installation");
        }
        Installation = Path.GetFullPath(Path.Combine(steamapps, "common", folder));
        Root = Path.Combine(Installation, title == "origins" ? "SinglePlayer" : "", title == "origins" ? "BMGame" : "BmGame");
    }

    /// @brief Visit every supported export table with its stream open, rejecting an incomplete scan.
    internal int Inspect(Action<ArkhamPackage, FileStream> visit) {
        string directory = Path.Combine(Root, "CookedPCConsole");
        int inspected = 0;
        foreach (string file in Directory.GetFiles(directory, "*.upk").Order(StringComparer.Ordinal)) {
            string name = Path.GetFileName(file);
            if (name.StartsWith("fonts_", StringComparison.OrdinalIgnoreCase) ||
                name.StartsWith("RefShaderCache-", StringComparison.Ordinal) ||
                name.StartsWith("CombinedShaderCache-", StringComparison.Ordinal) ||
                name is "GlobalPersistentCookerData.upk" or "GuidCache.upk" ||
                Title == "city" && name == "UnrealX.upk" ||
                Title == "origins" && name == "Playable_BmCash_SF.upk" && new FileInfo(file).Length == 0) {
                Console.WriteLine("Excluded " + name);
                continue;
            }
            try {
                using FileStream stream = File.OpenRead(file);
                byte[] header = new byte[117];
                stream.ReadExactly(header);
                if ((uint)Word(header, 0) != Signature || (uint)Word(header, 4) != Stamp) {
                    throw new InvalidDataException("Unexpected UE3 edition");
                }
                ArkhamPackage package = new(stream, header);
                visit(package, stream);
                ++inspected;
            } catch (Exception error) {
                throw new InvalidDataException(name + ": " + error.Message, error);
            }
        }
        int expected = Title switch { "origins" => 2365, "city" => 2640, _ => 3259 };
        if (inspected != expected) { throw new InvalidDataException($"Expected {expected} packages, found {inspected}"); }
        return inspected;
    }

    /// @brief Require explicit Steam manifest scalars instead of substituting unverified profile defaults.
    static string Field(string content, string name) {
        Match item = Regex.Match(content, "\"" + name + "\"\\s+\"([^\"]+)\"");
        return item.Success ? item.Groups[1].Value : throw new InvalidDataException("Missing " + name);
    }
}
