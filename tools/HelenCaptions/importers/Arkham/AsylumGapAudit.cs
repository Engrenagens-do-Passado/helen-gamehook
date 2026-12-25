using System.Globalization;
using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using Microsoft.Data.Sqlite;

/// @brief Reconcile every uncaptioned Asylum wave with the original package audit without reconstructing dialogue.
internal static class AsylumGapAudit {
    /// @brief Pin the original GOTY English package audit accepted by the Asylum importer, after newline normalization.
    const string AuditSha256 = "4B4F5924B36A43998A8E92462970BD72014C5CD378400865649008BB4CA863A3";

    /// @brief Accept only canonical, relative CookedPC references; IDs must retain the package's exact spelling.
    static string PackageName(JsonElement package, string property) {
        string value = package.GetProperty(property).GetString()
            ?? throw new InvalidDataException("Null package reference");
        if (value.Contains('\\') || value.Contains(':') || value.Split('/').Any(part => part is "" or "." or "..")) {
            throw new InvalidDataException("Invalid audit package reference: " + value);
        }
        return value;
    }

    /// @brief Validate all package provenance and retain each wave under its complete package-scoped event ID.
    static Dictionary<string, JsonElement> IndexAudit(SqliteConnection db, JsonElement audit,
                                                      Dictionary<string, JsonElement> packages) {
        if (audit.GetArrayLength() != 321) throw new InvalidDataException("Expected 321 audited packages");
        Dictionary<string, JsonElement> waves = new(StringComparer.Ordinal);
        using SqliteCommand source = db.CreateCommand();
        source.CommandText = "SELECT provenance FROM source WHERE id=$id";
        source.Parameters.Add("$id", SqliteType.Text);
        foreach (JsonElement package in audit.EnumerateArray()) {
            string localized = PackageName(package, "localized");
            string original = PackageName(package, "source");
            if (Path.ChangeExtension(original, null) + "_LOC_INT.upk" != localized || !packages.TryAdd(localized, package)) {
                throw new InvalidDataException("Duplicate or mismatched package: " + localized);
            }
            source.Parameters["$id"].Value = localized;
            using JsonDocument imported = JsonDocument.Parse(source.ExecuteScalar() as string
                ?? throw new InvalidDataException("Missing package provenance: " + localized));
            if (!JsonElement.DeepEquals(imported.RootElement, package)) {
                throw new InvalidDataException("Package provenance differs from original audit: " + localized);
            }
            HashSet<int> ids = new();
            foreach (JsonElement wave in package.GetProperty("waves").EnumerateArray()) {
                int id = wave.GetProperty("id").GetInt32();
                string eventId = "wave:" + localized + "#" + id.ToString(CultureInfo.InvariantCulture);
                if (id <= 0 || !ids.Add(id) || !waves.TryAdd(eventId, wave) ||
                    wave.GetProperty("subtitleCount").GetInt32() < 0) {
                    throw new InvalidDataException("Invalid or repeated wave ID: " + eventId);
                }
            }
            foreach (string list in new[] { "lines", "barks", "actions" }) {
                foreach (JsonElement item in package.GetProperty(list).EnumerateArray()) {
                    if (!item.TryGetProperty("waveIds", out JsonElement linked)) continue;
                    foreach (JsonElement id in linked.EnumerateArray()) {
                        if (!ids.Contains(id.GetInt32())) {
                            throw new InvalidDataException("Unknown wave reference in " + localized + "/" + list);
                        }
                    }
                }
            }
        }
        if (waves.Count != 4184) throw new InvalidDataException("Expected all 4184 audited wave IDs");
        source.CommandText = "SELECT count(*) FROM source WHERE id GLOB '*_LOC_INT.upk'";
        if (source.ExecuteScalar() is not 321L) throw new InvalidDataException("Unexpected localized package sources");
        return waves;
    }

    /// @brief Require the complete original inventory and exact package, export, path and imported row counts for every wave.
    static SortedSet<string> ValidateEvents(SqliteConnection db, Dictionary<string, JsonElement> waves) {
        CoverageInventory.Validate(db, "asylum", "GOTY-PC-576-21-INT", 4184);
        using SqliteCommand sql = db.CreateCommand();
        sql.CommandText = """
            SELECT e.id,e.source_id,e.native_key,e.path,
                   (SELECT count(*) FROM cue c WHERE c.event_id=e.id),
                   (SELECT count(*) FROM wording w WHERE w.event_id=e.id),
                   (SELECT count(*) FROM wording w WHERE w.event_id=e.id AND w.origin='import' AND w.locale='en')
            FROM event e WHERE e.id GLOB 'wave:*' ORDER BY e.id
            """;
        using SqliteDataReader rows = sql.ExecuteReader();
        HashSet<string> seen = new(StringComparer.Ordinal);
        SortedSet<string> missing = new(StringComparer.Ordinal);
        int textCount = 0;
        while (rows.Read()) {
            string id = rows.GetString(0);
            if (!seen.Add(id) || !waves.TryGetValue(id, out JsonElement wave)) {
                throw new InvalidDataException("Unexpected catalog wave: " + id);
            }
            string native = wave.GetProperty("id").GetInt32().ToString(CultureInfo.InvariantCulture);
            int expected = wave.GetProperty("subtitleCount").GetInt32();
            if (id != "wave:" + rows.GetString(1) + "#" + native || rows.GetString(2) != native ||
                rows.GetString(3) != wave.GetProperty("path").GetString() || rows.GetInt32(4) != expected ||
                rows.GetInt32(5) != expected || rows.GetInt32(6) != expected) {
                throw new InvalidDataException("Catalog differs from audited wave or imported English counts: " + id);
            }
            textCount += expected;
            if (expected == 0) missing.Add(id);
        }
        if (!seen.SetEquals(waves.Keys) || textCount != 3862 || missing.Count != 322) {
            throw new InvalidDataException("Incomplete Asylum inventory; expected 3862 texts and 322 uncaptioned waves");
        }
        return missing;
    }

    /// @brief Reconcile all missing IDs with the embedded English audio audit; hashes remain reported provenance, not a fresh audio measurement.
    static Dictionary<string, string> IndexHashes(SqliteConnection db, SortedSet<string> missing) {
        using SqliteCommand sql = db.CreateCommand();
        sql.CommandText = "SELECT provenance FROM source WHERE id='audit:english'";
        using JsonDocument audit = JsonDocument.Parse(sql.ExecuteScalar() as string
            ?? throw new InvalidDataException("Missing audit:english provenance"));
        JsonElement root = audit.RootElement;
        JsonElement speech = root.GetProperty("speech");
        if (root.GetProperty("edition").GetString() != "GOTY-PC-576-21-INT" ||
            root.GetProperty("locale").GetString() != "en" || speech.GetProperty("exports").GetInt32() != 4184 ||
            speech.GetProperty("recordings").GetInt32() != 3517 || speech.GetProperty("native").GetInt32() != 3862 ||
            speech.GetProperty("nativeCharacter").GetInt32() != 1086 ||
            speech.GetProperty("withoutText").GetInt32() != 322 ||
            speech.GetProperty("recordingsWithoutText").GetInt32() != 235) {
            throw new InvalidDataException("Unexpected English audit edition or inventory");
        }
        Dictionary<string, string> hashes = new(StringComparer.Ordinal);
        HashSet<string> groups = new(StringComparer.Ordinal);
        foreach (JsonElement gap in root.GetProperty("gaps").EnumerateArray()) {
            string hash = gap.GetProperty("sha256").GetString()
                ?? throw new InvalidDataException("Missing recording hash");
            if (hash.Length != 64 || hash.Any(value => !Uri.IsHexDigit(value)) || !groups.Add(hash.ToLowerInvariant()) ||
                gap.GetProperty("events").GetArrayLength() == 0) {
                throw new InvalidDataException("Invalid or repeated recording group");
            }
            foreach (JsonElement entry in gap.GetProperty("events").EnumerateArray()) {
                string id = entry.GetString() ?? throw new InvalidDataException("Null audio gap ID");
                if (!missing.Contains(id) || !hashes.TryAdd(id, hash.ToLowerInvariant())) {
                    throw new InvalidDataException("Duplicate or unexpected audio gap ID: " + id);
                }
            }
        }
        if (groups.Count != 235 || !missing.SetEquals(hashes.Keys)) {
            throw new InvalidDataException("Audio audit does not cover exactly the 322 missing catalog waves");
        }
        return hashes;
    }

    /// @brief Test only explicit package-local wave links; numeric export IDs are never joined across packages.
    static bool References(JsonElement item, int waveId) {
        return item.TryGetProperty("waveIds", out JsonElement ids) &&
            ids.EnumerateArray().Any(id => id.GetInt32() == waveId);
    }

    /// @brief Format unique numeric references deterministically without adding asset dialogue or display labels.
    static string Numbers(IEnumerable<int> values) {
        return string.Join(";", values.Distinct().Order().Select(value => value.ToString(CultureInfo.InvariantCulture)));
    }

    /// @brief Quote every CSV cell so native package paths cannot alter the CSV column structure.
    static string Cell(string value) {
        return "\"" + value.Replace("\"", "\"\"") + "\"";
    }

    /// @brief Emit direct and conversation-mediated action evidence separately; absent flags remain absent rather than assumed defaults.
    static string Evidence(JsonElement package, int waveId) {
        JsonElement[] lines = package.GetProperty("lines").EnumerateArray().Where(line => References(line, waveId)).ToArray();
        JsonElement[] barks = package.GetProperty("barks").EnumerateArray().Where(bark => References(bark, waveId)).ToArray();
        HashSet<int> conversations = lines.Select(line => line.GetProperty("conversation").GetInt32()).ToHashSet();
        List<int> direct = new(), indirect = new(), disabled = new(), enabled = new(), radio = new(), thought = new();
        List<int> unspecified = new();
        foreach (JsonElement action in package.GetProperty("actions").EnumerateArray()) {
            bool hasDirect = action.TryGetProperty("waveIds", out JsonElement _);
            bool matchesDirect = hasDirect && References(action, waveId);
            bool matchesConversation = !hasDirect && action.TryGetProperty("conversation", out JsonElement conversation) &&
                conversations.Contains(conversation.GetInt32());
            if (!matchesDirect && !matchesConversation) continue;
            int id = action.GetProperty("id").GetInt32();
            if (matchesDirect) direct.Add(id);
            else indirect.Add(id);
            if (action.TryGetProperty("bSubtitles", out JsonElement subtitles)) {
                if (subtitles.GetBoolean()) enabled.Add(id);
                else disabled.Add(id);
            } else {
                unspecified.Add(id);
            }
            if (action.GetProperty("kind").GetString() == "RSeqAct_RadioDialogueLine") {
                if (action.TryGetProperty("bIsThought", out JsonElement flag) && flag.GetBoolean()) thought.Add(id);
                else radio.Add(id);
            }
        }
        string[] fields = [Numbers(conversations), Numbers(lines.Select(line => line.GetProperty("cue").GetInt32())),
            Numbers(barks.Select(bark => bark.GetProperty("bank").GetInt32())),
            Numbers(barks.Select(bark => bark.GetProperty("cue").GetInt32())),
            Numbers(direct), Numbers(indirect), Numbers(disabled), Numbers(enabled), Numbers(unspecified),
            Numbers(radio), Numbers(thought)];
        return string.Join(",", fields.Select(Cell));
    }

    /// @brief Write one row per original missing wave only after all inputs pass; never overwrite another report or expose subtitle bodies.
    internal static int Run(string[] args) {
        if (args.Length != 4 || args[0] != "--audit-asylum-gaps") {
            throw new ArgumentException("Arkham --audit-asylum-gaps <Asylum database> <asylum-audit.json> <new CSV>");
        }
        string database = Path.GetFullPath(args[1]);
        string auditPath = Path.GetFullPath(args[2]);
        string output = Path.GetFullPath(args[3]);
        if (Path.Exists(output)) throw new IOException("Output already exists: " + output);
        string evidence = File.ReadAllText(auditPath).ReplaceLineEndings("\n").TrimEnd();
        string hash = Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(evidence)));
        if (hash != AuditSha256) throw new InvalidDataException("Expected the original GOTY INT 576/21 Asylum audit");
        using JsonDocument audit = JsonDocument.Parse(evidence);
        using SqliteConnection db = new(new SqliteConnectionStringBuilder {
            DataSource = database, Mode = SqliteOpenMode.ReadOnly, Pooling = false
        }.ToString());
        db.Open();
        using SqliteCommand settings = db.CreateCommand();
        settings.CommandText = "PRAGMA trusted_schema=OFF; PRAGMA query_only=ON; PRAGMA temp_store=MEMORY";
        settings.ExecuteNonQuery();
        Dictionary<string, JsonElement> packages = new(StringComparer.Ordinal);
        Dictionary<string, JsonElement> waves = IndexAudit(db, audit.RootElement, packages);
        SortedSet<string> missing = ValidateEvents(db, waves);
        Dictionary<string, string> hashes = IndexHashes(db, missing);
        Dictionary<string, int> groupSizes = hashes.Values.GroupBy(value => value, StringComparer.Ordinal)
            .ToDictionary(group => group.Key, group => group.Count(), StringComparer.Ordinal);
        StringBuilder csv = new();
        csv.AppendLine("event_id,package,export_id,native_path,source_sha256,localized_sha256,imported_text_count,audio_sha256,audio_hash_source,missing_exports_in_hash_group,conversation_ids,conversation_cue_ids,bark_bank_ids,bark_cue_ids,direct_action_ids,conversation_action_ids,subtitles_disabled_action_ids,subtitles_enabled_action_ids,subtitles_unspecified_action_ids,radio_action_ids,thought_action_ids");
        foreach (string id in missing.OrderBy(value => hashes[value], StringComparer.Ordinal).ThenBy(value => value, StringComparer.Ordinal)) {
            int split = id.LastIndexOf('#');
            string packageName = id[5..split];
            JsonElement package = packages[packageName];
            JsonElement wave = waves[id];
            int waveId = wave.GetProperty("id").GetInt32();
            string[] fields = [id, packageName, waveId.ToString(CultureInfo.InvariantCulture),
                wave.GetProperty("path").GetString()!, package.GetProperty("sourceHash").GetString()!,
                package.GetProperty("localizedHash").GetString()!, "0", hashes[id], "audit:english",
                groupSizes[hashes[id]].ToString(CultureInfo.InvariantCulture)];
            csv.Append(string.Join(",", fields.Select(Cell))).Append(',').AppendLine(Evidence(package, waveId));
        }
        using (FileStream stream = new(output, FileMode.CreateNew, FileAccess.Write, FileShare.None)) {
            using StreamWriter writer = new(stream, new UTF8Encoding(false));
            writer.Write(csv.ToString());
        }
        Console.WriteLine($"Validated GOTY-PC-576-21-INT: {packages.Count} packages, {waves.Count} wave IDs, 3862 imported English texts.");
        Console.WriteLine($"Uncaptioned: {missing.Count} wave IDs across {groupSizes.Count} audio hash groups; {groupSizes.Count(pair => pair.Value > 1)} groups contain multiple missing exports.");
        Console.WriteLine("Audio hashes are audit:english provenance; this command does not read or transcribe audio.");
        Console.WriteLine("CSV contains package-local links and explicit action flags. Empty evidence is unknown; no subtitle text is inferred.");
        Console.WriteLine("CSV: " + output);
        return 0;
    }
}
