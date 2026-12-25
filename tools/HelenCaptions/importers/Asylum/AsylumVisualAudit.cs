using helengine.demake.unreal3;

/// @brief Inspect only the verified Asylum script package and map files, excluding backups and translated audio.
internal static class AsylumVisualAudit {
    /// @brief Retail script hash also used to validate the Asylum menu package before staging.
    const string Retail = "4306148e7627ec2c0de4144fd6ab45521b3b7e090d1028a0b685cadafafb89e6";

    /// @brief Read the installation without opening a database or requiring a prior subtitle audit.
    internal static int Run(string[] args) {
        if (args is not ["--audit-visuals", _, _]) {
            throw new ArgumentException("Asylum --audit-visuals <BmGame> <new.json>");
        }
        string root = Path.TrimEndingDirectorySeparator(Path.GetFullPath(args[1]));
        string installation = Directory.GetParent(root)?.FullName ?? throw new ArgumentException("Expected BmGame");
        string output = VisualAudit.Destination(installation, args[2]);
        string cooked = Path.Combine(root, "CookedPC");
        string[] maps = Directory.GetFiles(Path.Combine(cooked, "Maps"), "*.umap", SearchOption.AllDirectories);
        if (maps.Length != 701) { throw new InvalidDataException($"Expected 701 GOTY maps, found {maps.Length}"); }
        VisualAudit audit = new();
        Inspect(audit, cooked, Path.Combine(cooked, "BmGame.u"), true);
        foreach (string map in maps.Order(StringComparer.Ordinal)) { Inspect(audit, cooked, map, false); }
        audit.Write(output, "asylum", "GOTY-PC-576-21", maps.Length + 1, "CookedPC/BmGame.u and Maps/**/*.umap");
        return 0;
    }

    /// @brief Resolve the owning object from its signed package reference and retain only package-relative IDs.
    static void Inspect(VisualAudit audit, string cooked, string path, bool script) {
        string file = Path.GetRelativePath(cooked, path).Replace('\\', '/');
        byte[] bytes = File.ReadAllBytes(path);
        if (PackageVersion.Read(bytes) != new PackageVersion(576, 21, false) ||
            (script && PackageTable.Hash(bytes) != Retail)) {
            throw new InvalidDataException("Unexpected GOTY package: " + file);
        }
        PackageTable package = PackageTable.Open(file, bytes);
        foreach (PackageTable.Export item in package.Exports) {
            if (!VisualAudit.Includes(item.Kind) || item.Name.StartsWith("Default__", StringComparison.Ordinal)) { continue; }
            string owner = item.Parent > 0 ? package.Exports[item.Parent - 1].Name : "";
            if (owner.StartsWith("Default__", StringComparison.Ordinal)) { continue; }
            audit.Record(file, item.Id, item.Kind, item.Name, owner);
        }
    }
}
