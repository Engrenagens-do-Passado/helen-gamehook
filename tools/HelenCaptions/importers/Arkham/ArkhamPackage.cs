using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using HelenCaptions;
using static ArkhamArchive;

/// @brief Resolve class imports and export indices before decoding game-specific dialogue records.
internal sealed class ArkhamPackage {
    /// @brief Import names and class names from the cooked package's validated name table.
    readonly string[] Names;
    /// @brief Import rows have two names, one outer, and the imported object name.
    readonly byte[] Imports;
    /// @brief The three inspected Steam editions use 72-byte exports with a 32-bit serial range.
    readonly byte[] Exports;
    /// @brief Only selected dialogue records are fetched from the archive.
    readonly ArkhamArchive Archive;
    /// @brief Index an already validated package summary without opening another file handle.
    internal ArkhamPackage(FileStream file, byte[] header) {
        Archive = new(file, header);
        int start = Word(header, 29);
        int imports = Word(header, 45);
        int exports = Word(header, 37);
        int end = Word(header, 49);
        if (Word(header, 25) is < 1 or > 1000000 || imports - (long)start < 0 ||
            exports - (long)imports != 28L * Word(header, 41) || end - (long)exports != 72L * Word(header, 33)) {
            throw new InvalidDataException("Unexpected Arkham table layout");
        }
        byte[] table = Archive.Read(start, imports - start);
        Names = new string[Word(header, 25)];
        int position = 0;
        for (int i = 0; i < Names.Length; ++i) {
            Names[i] = DialogueText.ReadString(table, ref position);
            position += 8;
        }
        if (position != table.Length) { throw new InvalidDataException("Incorrect name table length"); }
        Imports = Archive.Read(imports, exports - imports);
        Exports = Archive.Read(exports, end - exports);
    }

    /// @brief Resolve the class from a native import, never from the name of the object instance.
    string ClassAt(int index) {
        int reference = Word(Exports, index * 72);
        return reference < 0 ? Names[Word(Imports, checked((-reference - 1) * 28 + 20))] : "";
    }

    /// @brief Preserve numbered FNames as separate native paths while keeping export identity stable.
    string ObjectName(int index) {
        int number = Word(Exports, index * 72 + 16);
        string name = Names[Word(Exports, index * 72 + 12)];
        return number == 0 ? name : name + "_" + (number - 1);
    }

    /// @brief Resolve the exact dialogue object class without treating a voice or channel as a character.
    string? DialogueObject(int reference, string expected) {
        if (reference < 0 && reference >= -Imports.Length / 28) {
            int row = (-reference - 1) * 28;
            if (Names[Word(Imports, row + 8)] == expected && Word(Imports, row + 24) == 0) {
                return Names[Word(Imports, row + 20)];
            }
        } else if (reference > 0 && reference <= Exports.Length / 72 && ClassAt(reference - 1) == expected) {
            return ObjectName(reference - 1);
        }
        return null;
    }

    /// @brief Separate local classes from imports when inventorying visual effects. Class defaults are templates.
    internal void AuditVisuals(VisualAudit audit, string file) {
        int count = Exports.Length / 72;
        for (int i = 0; i < count; ++i) {
            int reference = Word(Exports, i * 72);
            if (reference == 0) { continue; }
            if (reference > count || reference < -Imports.Length / 28) {
                throw new InvalidDataException("Visual audit encountered an invalid class reference");
            }
            string type = reference < 0 ? ClassAt(i) : Names[Word(Exports, (reference - 1) * 72 + 12)];
            if (!VisualAudit.Includes(type)) { continue; }
            string name = Names[Word(Exports, i * 72 + 12)];
            if (name.StartsWith("Default__", StringComparison.Ordinal)) { continue; }
            int outer = Word(Exports, i * 72 + 8);
            if (outer > count || outer < -Imports.Length / 28) {
                throw new InvalidDataException("Visual audit encountered an invalid owner reference");
            }
            string owner = outer > 0 ? Names[Word(Exports, (outer - 1) * 72 + 12)] : "";
            if (owner.StartsWith("Default__", StringComparison.Ordinal)) { continue; }
            audit.Record(file, i + 1, type, name, owner);
        }
    }

    /// @brief Fetch an object's serialized data, using its own byte range instead of adjacent records.
    byte[] Payload(int index) => Archive.Read(Word(Exports, index * 72 + 40), Word(Exports, index * 72 + 36));

    /// @brief Resolve voice and thought independently. A missing or mixed channel keeps the dialogue unmarked.
    Dictionary<int, string?> ReadVoices(Dictionary<int, bool> thoughts) {
        Dictionary<int, string?> result = [];
        for (int i = 0; i < Exports.Length / 72; ++i) {
            if (ClassAt(i) != "AkDialogueLineSingle") { continue; }
            byte[] data = Payload(i);
            if (data.Length < 8 || Word(data, 0) != 0xac0010) { continue; }
            int target = Word(data, 4);
            if (target < 1 || target > Exports.Length / 72 || ClassAt(target - 1) != "AkDialogueEvent") { continue; }
            int pos = 8;
            while (pos <= data.Length - 8 && Word(data, pos) is 0xb4000d or 0xc4000d) {
                pos += 4;
                DialogueText.ReadString(data, ref pos);
            }
            string? voice = null;
            if (pos <= data.Length - 8 && Word(data, pos) == 0x6c0010) {
                voice = DialogueObject(Word(data, pos + 4), "AkDialogueVoice");
                pos += 8;
            }
            string? channel = pos <= data.Length - 8 && Word(data, pos) == 0x740010
                ? DialogueObject(Word(data, pos + 4), "AkDialogueType") : null;
            bool thought = channel is "Thought" or "Thought_Low";
            if (!thoughts.TryAdd(target, thought) && !thought) { thoughts[target] = false; }
            if (!result.TryAdd(target, voice) && result[target] != voice) { result[target] = null; }
        }
        return result;
    }

    /// @brief Import only real event exports. Preserve the package hash, path, export number and raw character.
    internal void Import(CaptionDatabase db, SpeakerCredits credits, FileStream file, string title, bool accessible) {
        string source = Path.GetFileName(file.Name);
        string expected = title == "knight" ? "AkDialogueEvent" : "RDialogueEvent";
        if (!Names.Contains(expected)) { return; }
        Dictionary<int, bool> thoughts = [];
        Dictionary<int, string?> voices = title == "knight" ? ReadVoices(thoughts) : [];
        bool added = false;
        for (int i = 0; i < Exports.Length / 72; ++i) {
            if (ClassAt(i) != expected) { continue; }
            if (!added) {
                file.Position = 0;
                string hash = Convert.ToHexStringLower(SHA256.HashData(file));
                db.AddSource(source, JsonSerializer.Serialize(new { sha256 = hash, exportClass = expected }));
                added = true;
            }
            string key = (i + 1).ToString(System.Globalization.CultureInfo.InvariantCulture);
            string id = "dialogue:" + source + "#" + key;
            try {
                DialogueText text = new(Names, Payload(i), title);
                if (text.AmbiguousLanguages) { Console.Error.WriteLine($"Unresolved LANG_Deu in {id}"); }
                string? voice = voices.GetValueOrDefault(i + 1);
                db.AddEvent(id, source, key, ObjectName(i), text.Character, voice);
                text.Save(db, id, credits.Register(db, text.Character, voice), accessible && thoughts.GetValueOrDefault(i + 1));
            } catch (Exception error) {
                throw new InvalidDataException(id + " " + ObjectName(i), error);
            }
        }
    }

    /// @brief Decode the same dialogue exports as import and verify every source and event before classifying empty text.
    internal void AuditGaps(GapCatalog catalog, FileStream file, string title) {
        string source = Path.GetFileName(file.Name);
        string expected = title == "knight" ? "AkDialogueEvent" : "RDialogueEvent";
        if (!Names.Contains(expected)) { return; }
        Dictionary<int, bool> thoughts = [];
        Dictionary<int, string?> voices = title == "knight" ? ReadVoices(thoughts) : [];
        bool verified = false;
        for (int index = 0; index < Exports.Length / 72; ++index) {
            if (ClassAt(index) != expected) { continue; }
            if (!verified) {
                file.Position = 0;
                catalog.VerifySource(source, Convert.ToHexStringLower(SHA256.HashData(file)));
                verified = true;
            }
            string key = (index + 1).ToString(System.Globalization.CultureInfo.InvariantCulture);
            string id = "dialogue:" + source + "#" + key;
            try {
                DialogueText text = new(Names, Payload(index), title);
                catalog.VerifyEvent(id, source, key, ObjectName(index), voices.GetValueOrDefault(index + 1), text);
            } catch (Exception error) {
                throw new InvalidDataException(id + ": " + error.Message, error);
            }
        }
    }
}
