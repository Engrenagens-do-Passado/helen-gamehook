using System.Globalization;
using System.Text;
using HelenCaptions;

Console.OutputEncoding = Encoding.UTF8;
try {
    if (args is ["init", string destination, string game, string build]) {
        using CaptionDatabase db = CaptionDatabase.Create(destination, game, build);
        db.Commit();
    } else if (args.Length is 4 or 5 && args[0] == "show") {
        using CaptionDatabase db = CaptionDatabase.Open(args[1]);
        long? time = args.Length == 5 ? long.Parse(args[4], CultureInfo.InvariantCulture) : null;
        foreach (Caption cue in db.Read(args[2], args[3], time)) {
            Console.WriteLine($"{cue.Id}\t{cue.StartMs}\t{cue.EndMs}\t{cue.Kind}\t{cue.SpeakerId}\t{cue.Name}\t{cue.Rgb:X6}\t{cue.VoiceType}\t{cue.Text}");
        }
    } else if (args.Length >= 2 && args[0] is "event" or "add" or "text" or "speaker") {
        using CaptionDatabase db = CaptionDatabase.Open(args[1], writable: true);
        switch (args) {
            case ["event", _, string id]:
                db.AddEvent(id, "author", id, id);
                break;
            case ["add", _, string ev, string key, string kind, string start, string end, string who, string lang, string body]:
                db.AddCue(ev, key, kind, long.Parse(start, CultureInfo.InvariantCulture),
                    long.Parse(end, CultureInfo.InvariantCulture), who == "-" ? null : who);
                db.SetText(ev, key, lang, body);
                break;
            case ["text", _, string eventId, string cue, string locale, string text]:
                db.SetText(eventId, cue, locale, text);
                break;
            case ["speaker", _, string speaker, string language, string color, string name] when color.Length == 6:
                db.SetSpeaker(speaker, language, name, int.Parse(color, NumberStyles.HexNumber, CultureInfo.InvariantCulture));
                break;
            default:
                throw new ArgumentException("Invalid edit arguments. See README.");
        }
        db.Commit();
    } else {
        throw new ArgumentException("Usage: CaptionTool init|event|add|speaker|text|show <db> ...");
    }
    return 0;
} catch (Exception error) {
    Console.Error.WriteLine(error.Message);
    return 1;
}
