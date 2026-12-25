using Microsoft.Data.Sqlite;
using System.Text.Json;

/// @brief Verify a read-only catalog against the exact package census before publishing private gap identifiers.
internal sealed class GapCatalog {
    /// @brief Events still awaiting verification; a missing package or export leaves entries here and fails the audit.
    readonly Dictionary<string, GapEvent> Pending = new(StringComparer.Ordinal);
    /// @brief Expected SHA-256 values for packages that contributed dialogue exports to this catalog.
    readonly Dictionary<string, string> Hashes = new(StringComparer.Ordinal);
    /// @brief Verified packages are consumed once, preventing duplicate scans or unverified source metadata.
    readonly HashSet<string> PendingSources = new(StringComparer.Ordinal);
    /// @brief Only identifiers and structural reason codes survive the audit; dialogue strings are never collected here.
    readonly SortedDictionary<string, string> Gaps = new(StringComparer.Ordinal);
    /// @brief Number of native dialogue exports present in the supplied catalog before verification begins.
    int EventCount;

    /// @brief Load identities and source digests without changing the catalog or creating SQLite temporary files.
    internal static GapCatalog Load(string file, string title, string build, string exportClass) {
        using SqliteConnection connection = new(new SqliteConnectionStringBuilder {
            DataSource = System.IO.Path.GetFullPath(file), Mode = SqliteOpenMode.ReadOnly, Pooling = false
        }.ToString());
        connection.Open();
        using SqliteCommand command = connection.CreateCommand();
        command.CommandText = "PRAGMA query_only=ON; PRAGMA temp_store=MEMORY; PRAGMA trusted_schema=OFF";
        command.ExecuteNonQuery();
        command.CommandText = "SELECT count(*) FROM pragma_application_id,pragma_user_version,game WHERE application_id=1212371024 AND user_version=1 AND singleton=1 AND title_id=$title AND build_id=$build";
        command.Parameters.AddWithValue("$title", "batman-arkham-" + title);
        command.Parameters.AddWithValue("$build", "steam-" + build);
        if ((long)command.ExecuteScalar()! != 1) { throw new InvalidDataException("Wrong catalog schema, title or build"); }
        command.Parameters.Clear();
        GapCatalog result = new();
        command.CommandText = "SELECT id,source_id,native_key,path,character_id,voice_type,EXISTS(SELECT 1 FROM wording w WHERE w.event_id=e.id AND w.origin='import') FROM event e WHERE e.id LIKE 'dialogue:%' ORDER BY e.id";
        using (SqliteDataReader rows = command.ExecuteReader()) {
            while (rows.Read()) {
                GapEvent item = new(rows.GetString(0), rows.GetString(1), rows.GetString(2), rows.GetString(3),
                    rows.IsDBNull(4) ? null : rows.GetString(4), rows.IsDBNull(5) ? null : rows.GetString(5), rows.GetInt64(6) != 0);
                if (item.Id != "dialogue:" + item.Source + "#" + item.NativeKey) {
                    throw new InvalidDataException("Noncanonical catalog dialogue ID: " + item.Id);
                }
                result.Pending.Add(item.Id, item);
                result.PendingSources.Add(item.Source);
            }
        }
        result.EventCount = result.Pending.Count;
        if (result.EventCount == 0) { throw new InvalidDataException("Catalog contains no dialogue events"); }
        command.CommandText = "SELECT id,provenance FROM source WHERE id IN (SELECT source_id FROM event WHERE id LIKE 'dialogue:%')";
        using (SqliteDataReader rows = command.ExecuteReader()) {
            while (rows.Read()) {
                using JsonDocument metadata = JsonDocument.Parse(rows.GetString(1));
                if (metadata.RootElement.GetProperty("exportClass").GetString() != exportClass) {
                    throw new InvalidDataException("Unexpected source export class: " + rows.GetString(0));
                }
                string hash = metadata.RootElement.GetProperty("sha256").GetString()
                    ?? throw new InvalidDataException("Missing source hash");
                if (hash.Length != 64 || hash.Any(character => !Uri.IsHexDigit(character))) {
                    throw new InvalidDataException("Invalid source SHA-256: " + rows.GetString(0));
                }
                result.Hashes.Add(rows.GetString(0), hash);
            }
        }
        if (result.Hashes.Count != result.PendingSources.Count) { throw new InvalidDataException("Missing catalog dialogue source"); }
        return result;
    }

    /// @brief Require the original package bytes before accepting any decoded event or structural classification.
    internal void VerifySource(string source, string hash) {
        if (!PendingSources.Remove(source) || !Hashes.TryGetValue(source, out string? expected) ||
            !hash.Equals(expected, StringComparison.OrdinalIgnoreCase)) {
            throw new InvalidDataException("Unexpected, duplicated or changed package: " + source);
        }
    }

    /// @brief Match native identity and optional metadata, then classify catalog gaps through the real subtitle reader.
    internal void VerifyEvent(string id, string source, string key, string path, string? voice, DialogueText text) {
        if (!Pending.Remove(id, out GapEvent? expected) || expected.Source != source || expected.NativeKey != key ||
            expected.Path != path || expected.Character != text.Character || expected.Voice != voice) {
            throw new InvalidDataException("Missing or changed catalog event: " + id);
        }
        if (expected.HasImportedText && text.ImportedTextCount == 0) {
            throw new InvalidDataException("Catalog has imported text absent from native decoder: " + id);
        }
        if (!expected.HasImportedText) { Gaps.Add(id, text.GapReason); }
    }

    /// @brief Publish a new UTF-8 CSV only after every catalog export and contributing source has been verified.
    internal void Write(string destination, int packages) {
        if (Pending.Count != 0 || PendingSources.Count != 0) {
            throw new InvalidDataException($"Unverified catalog: {Pending.Count} events and {PendingSources.Count} sources");
        }
        bool reserved = false;
        try {
            using FileStream stream = new(destination, FileMode.CreateNew, FileAccess.Write, FileShare.None);
            reserved = true;
            using StreamWriter writer = new(stream, new System.Text.UTF8Encoding(false));
            writer.WriteLine("event_id,reason");
            foreach (KeyValuePair<string, string> gap in Gaps) {
                writer.WriteLine(Escape(gap.Key) + "," + Escape(gap.Value));
            }
        } catch (Exception writeError) {
            if (reserved) {
                try { File.Delete(destination); }
                catch (Exception cleanupError) { throw new AggregateException("CSV write and cleanup failed", writeError, cleanupError); }
            }
            throw;
        }
        Console.WriteLine($"Verified {packages} packages, {Hashes.Count} dialogue sources, {EventCount} dialogue events; {Gaps.Count} events without imported text in any catalog locale.");
        foreach (IGrouping<string, KeyValuePair<string, string>> group in Gaps.GroupBy(gap => gap.Value).OrderBy(group => group.Key, StringComparer.Ordinal)) {
            Console.WriteLine(group.Key + ": " + group.Count());
        }
    }

    /// @brief Quote both CSV columns consistently, preserving exact native IDs without spreadsheet-specific transformations.
    static string Escape(string value) => "\"" + value.Replace("\"", "\"\"", StringComparison.Ordinal) + "\"";
}
