if (-not ('HelenConsoleProcessPolicy' -as [type])) {
    Add-Type -TypeDefinition @'
using System.Runtime.InteropServices;
/** Provides process-local, inheritable Windows error-dialog policy for noninteractive development tools. */
public static class HelenConsoleProcessPolicy {
    /** Sets only the calling process error mode and returns the previous mode for checked restoration. */
    [DllImport("kernel32.dll")]
    public static extern uint SetErrorMode(uint mode);
    /** Reads the calling process policy so fixtures can verify suppression before spawning children. */
    [DllImport("kernel32.dll")]
    public static extern uint GetErrorMode();
}
'@
}
