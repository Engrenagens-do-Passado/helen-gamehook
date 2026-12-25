using System.Text.Json.Nodes;

namespace GameAccessibility;

/// @brief Convert a verified plan to the existing Arkham adapters. Never dispatch arbitrary manifest keys.
public static class CaptionAdapter {
    /// @brief Validate the pack revision and any required HUD language. The host checks the installation separately.
    static void Check(JsonObject plan, string game, string build, string mod, bool requiresEnglishHud) {
        JsonObject context = plan["context"]!.AsObject();
        if (plan["schemaVersion"]?.GetValue<string>() != "0.3.0" || plan["registryVersion"]?.GetValue<string>() is not ("0.3.0" or "0.4.0") ||
            plan["gameId"]?.GetValue<string>() != game || plan["phase"]?.GetValue<string>() != "planned" ||
            plan["provenance"]?.GetValue<string>() != "observed" || plan["ready"]?.GetValue<bool>() != true ||
            context["platform"]?.GetValue<string>() != "windows" || context["build"]?.GetValue<string>() != build ||
            (requiresEnglishHud && context["language"]?.GetValue<string>() != "en") ||
            !context["mods"]!.AsArray().Any(node => node?.GetValue<string>() == mod)) {
            throw new InvalidDataException("Incompatible caption plan or build");
        }
        foreach (var entry in plan["results"]!.AsObject()) {
            JsonObject result = entry.Value!.AsObject();
            if (result["priority"]?.GetValue<string>() == "required" && result["outcome"]?.GetValue<string>() != "met") {
                throw new InvalidDataException("Required preference not met");
            }
        }
    }

    /// @brief Cross-check evidence and bounds before merging any setting or emitting any event.
    static int Selection(JsonObject plan, string feature, string key, int min, int max) {
        JsonObject result = plan["results"]![feature]!.AsObject();
        int value = plan["settings"]![key]!.GetValue<int>();
        if (value < min || value > max || result["native"]?.GetValue<int>() != value ||
            result["outcome"]?.GetValue<string>() != "met" || result["implementation"]?.GetValue<string>() != "mod" ||
            result["target"]?.GetValue<string>() != key || !JsonNode.DeepEquals(result["matched"], result["requested"])) {
            throw new InvalidDataException("Unverified caption setting " + key);
        }
        return value;
    }

    /// @brief Prepare an independent runtime configuration. Preserve unrelated values and the English speech bank.
    public static JsonObject Origins(JsonObject plan, JsonObject current) {
        const string styled = "batman-origins-subtitles-v4";
        const string legacy = "helenhook-origins-pack03";
        JsonArray mods = plan["context"]!["mods"]!.AsArray();
        bool configurable = mods.Any(node => node?.GetValue<string>() == styled);
        if (configurable && mods.Any(node => node?.GetValue<string>() == legacy)) {
            throw new InvalidDataException("Choose one Origins pack revision");
        }
        Check(plan, "batman-arkham-origins", "steam-243683", configurable ? styled : legacy, requiresEnglishHud: true);
        const string key = "origins.captionLanguage";
        const string feature = "text.subtitle_language";
        if (current["origins.hudLanguage"]?.GetValue<int>() != 2 || (!configurable && plan["settings"]!.AsObject().Count != 1) ||
            plan["context"]!["mode"]?.GetValue<string>() != "single_player") {
            throw new InvalidDataException("Expected a single-player English Origins HUD and compatible settings");
        }
        if (configurable) { return ApplyStyle(plan, current, "origins."); }
        int language = Selection(plan, feature, key, 1, 2);
        if (plan["results"]![feature]!["matched"]?.GetValue<string>() != (language == 1 ? "pt-BR" : "en")) {
            throw new InvalidDataException("Wrong language mapping");
        }
        JsonObject output = current.DeepClone().AsObject();
        output[key] = language;
        return output;
    }

    /// @brief Apply only the City sample controls to a copy of an existing preview pack's settings.
    public static JsonObject CityPreview(JsonObject plan, JsonObject current) {
        Check(plan, "batman-arkham-city", "steam-3718300", "batman-city-caption-preview", requiresEnglishHud: false);
        if (plan["context"]!["mode"]?.GetValue<string>() != "caption_preview") {
            throw new InvalidDataException("City sample settings require caption_preview mode");
        }
        return ApplyStyle(plan, current, "city.");
    }

    /// @brief Validate the independent x64 preview and return only its own known parameters.
    public static JsonObject KnightPreview(JsonObject plan) {
        Check(plan, "batman-arkham-knight", "steam-13250859", "batman-knight-caption-preview", requiresEnglishHud: true);
        if (plan["context"]!["mode"]?.GetValue<string>() != "caption_preview") {
            throw new InvalidDataException("Knight preview cannot apply to gameplay");
        }
        return ApplyStyle(plan, new JsonObject(), "knight.");
    }

    /// @brief Only callers above choose a prefix. No arbitrary keys are copied from a manifest.
    static JsonObject ApplyStyle(JsonObject plan, JsonObject current, string prefix) {
        JsonObject settings = plan["settings"]!.AsObject();
        int names = Selection(plan, "text.speaker_names", prefix + "names", 0, 1);
        int language = Selection(plan, "text.subtitle_language", prefix + "captionLanguage", 1, 2);
        if (plan["results"]!["text.subtitle_language"]!["matched"]?.GetValue<string>() != (language == 1 ? "pt-BR" : "en") ||
            settings.Count != 4 + names || settings.ContainsKey(prefix + "colors") != (names == 1)) {
            throw new InvalidDataException("Inconsistent caption language or speaker settings");
        }
        JsonObject output = current.DeepClone().AsObject();
        output[prefix + "captionLanguage"] = language;
        output[prefix + "names"] = names;
        output[prefix + "background"] = Selection(plan, "text.subtitle_opacity", prefix + "background", 0, 4);
        output[prefix + "size"] = Selection(plan, "text.subtitle_size", prefix + "size", 0, 5);
        if (names == 1) {
            output[prefix + "colors"] = Selection(plan, "text.speaker_colors", prefix + "colors", 0, 1);
        } else if (prefix != "city.") {
            output[prefix + "colors"] = 0;
        }
        return output;
    }

    /// @brief Prepare the bounded event payloads consumed by Asylum's isolated subtitle worker.
    public static JsonArray Asylum(JsonObject plan) {
        Check(plan, "batman-arkham-asylum", "steam-goty-1.0", "batman-aa-live-subtitles", requiresEnglishHud: true);
        JsonArray proposals = [];
        foreach (var setting in plan["settings"]!.AsObject()) {
            switch (setting.Key) {
                case "subtitle.change": Add(proposals, plan, 23, "text.subtitle_size", setting.Key, 5); break;
                case "caption.enabled": Add(proposals, plan, 41, "text.subtitles", setting.Key, 1); break;
                case "caption.names": Add(proposals, plan, 42, "text.speaker_names", setting.Key, 1); break;
                case "caption.colors": Add(proposals, plan, 43, "text.speaker_colors", setting.Key, 1); break;
                case "caption.background": Add(proposals, plan, 44, "text.subtitle_opacity", setting.Key, 4); break;
                default: throw new InvalidDataException("Not an approved Asylum event");
            }
        }
        return proposals;
    }

    /// @brief Keep event numbers in the host bridge. No manifest can supply an arbitrary command.
    static void Add(JsonArray proposals, JsonObject plan, int id, string feature, string key, int maximum) {
        int value = Selection(plan, feature, key, 0, maximum);
        proposals.Add(new JsonObject { ["eventId"] = id, ["values"] = new JsonArray(value) });
    }
}
