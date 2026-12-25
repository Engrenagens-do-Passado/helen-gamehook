using System.Text.Json;

/// @brief Inventory specific UE3 camera objects and visual effect definitions without asserting runtime behavior.
internal sealed class VisualAudit {
    /// @brief Strings reference installed packages by filename and one-based export number, without including payloads.
    readonly SortedDictionary<string, List<string>> Groups = new(StringComparer.Ordinal);

    /// @brief Limit comparisons to object classes, never match the word shake in UI, rumble or dialogue text.
    internal static bool Includes(string type) => type is "RBMScreenShakeModifier" or "RSeqAct_CameraShake"
        or "Function" or "Material" or "ParticleSystem";

    /// @brief Preserve evidence categories so a named material is never counted as a flash or a camera event.
    internal void Record(string file, int index, string type, string name, string owner) {
        string? group = type switch {
            "RSeqAct_CameraShake" or "RBMScreenShakeModifier" => type,
            "Function" when owner == "RBMScreenShakeModifier" => "camera.function." + name,
            "Function" when owner == "RBMWeaponRanged" && name == "CauseMuzzleFlash" => "weapon.function." + name,
            "Material" or "ParticleSystem" when name.Contains("Lightning", StringComparison.OrdinalIgnoreCase) =>
                type + ".name.lightning",
            "Material" or "ParticleSystem" when name.Contains("MuzzleFlash", StringComparison.OrdinalIgnoreCase) =>
                type + ".name.muzzleFlash",
            "Material" or "ParticleSystem" when name.Contains("Strobe", StringComparison.OrdinalIgnoreCase) =>
                type + ".name.strobe",
            _ => null
        };
        if (group is null) { return; }
        if (!Groups.TryGetValue(group, out List<string>? items)) {
            items = [];
            Groups.Add(group, items);
        }
        items.Add($"{file}#{index}");
    }

    /// @brief Prevent any report from replacing existing data or being placed under the installation root.
    internal static string Destination(string installation, string requested) {
        string output = Path.GetFullPath(requested);
        string relative = Path.GetRelativePath(installation, output);
        if (!Path.IsPathRooted(relative) && !relative.StartsWith(".." + Path.DirectorySeparatorChar, StringComparison.Ordinal)) {
            throw new ArgumentException("Keep the visual report outside the game installation");
        }
        if (Path.Exists(output)) { throw new IOException("Output already exists: " + output); }
        for (DirectoryInfo? parent = Directory.GetParent(output); parent != null; parent = parent.Parent) {
            if ((parent.Attributes & FileAttributes.ReparsePoint) != 0) {
                throw new IOException("Choose an output directory without links or junctions");
            }
        }
        return output;
    }

    /// @brief Publish only a complete census, preserving stable ordering and the limits of the evidence.
    internal void Write(string output, string game, string build, int packages, string sources) {
        byte[] data = JsonSerializer.SerializeToUtf8Bytes(new {
            game, build, packages, sources,
            scope = "Static export references only. Missing evidence is unknown. No runtime reduction measured.",
            exports = Groups
        }, new JsonSerializerOptions { WriteIndented = true });
        using FileStream destination = new(output, FileMode.CreateNew, FileAccess.Write, FileShare.None);
        destination.Write(data);
        Console.WriteLine($"{game} packages inspected: {packages}");
    }
}
