using System.Security.Cryptography;
using System.Text;
using Microsoft.Data.Sqlite;

/// @brief Build a private recognition index from verified English HUD assets and imported dialogue pairs.
internal static class KnightHudIndex {
    /// @brief The report and index must agree on the exact grouping and translation consensus.
    internal const string Pairs = """
            SELECT min(e.event_id),e.body,count(*)
            FROM wording e LEFT JOIN wording p ON p.event_id=e.event_id AND p.cue_id=e.cue_id
                    AND p.locale='pt-BR' AND p.origin='import'
            WHERE e.event_id LIKE 'dialogue:%' AND e.locale='en' AND e.origin='import'
            GROUP BY e.body HAVING count(*)=count(p.body) AND count(DISTINCT p.body)=1
            ORDER BY e.body
            """;

    /// @brief Only native advances that fit the HKH1 mask bounds can be used by either consumer.
    internal static bool Fits(double length, bool label) {
        return length >= 12 && length <= (label ? 320 : 770);
    }

    /// @brief Names are independent candidates. A voice type alone can never select a display name.
    internal static SortedSet<string> Names(string path) {
        byte[] data = File.ReadAllBytes(path);
        if (Convert.ToHexString(SHA256.HashData(data)) != "BC4DD1985CE80D72260C8C0F355F2E54C8D3FED7979725B58359A91C796A057A") {
            throw new InvalidDataException("Unknown Knight English name table");
        }
        SortedSet<string> labels = new(StringComparer.Ordinal);
        using StringReader reader = new(Encoding.Unicode.GetString(data).TrimStart('\ufeff'));
        if (reader.ReadLine() != "[NAMES]") { throw new InvalidDataException("Missing English names"); }
        while (reader.ReadLine() is string row && !row.StartsWith('[')) {
            int equals = row.IndexOf('=');
            if (equals < 1 || row.StartsWith(';')) { continue; }
            string name = row[(equals + 1)..].Trim();
            if (name.Length > 0) { labels.Add(name); }
        }
        return labels;
    }

    /// @brief Bind each mask to a name or a representative event ID, preserving exact wording in the catalog.
    static bool Write(BinaryWriter writer, KnightHudFont font, string id, string text, bool label) {
        double length = font.Measure(text);
        if (!Fits(length, label)) { return false; }
        byte[] key = Encoding.UTF8.GetBytes(id);
        writer.Write(key.Length);
        writer.Write(key);
        font.WriteMask(writer, text, length);
        return true;
    }

    /// @brief Require complete translation consensus across all packages and publish only to a new file.
    internal static int Build(string root, string catalog, string destination) {
        string game = Path.GetFullPath(root).TrimEnd(Path.DirectorySeparatorChar) + Path.DirectorySeparatorChar;
        if (Path.GetFullPath(destination).StartsWith(game, StringComparison.OrdinalIgnoreCase)) {
            throw new ArgumentException("Keep the HUD index outside BmGame");
        }
        KnightHudFont font = new(Path.Combine(root, "CookedPCConsole", "fonts_en.upk"));
        using SqliteConnection db = new(new SqliteConnectionStringBuilder {
            DataSource = catalog, Mode = SqliteOpenMode.ReadOnly, Pooling = false
        }.ToString());
        db.Open();
        using SqliteCommand cmd = db.CreateCommand();
        cmd.CommandText = "PRAGMA trusted_schema=OFF";
        cmd.ExecuteNonQuery();
        cmd.CommandText = "SELECT count(*) FROM game WHERE title_id='batman-arkham-knight' AND build_id='steam-13250859'";
        if (cmd.ExecuteScalar() is not 1L) { throw new InvalidDataException("Wrong Knight catalog"); }
        using MemoryStream data = new();
        using BinaryWriter writer = new(data, Encoding.UTF8, true);
        writer.Write("HKH1"u8);
        using (FileStream stream = File.OpenRead(catalog)) { writer.Write(SHA256.HashData(stream)); }
        writer.Write(0);
        writer.Write(0);
        int labels = 0, bodies = 0, entries = 0;
        foreach (string name in Names(Path.Combine(root,"Localization","INT","CHARACTER.int"))) {
            if (Write(writer, font, name, name + ": ", true)) { ++labels; }
        }
        cmd.CommandText = Pairs;
        using SqliteDataReader rows = cmd.ExecuteReader();
        while (rows.Read()) {
            if (Write(writer, font, rows.GetString(0), rows.GetString(1), false)) {
                ++bodies;
                entries += rows.GetInt32(2);
            }
        }
        if (labels == 0 || bodies == 0) { throw new InvalidDataException("Empty HUD index"); }
        data.Position = 36;
        writer.Write(labels);
        writer.Write(bodies);
        data.Position = 0;
        using FileStream output = new(destination, FileMode.CreateNew, FileAccess.Write, FileShare.None);
        data.CopyTo(output);
        Console.WriteLine($"Knight HUD candidates: {labels} names, {bodies} distinct lines, {entries} catalog entries.");
        return 0;
    }
}
