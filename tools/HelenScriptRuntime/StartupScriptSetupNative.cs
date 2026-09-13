using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
using System.Security.Principal;
using System.Text.RegularExpressions;
using Microsoft.Win32.SafeHandles;

/** @brief Native installation operations used only by the explicit setup tool, never by game startup. */
public static class StartupScriptSetupNative {
    /** @brief Creates an installation-owned profile; existing profiles are errors, never silently adopted. */
    [DllImport("userenv.dll", CharSet = CharSet.Unicode)]
    private static extern int CreateAppContainerProfile(string name, string display, string description, IntPtr capabilities, uint count, out IntPtr sid);
    /** @brief Removes the exact validated installation-owned profile. */
    [DllImport("userenv.dll", CharSet = CharSet.Unicode)]
    private static extern int DeleteAppContainerProfile(string name);
    /** @brief Derives a deterministic SID without creating profile or filesystem state. */
    [DllImport("userenv.dll", CharSet = CharSet.Unicode)]
    private static extern int DeriveAppContainerSidFromAppContainerName(string name, out IntPtr sid);
    /** @brief Frees a SID returned by the AppContainer APIs. */
    [DllImport("advapi32.dll")]
    private static extern IntPtr FreeSid(IntPtr sid);
    /** @brief Opens a retained path identity with no write/delete sharing and without following a leaf reparse point. */
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern SafeFileHandle CreateFile(string path, uint access, uint share, IntPtr security, uint disposition, uint flags, IntPtr template);
    /** @brief Reads fixed Win32 file identity/attribute information from the already pinned handle. */
    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool GetFileInformationByHandle(SafeFileHandle file, IntPtr information);
    /** @brief Restricts setup authority to generated Helen script identities, excluding all unrelated containers. */
    private static void ValidateName(string name) {
        if (name == null || !Regex.IsMatch(name, @"\AHelenHook\.Script\.[0-9a-f]{32}\z")) {
            throw new ArgumentException("Invalid installation-owned script container name.");
        }
    }
    /** @brief Returns the SID to place in one executable's read/execute ACL without creating a profile. */
    public static SecurityIdentifier Derive(string name) {
        ValidateName(name);
        IntPtr sid;
        Marshal.ThrowExceptionForHR(DeriveAppContainerSidFromAppContainerName(name, out sid));
        try { return new SecurityIdentifier(sid); }
        finally { FreeSid(sid); }
    }
    /** @brief Creates the named profile once; caller must persist ownership before calling and check the result. */
    public static void Create(string name) {
        ValidateName(name);
        IntPtr sid;
        Marshal.ThrowExceptionForHR(CreateAppContainerProfile(name, name, "HelenHook startup script worker", IntPtr.Zero, 0, out sid));
        FreeSid(sid);
    }
    /** @brief Deletes only an identity whose successful creation is recorded by the setup receipt. */
    public static void Remove(string name) {
        ValidateName(name);
        Marshal.ThrowExceptionForHR(DeleteAppContainerProfile(name));
    }
    /** @brief Pins an ordinary directory or single-link executable; caller owns the returned handle through ACL changes. */
    public static SafeFileHandle Pin(string path, bool directory) {
        return PinCore(path, directory, 1);
    }
    /** @brief Prevents replacing the receipt directory while allowing setup to create/archive children within it. */
    public static SafeFileHandle PinReceiptDirectory(string path) {
        return PinCore(path, true, 3);
    }
    /** @brief Validates a retained ordinary path with caller-selected read/write sharing; delete sharing is never granted. */
    private static SafeFileHandle PinCore(string path, bool directory, uint sharing) {
        SafeFileHandle handle = CreateFile(path, directory ? 0x00000081u : 0x80060080u, sharing, IntPtr.Zero, 3,
            directory ? 0x02200000u : 0x00200000u, IntPtr.Zero);
        if (handle.IsInvalid) { int error = Marshal.GetLastWin32Error(); handle.Dispose(); throw new Win32Exception(error); }
        IntPtr info = Marshal.AllocHGlobal(52);
        try {
            if (!GetFileInformationByHandle(handle, info)) { throw new Win32Exception(Marshal.GetLastWin32Error()); }
            int attributes = Marshal.ReadInt32(info, 0);
            if ((attributes & 0x400) != 0 || ((attributes & 0x10) != 0) != directory ||
                (!directory && Marshal.ReadInt32(info, 40) != 1)) {
                throw new InvalidOperationException("Setup path must contain only ordinary directories and a single-link file.");
            }
            return handle;
        } catch { handle.Dispose(); throw; }
        finally { Marshal.FreeHGlobal(info); }
    }
}
