using System.Text.Json;
using System.Text.Json.Nodes;
using GameAccessibility;

try {
    if (args.Length is < 2 or > 3) {
        throw new ArgumentException("asylum PLAN | origins PLAN CURRENT_RUNTIME | city-preview PLAN CURRENT_RUNTIME | knight-preview PLAN");
    }
    JsonObject plan = JsonNode.Parse(File.ReadAllText(args[1]))!.AsObject();
    JsonNode result = args[0] switch {
        "asylum" when args.Length == 2 => CaptionAdapter.Asylum(plan),
        "knight-preview" when args.Length == 2 => CaptionAdapter.KnightPreview(plan),
        "city-preview" when args.Length == 3 => CaptionAdapter.CityPreview(plan, JsonNode.Parse(File.ReadAllText(args[2]))!.AsObject()),
        "origins" when args.Length == 3 => CaptionAdapter.Origins(plan, JsonNode.Parse(File.ReadAllText(args[2]))!.AsObject()),
        _ => throw new ArgumentException("Invalid adapter or input count")
    };
    Console.WriteLine(result.ToJsonString(new JsonSerializerOptions { WriteIndented = true }));
    return 0;
} catch (Exception error) {
    Console.Error.WriteLine(error.Message);
    return 1;
}
