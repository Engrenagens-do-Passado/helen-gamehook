using System.Buffers.Binary;
using System.Text;
using HelenCaptions;
using static ArkhamArchive;

/// @brief Extract authored localized dialogue fields while leaving uncertain durations unassigned.
internal sealed class DialogueText {
    /// @brief Strict decoder for negative UE3 FString lengths, including surrogate pairs.
    static readonly Encoding Wide = new UnicodeEncoding(false, false, true);
    /// @brief UE3 single-byte strings store western punctuation in the Windows character set.
    static readonly Encoding Narrow = CodePagesEncodingProvider.Instance.GetEncoding(1252)!;
    /// @brief The package's own name map resolves serialized property indices and enum values.
    readonly string[] Names;
    /// @brief Entries are ordered within a language. Timings are relative to the audio event.
    readonly Dictionary<string, SortedDictionary<long, string>> Lines = [];
    /// @brief Record whether the serialized subtitle field exists, independently of its payload length.
    bool SubtitleFieldPresent;
    /// @brief Count declared language records before blank strings or ambiguous tags are rejected.
    int LanguageRecords;
    /// @brief Count subtitle arrays actually present under language records, including arrays with no rows.
    int SubtitleArrays;
    /// @brief Count serialized phrase rows independently of whether they contain a Text property.
    int PhraseRecords;
    /// @brief Count explicit phrase strings before filtering whitespace and uncertain languages.
    int TextFields;
    /// @brief Count strings that the normal importer excludes because they contain only whitespace.
    int BlankStrings;
    /// @brief Distinguish repeated LANG_Deu records from a lone LANG_Deu-only localization.
    bool RepeatedGermanTag;

    /// @brief Select a serializer based on the verified game profile, never a guessed text pattern.
    internal DialogueText(string[] names, byte[] data, string title) {
        Names = names;
        if (title == "knight") {
            ReadKnight(FindArray(data, "DialogueText", 0x90));
        } else if (title == "city") {
            if (data.Length >= 28 && Word(data, 20) == 0x34000d) {
                int offset = 24;
                Character = Clean(ReadString(data, ref offset));
            }
            ReadCity(FindArray(data, "LocalizedSubtitles", 0x9c));
        } else {
            ReadOrigins(data);
        }
    }

    /// @brief The single-tag LANG_Deu exports include English placeholders and mixed-language arrays.
    internal bool AmbiguousLanguages { get; private set; }
    /// @brief Native character field, absent for voice-based Knight exports.
    internal string? Character { get; private set; }

    /// @brief Count all nonblank phrases retained by the same language policy used for catalog imports.
    internal int ImportedTextCount => Lines.Values.Sum(language => language.Count);

    /// @brief Explain zero imported phrases using only observed fields, counts and language rejection rules.
    internal string GapReason {
        get {
            if (ImportedTextCount != 0) { return "native-text-present-outside-catalog"; }
            List<string> reasons = [];
            if (!SubtitleFieldPresent) { reasons.Add("subtitle-field-absent"); }
            else if (LanguageRecords == 0) { reasons.Add("subtitle-language-array-empty"); }
            else if (SubtitleArrays == 0) { reasons.Add("language-records-without-subtitles-field"); }
            else if (PhraseRecords == 0) { reasons.Add("subtitle-phrase-arrays-empty"); }
            else if (TextFields == 0) { reasons.Add("subtitle-rows-without-text-field"); }
            if (BlankStrings > 0) { reasons.Add("blank-subtitle-strings"); }
            if (AmbiguousLanguages) {
                reasons.Add(RepeatedGermanTag ? "ambiguous-lang-deu-repeated" : "ambiguous-lang-deu-only");
            }
            if (reasons.Count == 0) { throw new InvalidDataException("Unclassified empty subtitle structure"); }
            return string.Join(";", reasons);
        }
    }

    /// @brief Reject embedded terminators, invalid lengths and incomplete UTF-16 code units.
    internal static string ReadString(ReadOnlySpan<byte> data, ref int position) {
        int count = Word(data, position);
        position += 4;
        if (count == 0) { return ""; }
        int size = checked(count < 0 ? count * -2 : count);
        int end = count < 0 ? 2 : 1;
        ReadOnlySpan<byte> buffer = data.Slice(position, size);
        position += size;
        if (buffer[^1] != 0 || end == 2 && buffer[^2] != 0) { throw new InvalidDataException("FString terminator"); }
        string value = (count < 0 ? Wide : Narrow).GetString(buffer[..^end]);
        if (value.Contains('\0')) { throw new InvalidDataException("Embedded zero in FString"); }
        return value;
    }

    /// @brief Treat blank and None character properties as missing evidence.
    static string? Clean(string value) => string.IsNullOrWhiteSpace(value) || value == "None" ? null : value.Trim();

    /// @brief Match the compact property type, member offset and full package-specific FName.
    ReadOnlySpan<byte> FindArray(ReadOnlySpan<byte> data, string name, int member) {
        int index = Array.IndexOf(Names, name);
        if (index < 0) { return []; }
        Span<byte> tag = stackalloc byte[12];
        tag.Clear();
        BinaryPrimitives.WriteInt32LittleEndian(tag, (member << 16) | 9);
        BinaryPrimitives.WriteInt32LittleEndian(tag[4..], index);
        int pos = data.IndexOf(tag);
        if (pos < 0) { return []; }
        SubtitleFieldPresent = true;
        if (Word(data, pos + 16) != 0 || data[(pos + 12)..].IndexOf(tag) >= 0) {
            throw new InvalidDataException("Ambiguous array " + name);
        }
        return data.Slice(pos + 20, Word(data, pos + 12));
    }

    /// @brief Store one nonblank phrase per locale and timestamp without inventing a duration.
    void Add(string language, string value, float seconds) {
        if (!float.IsFinite(seconds) || seconds < 0) { throw new InvalidDataException("Invalid cue time"); }
        ++TextFields;
        if (string.IsNullOrWhiteSpace(value)) { ++BlankStrings; return; }
        string locale = ArkhamLanguages.Locale(language);
        if (!Lines.ContainsKey(locale)) { Lines.Add(locale, []); }
        Lines[locale].Add(checked((long)Math.Round(seconds * 1000.0)), value);
    }

    /// @brief Knight's DialogueText stores English alone or eleven strings in the build-specific localization order.
    void ReadKnight(ReadOnlySpan<byte> array) {
        if (array.IsEmpty) { return; }
        int count = Word(array, 0);
        if (count is not (1 or 11)) { throw new InvalidDataException("Knight language count " + count); }
        LanguageRecords += count;
        PhraseRecords += count;
        ++SubtitleArrays;
        int pos = 4;
        for (int index = 0; index < count; ++index) {
            string text = ReadString(array, ref pos);
            Add(ArkhamLanguages.KnightDialogue[index], text, 0);
        }
        if (pos != array.Length) { throw new InvalidDataException("Knight language extent"); }
    }

    /// @brief City nests timed strings under explicit language codes and compact member offsets.
    void ReadCity(ReadOnlySpan<byte> array) {
        if (array.IsEmpty) { return; }
        int pos = 4;
        int count = Word(array, 0);
        LanguageRecords += count;
        for (int i = 0; i < count; ++i) {
            Require(array, ref pos, 13);
            string language = ReadString(array, ref pos);
            Require(array, ref pos, 0xc0009);
            if (Names[Word(array, pos)] != "Subtitles") { throw new InvalidDataException("City language array"); }
            int end = checked(pos + 16 + Word(array, pos + 8));
            pos += 16;
            int cues = Word(array, pos);
            ++SubtitleArrays;
            PhraseRecords += cues;
            pos += 4;
            for (int j = 0; j < cues; ++j) {
                Require(array, ref pos, 13);
                string text = ReadString(array, ref pos);
                Require(array, ref pos, 0xc0004);
                Add(language, text, BinaryPrimitives.ReadSingleLittleEndian(array[pos..]));
                pos += 4;
                End(array, ref pos);
            }
            if (pos != end) { throw new InvalidDataException("City subtitle extent"); }
            End(array, ref pos);
        }
        if (pos != array.Length) { throw new InvalidDataException("City language extent"); }
    }

    /// @brief Assert that a compact member begins at the expected record boundary.
    static void Require(ReadOnlySpan<byte> data, ref int position, int tag) {
        if (Word(data, position) != tag) { throw new InvalidDataException($"Expected tag {tag:X} at {position}"); }
        position += 4;
    }

    /// @brief A zero property type terminates one compact struct.
    static void End(ReadOnlySpan<byte> data, ref int position) {
        if (BinaryPrimitives.ReadUInt16LittleEndian(data[position..]) != 0) { throw new InvalidDataException("Missing end"); }
        position += 2;
    }

    /// @brief Origins stores typed named properties. Boolean payloads occupy one byte despite a zero size field.
    string Property(ReadOnlySpan<byte> data, ref int pos, out ReadOnlySpan<byte> value) {
        int type = BinaryPrimitives.ReadUInt16LittleEndian(data[pos..]);
        pos += 2;
        value = [];
        if (type == 0) { return ""; }
        string name = Names[Word(data, pos)];
        int size = type == 3 ? 1 : Word(data, pos + 8);
        pos += 16;
        value = data.Slice(pos, size);
        pos += size;
        return name;
    }

    /// @brief Extract the native character and the language-tagged subtitles without using debug filenames.
    void ReadOrigins(ReadOnlySpan<byte> data) {
        int pos = 4;
        string name;
        while ((name = Property(data, ref pos, out ReadOnlySpan<byte> value)) != "") {
            if (name == "CharacterName") {
                int cursor = 0;
                Character = Clean(ReadString(value, ref cursor));
            } else if (name == "LocalizedSubtitles") {
                SubtitleFieldPresent = true;
                ReadLanguages(value);
            }
        }
    }

    /// @brief Read each Origins localization independently of its position in the array.
    void ReadLanguages(ReadOnlySpan<byte> array) {
        HashSet<string> seen = new(StringComparer.OrdinalIgnoreCase);
        int pos = 4;
        LanguageRecords += Word(array, 0);
        for (int i = 0; i < Word(array, 0); ++i) {
            string? language = null;
            string name;
            while ((name = Property(array, ref pos, out ReadOnlySpan<byte> value)) != "") {
                if (name == "Language") { language = Names[Word(value, 0)]; }
                else if (name == "Subtitles") {
                    ++SubtitleArrays;
                    if (language == null) { throw new InvalidDataException("Missing language"); }
                    if (!seen.Add(language)) {
                        if (language != "LANG_Deu") { throw new InvalidDataException("Repeated language " + language); }
                        AmbiguousLanguages = true;
                        RepeatedGermanTag = true;
                        Lines.Remove("de");
                    } else {
                        ReadCues(value, language);
                    }
                }
            }
        }
        if (Lines.Count == 1 && Lines.ContainsKey("de")) {
            Lines.Remove("de");
            AmbiguousLanguages = true;
        }
        if (pos != array.Length || (AmbiguousLanguages && seen.Count != 1 && Lines.Count != 0)) { throw new InvalidDataException("Origins language extent or repeated tag"); }
    }

    /// @brief Decode nested text and time properties, preserving only actual nonblank subtitle strings.
    void ReadCues(ReadOnlySpan<byte> array, string language) {
        int pos = 4;
        PhraseRecords += Word(array, 0);
        for (int i = 0; i < Word(array, 0); ++i) {
            string? text = null;
            float? time = null;
            string name;
            while ((name = Property(array, ref pos, out ReadOnlySpan<byte> value)) != "") {
                if (name == "Text") {
                    int cursor = 0;
                    text = ReadString(value, ref cursor);
                } else if (name == "Time") { time = BinaryPrimitives.ReadSingleLittleEndian(value); }
            }
            if (text != null) { Add(language, text, time ?? throw new InvalidDataException("Missing cue time")); }
        }
        if (pos != array.Length) { throw new InvalidDataException("Origins subtitle extent"); }
    }

    /// @brief Match translations by cue time. Unresolved voice types remain available for review on the event.
    internal void Save(CaptionDatabase db, string id, string? speaker, bool thought) {
        HashSet<long> times = [];
        foreach (var entry in Lines) {
            foreach (var phrase in entry.Value) {
                string key = phrase.Key.ToString(System.Globalization.CultureInfo.InvariantCulture);
                if (times.Add(phrase.Key)) { db.AddCue(id, key, thought ? "thought" : "dialogue", phrase.Key, null, speaker); }
                db.ImportText(id, key, entry.Key, phrase.Value);
            }
        }
    }
}
