/// @brief Audit structural reasons for catalog dialogue gaps against the verified installed Steam package bytes.
internal static class GapAudit {
    /// @brief Accept the full CLI argument array and return a failure code without modifying a game or catalog.
    internal static int Run(string[] args) {
        try {
            Inspect(args);
            return 0;
        } catch (Exception error) {
            Console.Error.WriteLine("Gap audit failed: " + error.Message);
            return 1;
        }
    }

    /// @brief Validate the same editions and exclusions as the importer, then publish only after a complete census.
    static void Inspect(string[] args) {
        if (args is not ["--audit-gaps", "city" or "origins" or "knight", _, _, _]) {
            throw new ArgumentException("Arkham --audit-gaps <city|origins|knight> <steamapps> <catalog.db> <new.csv>");
        }
        string title = args[1];
        ArkhamInstallation installation = new(title, args[2]);
        string destination = Path.GetFullPath(args[4]);
        if (Path.Exists(destination)) { throw new IOException("Output already exists: " + destination); }
        string relative = Path.GetRelativePath(installation.Installation, destination);
        if (!Path.IsPathRooted(relative) && !relative.StartsWith(".." + Path.DirectorySeparatorChar, StringComparison.Ordinal)) {
            throw new ArgumentException("Keep the gap CSV outside the game installation");
        }
        string exportClass = title == "knight" ? "AkDialogueEvent" : "RDialogueEvent";
        GapCatalog catalog = GapCatalog.Load(args[3], title, installation.Build, exportClass);
        int inspected = installation.Inspect((package, stream) => package.AuditGaps(catalog, stream, title));
        catalog.Write(destination, inspected);
    }
}
