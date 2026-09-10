using System.Globalization;
using System.Text.Json;

namespace HelenHook.Discovery;

/** @brief Strict read-only CLI presentation; PE ownership and mapping remain in the snapshot service. */
public static class DiscoveryCommand {
    /** @brief Consistent camel-case JSON for both output streams; no manual string interpolation of input paths. */
    private static readonly JsonSerializerOptions JsonOptions = new() { PropertyNamingPolicy = JsonNamingPolicy.CamelCase };

    /** @brief Validates command syntax before reading a selected file; emits one result or a nonzero structured error. */
    public static int Run(string[] arguments, TextWriter output, TextWriter errors) {
        try {
            bool inspect = arguments.Length == 2 && arguments[0] == "inspect";
            bool readRva = arguments.Length == 4 && arguments[0] == "read-rva";
            bool findBytes = arguments.Length == 4 && arguments[0] == "find-bytes";
            if (inspect) {
                PeImageSnapshot snapshot = PeImageSnapshot.Read(arguments[1]);
                output.WriteLine(JsonSerializer.Serialize(snapshot.Inspection, JsonOptions));
            } else if (readRva) {
                string hex = arguments[2].StartsWith("0x", StringComparison.OrdinalIgnoreCase) ? arguments[2][2..] : arguments[2];
                if (!uint.TryParse(hex, NumberStyles.AllowHexSpecifier, CultureInfo.InvariantCulture, out uint rva)) { throw new ArgumentException("RVA must be unsigned hexadecimal."); }
                int length = ParseBoundedDecimal(arguments[3], 256);
                PeImageSnapshot snapshot = PeImageSnapshot.Read(arguments[1]);
                output.WriteLine(JsonSerializer.Serialize(snapshot.ReadRva(rva, length), JsonOptions));
            } else if (findBytes) {
                byte[] pattern = ParsePattern(arguments[2]);
                int maximum = ParseBoundedDecimal(arguments[3], 128);
                PeImageSnapshot snapshot = PeImageSnapshot.Read(arguments[1]);
                output.WriteLine(JsonSerializer.Serialize(snapshot.FindBytes(pattern, maximum), JsonOptions));
            } else {
                throw new ArgumentException("Usage: inspect <file> | read-rva <file> <hex-rva> <decimal-length> | find-bytes <file> <hex-pattern> <decimal-max-results>");
            }
            return 0;
        } catch (ArgumentException error) {
            WriteError(errors, "invalid-request", error.Message);
            return 2;
        } catch (Exception error) {
            WriteError(errors, "inspection-failed", error.Message);
            return 1;
        }
    }

    /** @brief Parses a mandatory positive decimal budget without whitespace, signs or implicit defaults. */
    private static int ParseBoundedDecimal(string text, int maximum) {
        if (!int.TryParse(text, NumberStyles.None, CultureInfo.InvariantCulture, out int value) || value < 1 || value > maximum) {
            throw new ArgumentException($"Decimal budget must be 1 through {maximum}.");
        }
        return value;
    }

    /** @brief Accepts only contiguous complete hex bytes within the search budget, never wildcards or encodings. */
    private static byte[] ParsePattern(string text) {
        if (text.Length < 2 || text.Length > 128 || text.Length % 2 != 0) { throw new ArgumentException("Hex pattern must contain 1 through 64 complete bytes."); }
        try { return Convert.FromHexString(text); }
        catch (FormatException error) { throw new ArgumentException("Pattern contains non-hexadecimal characters.", error); }
    }

    /** @brief Emits the sole failure envelope on stderr; stdout remains free of partial results. */
    private static void WriteError(TextWriter errors, string category, string message) {
        errors.WriteLine(JsonSerializer.Serialize(new DiscoveryError { Error = category, Message = message }, JsonOptions));
    }
}
