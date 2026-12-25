using System.Text.Json;
using System.Text.Json.Nodes;
using System.Text.RegularExpressions;

static class Configuration
{
    // Keep these bounds and aliases in sync with ConfigManager::Load and ClampConfig.
    static readonly Dictionary<string, (double Min, double Max)> Bounds = new()
    {
        ["arrowSize"] = (12,56), ["trailWidth"] = (3,32), ["trailDurationMs"] = (60,600),
        ["trailOpacity"] = (.05,1), ["arrowOpacity"] = (.2,1), ["morphStartSpeed"] = (40,1200),
        ["morphFullSpeed"] = (160,4000), ["morphInMs"] = (15,300), ["morphOutMs"] = (30,500),
        ["glowStrength"] = (0,1), ["autoHideDelaySec"] = (0,300), ["maxTrailNodes"] = (12,128),
        ["remoteCursorScale"] = (.2,2.5)
    };

    static readonly Dictionary<string, string> Choices = new()
    {
        ["preset"] = "mist skydive obsidian pure fluid neon invert adaptive custom",
        ["cursorStyle"] = "skydive classic osu dot paperplane paper_plane plane lightning bolt flash native system customskin custom_skin skin",
        ["trailStyle"] = "comet neon beads osu minimal fluid",
        ["morphAnimation"] = "grow spin rotate classic"
    };

    static bool Valid(string key, JsonNode? value, JsonNode? fallback)
    {
        if (value == null || fallback == null) return false;
        var kind = value.GetValueKind();
        if (fallback.GetValueKind() is JsonValueKind.True or JsonValueKind.False)
            return kind is JsonValueKind.True or JsonValueKind.False;
        if (kind != fallback.GetValueKind()) return false;
        if (kind != JsonValueKind.String) return true;
        var s = value.GetValue<string>().Trim();
        if (Choices.TryGetValue(key, out var options))
            return options.Split(' ').Contains(s, StringComparer.OrdinalIgnoreCase);
        return key switch
        {
            "language" => s == value.GetValue<string>() && s.Length <= 35 &&
                Regex.IsMatch(s, @"^[A-Za-z0-9]+(-[A-Za-z0-9]+)*$"),
            "customColor" or "customAccent" or "customTrailColor" =>
                (key == "customTrailColor" && s == "") || Regex.IsMatch(s, @"^#?([a-fA-F0-9]{3}|[a-fA-F0-9]{6}|[a-fA-F0-9]{8})$"),
            "toggleHotkey" or "settingsHotkey" => s.ToLowerInvariant() is "" or "none" or "off" or "disabled" ||
                s.Split('+').Any(t => Regex.IsMatch(t.Trim(), @"^([a-zA-Z0-9]|[fF]0*([1-9]|1[0-9]|2[0-4]))$")),
            _ => true
        };
    }

    public static JsonObject Merge(JsonObject user, JsonObject template)
    {
        var result = user.DeepClone().AsObject();
        var defaults = template.DeepClone().AsObject();
        if (defaults.Count == 0) throw new InvalidDataException("Empty release configuration");
        if (defaults.ContainsKey("morphAnimation") && !Valid("morphAnimation", result["morphAnimation"], "grow"))
        {
            if (Valid("morphAnimation", result["recoveryStyle"], "grow"))
                result["morphAnimation"] = result["recoveryStyle"]!.DeepClone();
            else if (result["keepArrowOrientation"] is JsonValue flag && flag.TryGetValue<bool>(out var keep))
                result["morphAnimation"] = keep ? "grow" : "spin";
        }
        foreach (var old in new[] { "recoveryStyle", "keepArrowOrientation", "directionalRecovery", "hideSystemArrow" })
            if (!defaults.ContainsKey(old)) result.Remove(old);

        // The portable template omits several settings saved by the native UI.
        defaults.TryAdd("enableTrail", true);
        defaults.TryAdd("enableMorph", true);
        defaults.TryAdd("breathingEffect", false);
        defaults.TryAdd("customSkinPath", "");
        defaults.TryAdd("realInvertCursor", result["preset"]?.ToString().Trim().ToLowerInvariant() is "invert" or "adaptive");

        foreach (var (key, fallback) in defaults)
        {
            if (!Valid(key, result[key], fallback)) result[key] = fallback?.DeepClone();
            if (Bounds.TryGetValue(key, out var range) && result[key]?.GetValueKind() == JsonValueKind.Number)
            {
                var n = result[key]!.GetValue<double>();
                var fixedValue = Math.Clamp(n, range.Min, range.Max);
                if (key == "maxTrailNodes") fixedValue = Math.Round(fixedValue, MidpointRounding.AwayFromZero);
                if (n != fixedValue) result[key] = fixedValue;
            }
        }
        if (result["morphStartSpeed"]?.GetValueKind() == JsonValueKind.Number &&
            result["morphFullSpeed"]?.GetValueKind() == JsonValueKind.Number)
        {
            double min = result["morphStartSpeed"]!.GetValue<double>() + 120;
            if (result["morphFullSpeed"]!.GetValue<double>() < min) result["morphFullSpeed"] = min;
        }
        if (result["disabledProcesses"] is JsonArray apps)
            for (int i = apps.Count - 1; i >= 0; --i)
                if (apps[i]?.GetValueKind() != JsonValueKind.String) apps.RemoveAt(i);
        return result;
    }
}
