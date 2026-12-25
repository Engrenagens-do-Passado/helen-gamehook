using System.Text.Json;

/// @brief Check the visual census against synthetic exports. Never require retail files or write to the game.
internal static class VisualAuditChecks {
    /// @brief Validate class and owner matching, separate light hints, and fail when the report destination is unsafe.
    internal static void Verify(string directory) {
        string root = Path.GetFullPath(directory);
        string game = Path.Combine(root, "installation");
        string output = Path.Combine(root, "visual-test.json");
        string blocked = Path.Combine(game, "forbidden.json");
        try {
            VisualAudit.Destination(game, blocked);
            throw new InvalidDataException("Accepted an output under the installation");
        } catch (ArgumentException) { }
        VisualAudit audit = new();
        audit.Record("example", 1, "Function", "ApplyShake", "Unrelated");
        audit.Record("example", 2, "Function", "ProcessControllerShake", "Combat");
        audit.Record("example", 3, "Function", "ApplyShake", "RBMScreenShakeModifier");
        audit.Record("example", 4, "RSeqAct_CameraShake", "Sequence", "Level");
        audit.Record("example", 5, "Material", "lightning", "Effects");
        audit.Record("example", 6, "SoundCue", "Lightning", "Effects");
        audit.Record("example", 7, "Function", "CauseMuzzleFlash", "RBMWeaponRanged");
        audit.Write(VisualAudit.Destination(game, output), "test", "fixture", 1, "synthetic");
        using JsonDocument report = JsonDocument.Parse(File.ReadAllBytes(output));
        JsonElement groups = report.RootElement.GetProperty("exports");
        if (groups.EnumerateObject().Count() != 4 ||
            groups.GetProperty("RSeqAct_CameraShake").EnumerateArray().Single().GetString() != "example#4" ||
            groups.GetProperty("camera.function.ApplyShake").EnumerateArray().Single().GetString() != "example#3" ||
            groups.GetProperty("Material.name.lightning").EnumerateArray().Single().GetString() != "example#5" ||
            groups.GetProperty("weapon.function.CauseMuzzleFlash").EnumerateArray().Single().GetString() != "example#7") {
            throw new InvalidDataException("Effect evidence crossed categories");
        }
        try {
            VisualAudit.Destination(game, output);
            throw new InvalidOperationException("Accepted an existing report");
        } catch (IOException) { }
        Console.WriteLine("PASS visual evidence categories, unrelated effects, destination and overwrite guards");
    }
}
