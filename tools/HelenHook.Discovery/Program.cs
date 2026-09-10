using System.Runtime.InteropServices;

namespace HelenHook.Discovery;

/** @brief Console-only entry point; inspected files are never loaded or executed. */
internal static class Program {
    /** @brief Suppresses Windows crash dialogs for this process without altering machine-wide policy. */
    [DllImport("kernel32.dll")]
    private static extern uint SetErrorMode(uint mode);

    /** @brief Establishes no-dialog behavior before handling user arguments and reports failures through stderr. */
    private static int Main(string[] arguments) {
        if (OperatingSystem.IsWindows()) { SetErrorMode(0x8003); }
        return DiscoveryCommand.Run(arguments, Console.Out, Console.Error);
    }
}
