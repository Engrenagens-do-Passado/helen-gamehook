using System.Globalization;
using System.Security.Cryptography;
using System.Text.Json;
using HelenCaptions;
using helengine.demake.unreal3;

/// @brief Join English wave text to an offline audit only after verifying the source and localized package bytes.
internal static class WaveImport {
    /// @brief Keep the audit paths inside CookedPC and reject rooted or noncanonical references.
    static string PackagePath(string root, string relative) {
        if (relative.Contains('\\') || relative.Contains(':') || relative.Split('/').Any(s => s is "" or "." or "..")) {
            throw new InvalidDataException($"Invalid package reference {relative}");
        }
        return Path.Combine(root, relative);
    }

    /// @brief Reject conflicting attributions or references to objects absent from the selected sibling.
    static Dictionary<int, string> Bind(JsonElement data, string list, string label, HashSet<int> ids) {
        Dictionary<int, string> result = new();
        foreach (JsonElement entry in data.GetProperty(list).EnumerateArray()) {
            string value = entry.GetProperty(label).GetString()!;
            ArgumentException.ThrowIfNullOrWhiteSpace(value);
            foreach (JsonElement id in entry.GetProperty("waveIds").EnumerateArray()) {
                int key = id.GetInt32();
                if (!ids.Contains(key) || (result.TryGetValue(key, out string? old) && old != value)) {
                    throw new InvalidDataException($"Unknown or conflicting {label} at {key}");
                }
                result[key] = value;
            }
        }
        return result;
    }

    /// @brief Preserve every native export, including empty waves and alternate recordings, in its own package scope.
    public static void Load(CaptionDatabase db, string root, JsonElement data, EnglishCoverage coverage, AsylumSpeech? speech) {
        string relative = data.GetProperty("localized").GetString()!;
        string original = data.GetProperty("source").GetString()!;
        string expected = Path.ChangeExtension(original, null) + "_LOC_INT.upk";
        if (expected != relative) {
            throw new InvalidDataException($"Mismatched pair for {relative}");
        }
        using FileStream source = File.OpenRead(PackagePath(root, original));
        string hash = Convert.ToHexStringLower(SHA256.HashData(source));
        if (hash != data.GetProperty("sourceHash").GetString()) {
            throw new InvalidDataException($"Source changed: {original}");
        }
        PropertyPackage package = new(Path.GetFileName(relative), File.ReadAllBytes(PackagePath(root, relative)));
        if (package.Version is not (576, 21, false) || package.Table.Sha256 != data.GetProperty("localizedHash").GetString()) {
            throw new InvalidDataException($"Unexpected localized version or hash: {relative}");
        }
        HashSet<int> ids = package.Table.Exports.Where(e => e.Kind == "SoundNodeWave").Select(e => e.Id).ToHashSet();
        Dictionary<int, string> actors = Bind(data, "lines", "character", ids);
        Dictionary<int, string> voices = Bind(data, "barks", "voiceType", ids);
        speech?.BeginPackage(data, ids);
        db.AddSource(relative, data.GetRawText());
        foreach (JsonElement wave in data.GetProperty("waves").EnumerateArray()) {
            int id = wave.GetProperty("id").GetInt32();
            string path = wave.GetProperty("path").GetString()!;
            if (!ids.Remove(id) || package.Table.ObjectPath(id) != Path.GetFileNameWithoutExtension(relative) + "." + path) {
                throw new InvalidDataException($"Mismatched export {relative} #{id}");
            }
            string key = id.ToString(CultureInfo.InvariantCulture);
            string eventId = $"wave:{relative}#{key}";
            string? actor = actors.GetValueOrDefault(id);
            db.AddEvent(eventId, relative, key, path, actor, voices.GetValueOrDefault(id));
            TaggedProperties properties = package.ReadTagged(id, 4);
            string kind = speech?.Kind(id, eventId) ?? "dialogue";
            int count = ReadText(db, package, id, eventId, actor, properties, kind);
            speech?.Track(eventId, actor, kind, count);
            if (count == 0) CheckAlternateText(package, id, properties);
            coverage.Track(eventId, actor, properties, count);
            if (count != wave.GetProperty("subtitleCount").GetInt32()) {
                throw new InvalidDataException($"Subtitle count mismatch in {eventId}");
            }
        }
        if (ids.Count != 0) {
            throw new InvalidDataException($"Missing waves in {relative}");
        }
    }

    /// @brief Verify the alternate subtitle arrays on missing waves. Never guess a locale from a slot number.
    static void CheckAlternateText(PropertyPackage package, int id, TaggedProperties properties) {
        PropertyTag alternate = properties.Items.Single(t => t.Name.Text == "LocalizedSubtitles");
        foreach (TaggedProperties language in TaggedPropertyValueReader.ReadTaggedStructArray(
            package, id, alternate, TaggedStructInterpretation.ConfirmedTaggedProperties)) {
            PropertyTag? rows = language.Items.SingleOrDefault(t => t.Name.Text == "Subtitles");
            if (rows == null) continue;
            foreach (TaggedProperties row in TaggedPropertyValueReader.ReadTaggedStructArray(
                package, id, rows, TaggedStructInterpretation.ConfirmedTaggedProperties)) {
                PropertyTag? text = row.Items.SingleOrDefault(t => t.Name.Text == "Text");
                if (text != null && !string.IsNullOrWhiteSpace(TaggedPropertyValueReader.ReadString(package, id, text))) {
                    throw new InvalidDataException($"Unresolved alternate text at {package.Table.File} #{id}");
                }
            }
        }
    }

    /// @brief Read the game's original start offset. A wave duration gives no confirmed caption end.
    static int ReadText(CaptionDatabase db, PropertyPackage package, int id, string eventId, string? actor,
                        TaggedProperties properties, string kind) {
        PropertyTag? subtitles = properties.Items.SingleOrDefault(t => t.Name.Text == "Subtitles");
        if (subtitles == null) {
            return 0;
        }
        int ordinal = 0;
        int count = 0;
        foreach (TaggedProperties row in TaggedPropertyValueReader.ReadTaggedStructArray(
            package, id, subtitles, TaggedStructInterpretation.ConfirmedTaggedProperties)) {
            ++ordinal;
            PropertyTag? field = row.Items.SingleOrDefault(t => t.Name.Text == "Text");
            if (field == null) {
                continue;
            }
            string text = TaggedPropertyValueReader.ReadString(package, id, field);
            if (string.IsNullOrWhiteSpace(text)) {
                continue;
            }
            PropertyTag? time = row.Items.SingleOrDefault(t => t.Name.Text == "Time");
            long? start = time == null ? null : checked((long)Math.Round((float)time.Value! * 1000d));
            string cue = ordinal.ToString(CultureInfo.InvariantCulture);
            db.AddCue(eventId, cue, kind, start, null, actor);
            db.ImportText(eventId, cue, "en", text);
            ++count;
        }
        return count;
    }
}