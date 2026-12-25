/// @brief Reuse the same release and package checks as the City, Origins and Knight dialogue importer.
internal static class ArkhamVisualAudit {
    /// @brief Write a private report only after the verified installation passes the complete package census.
    internal static int Run(string[] args) {
        if (args is not ["--audit-visuals", "city" or "origins" or "knight", _, _]) {
            throw new ArgumentException("Arkham --audit-visuals <city|origins|knight> <steamapps> <new.json>");
        }
        ArkhamInstallation installation = new(args[1], args[2]);
        string output = VisualAudit.Destination(installation.Installation, args[3]);
        VisualAudit audit = new();
        int inspected = installation.Inspect((package, stream) => package.AuditVisuals(audit, Path.GetFileName(stream.Name)));
        audit.Write(output, args[1], installation.Build, inspected, "CookedPCConsole base packages accepted by ArkhamInstallation");
        return 0;
    }
}
