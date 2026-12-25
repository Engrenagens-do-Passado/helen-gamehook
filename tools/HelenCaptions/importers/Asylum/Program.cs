using HelenCaptions;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;

if (args.Length < 3 && args.FirstOrDefault() != "--audit-visuals") {
    Console.Error.WriteLine("Usage: Asylum <BmGame> <English audit JSON> <new database> [--coverage new-report.json] [--accessible] [--export new-directory]");
    return 2;
}
try {
    if (args is ["--audit-visuals", ..]) { return AsylumVisualAudit.Run(args); }
    bool accessible = false;
    string? export = null;
    string? coveragePath = null;
    for (int index = 3; index < args.Length; ++index) {
        if (args[index] == "--accessible" && !accessible) {
            accessible = true;
        } else if (args[index] == "--coverage" && coveragePath == null && index + 1 < args.Length) {
            coveragePath = args[++index];
        } else if (args[index] == "--export" && export == null && index + 1 < args.Length) {
            export = args[++index];
        } else {
            throw new ArgumentException($"Unexpected or incomplete option: {args[index]}");
        }
    }
    if (export != null && !accessible) throw new ArgumentException("--export requires --accessible");
    string root = Path.GetFullPath(args[0]);
    string game = Directory.GetParent(Path.TrimEndingDirectorySeparator(root))?.FullName
        ?? throw new ArgumentException("Expected the game BmGame directory");
    foreach (string output in new[] { args[2], coveragePath, export }.OfType<string>()) {
        ArgumentException.ThrowIfNullOrWhiteSpace(output);
        if (Path.Exists(output)) throw new IOException($"Output exists: {output}");
        string relative = Path.GetRelativePath(game, output);
        if (!relative.StartsWith(".." + Path.DirectorySeparatorChar, StringComparison.Ordinal) &&
            !Path.IsPathRooted(relative)) throw new ArgumentException("Keep outputs outside the game installation");
    }
    string cooked = Path.Combine(root, "CookedPC");
    // Pin conversation edges as well as package hashes. Editing an actor in the audit must not create a credit.
    string evidence = File.ReadAllText(args[1]).ReplaceLineEndings("\n").TrimEnd();
    if (Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(evidence))) !=
        "4B4F5924B36A43998A8E92462970BD72014C5CD378400865649008BB4CA863A3") {
        throw new InvalidDataException("Expected the original AsylumSpeakerAudit for GOTY INT 576/21.");
    }
    using JsonDocument audit = JsonDocument.Parse(evidence);
    HashSet<string> localized = Directory.EnumerateFiles(cooked, "*_LOC_INT.upk", SearchOption.AllDirectories)
        .Select(file => Path.GetRelativePath(cooked, file).Replace('\\', '/')).ToHashSet(StringComparer.Ordinal);
    if (localized.Count != 321 || audit.RootElement.GetArrayLength() != 321 ||
        !localized.SetEquals(audit.RootElement.EnumerateArray().Select(p => p.GetProperty("localized").GetString()!))) {
        throw new InvalidDataException("Expected the complete set of 321 localized packages for this GOTY INT scan.");
    }
    EnglishCoverage coverage = new();
    using CaptionDatabase db = CaptionDatabase.Create(args[2], "batman-arkham-asylum", "GOTY-PC-576-21-INT");
    AsylumNames? names = accessible ? AsylumNames.Load(root, db, audit.RootElement) : null;
    AsylumSpeech? speech = names == null ? null : new AsylumSpeech(names);
    foreach (JsonElement package in audit.RootElement.EnumerateArray()) {
        WaveImport.Load(db, cooked, package, coverage, speech);
    }
    MovieImport.Load(db, root, coverage);
    string report = coverage.Finish(db, speech);
    if (export != null && names != null) AccessibleExport.Write(export, db, audit.RootElement, coverage, names);
    if (coveragePath != null) {
        using FileStream stream = new(coveragePath, FileMode.CreateNew, FileAccess.Write);
        stream.Write(Encoding.UTF8.GetBytes(report));
    }
    db.Commit();
    Console.WriteLine($"Committed {coverage.NativeLines} native gameplay texts and {coverage.TimedLines} timed movie texts.");
    return 0;
} catch (Exception error) {
    Console.Error.WriteLine(error.Message);
    return 1;
}