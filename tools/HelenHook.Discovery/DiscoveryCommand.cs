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
            if (!inspect && !readRva) { throw new ArgumentException("Usage: inspect <file> | read-rva <file> <hex-rva> <decimal-length>"); }
            uint rva = 0;
            int length = 0;
            if (readRva) {
                string hex = arguments[2].StartsWith("0x", StringComparison.OrdinalIgnoreCase) ? arguments[2][2..] : arguments[2];
                if (!uint.TryParse(hex, NumberStyles.AllowHexSpecifier, CultureInfo.InvariantCulture, out rva) ||
                    !int.TryParse(arguments[3], NumberStyles.None, CultureInfo.InvariantCulture, out length) || length < 1 || length > 256) {
                    throw new ArgumentException("RVA must be unsigned hexadecimal and length must be decimal 1 through 256.");
                }
            }
            PeImageSnapshot snapshot = PeImageSnapshot.Read(arguments[1]);
            if (inspect) { output.WriteLine(JsonSerializer.Serialize(snapshot.Inspection, JsonOptions)); }
            else { output.WriteLine(JsonSerializer.Serialize(snapshot.ReadRva(rva, length), JsonOptions)); }
            return 0;
        } catch (ArgumentException error) {
            WriteError(errors, "invalid-request", error.Message);
            return 2;
        } catch (Exception error) {
            WriteError(errors, "inspection-failed", error.Message);
            return 1;
        }
    }

    /** @brief Emits the sole failure envelope on stderr; stdout remains free of partial results. */
    private static void WriteError(TextWriter errors, string category, string message) {
        errors.WriteLine(JsonSerializer.Serialize(new DiscoveryError { Error = category, Message = message }, JsonOptions));
    }
}
