using System;
using System.IO;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.Text.RegularExpressions;

/** Owns the generated worker identity and original DACL outside the disposable supervisor. */
public sealed class FixtureRecoveryOwner : IDisposable {
    /** Pins the worker image until recovery has finished; never inherited by child processes. */
    private readonly SafeFileHandle Image;
    /** Native security descriptor containing the original DACL. */
    private IntPtr Original;
    /** Borrowed ACL pointer owned by Original. */
    private readonly IntPtr Dacl;
    /** Original DACL inheritance/protection flags needed for exact restoration. */
    private readonly uint Protection;
    /** Retains ancestor identities until checked recovery finishes. No directory ACL is changed. */
    private readonly List<SafeFileHandle> Directories=new List<SafeFileHandle>();
    /** Opens only an existing generated worker without following a final-component reparse point. */
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    private static extern SafeFileHandle CreateFile(string path,uint access,uint share,IntPtr security,uint creation,uint flags,IntPtr template);
    /** Captures security from the retained file identity rather than resolving the path again. */
    [DllImport("advapi32.dll")]
    private static extern uint GetSecurityInfo(SafeFileHandle handle,uint type,uint information,IntPtr owner,IntPtr group,out IntPtr dacl,IntPtr sacl,out IntPtr descriptor);
    /** Reads inheritance protection metadata from the captured descriptor. */
    [DllImport("advapi32.dll", SetLastError=true)]
    private static extern bool GetSecurityDescriptorControl(IntPtr descriptor,out ushort control,out uint revision);
    /** Restores the captured DACL on the same retained object. */
    [DllImport("advapi32.dll")]
    private static extern uint SetSecurityInfo(SafeFileHandle handle,uint type,uint information,IntPtr owner,IntPtr group,IntPtr dacl,IntPtr sacl);
    /** Releases the Windows-allocated descriptor after restoration. */
    [DllImport("kernel32.dll")]
    private static extern IntPtr LocalFree(IntPtr pointer);
    /** Deletes only exact names registered by the supervisor before profile creation. */
    [DllImport("userenv.dll", CharSet=CharSet.Unicode)]
    private static extern int DeleteAppContainerProfile(string name);
    /** Queries attributes from a retained identity, including final-component reparse metadata. */
    [DllImport("kernel32.dll", SetLastError=true)]
    private static extern bool GetFileInformationByHandleEx(SafeFileHandle handle,int kind,IntPtr information,uint size);
    /** Rejects reparse points and non-directory ancestors without resolving a second path. */
    private static void RequireOrdinary(SafeFileHandle handle,bool directory) {
        IntPtr buffer=Marshal.AllocHGlobal(24);
        try {
            if (!GetFileInformationByHandleEx(handle,9,buffer,8)) { throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error()); }
            int attributes=Marshal.ReadInt32(buffer);
            if ((attributes&0x400)!=0 || ((attributes&0x10)!=0)!=directory) { throw new InvalidOperationException("Recovery identity has unexpected file type or reparse point"); }
            if (!directory) {
                if (!GetFileInformationByHandleEx(handle,1,buffer,24)) { throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error()); }
                if (Marshal.ReadInt32(buffer,16)!=1) { throw new InvalidOperationException("Recovery image has multiple hardlinks"); }
            }
        } finally { Marshal.FreeHGlobal(buffer); }
    }
    /** Captures the DACL before the supervisor is allowed to mutate the worker. */
    public FixtureRecoveryOwner(string image) {
        try {
            Stack<string> ancestors=new Stack<string>();
            for (DirectoryInfo directory=new DirectoryInfo(Path.GetDirectoryName(image)); directory!=null; directory=directory.Parent) { ancestors.Push(directory.FullName); }
            while (ancestors.Count!=0) {
                SafeFileHandle directory=CreateFile(ancestors.Pop(),0x81,1,IntPtr.Zero,3,0x02200000,IntPtr.Zero);
                Directories.Add(directory);
                if (directory.IsInvalid) { throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error()); }
                RequireOrdinary(directory,true);
            }
            Image=CreateFile(image,0x00060081,1,IntPtr.Zero,3,0x00200000,IntPtr.Zero);
            if (Image.IsInvalid) { throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error()); }
            RequireOrdinary(Image,false);
            uint result=GetSecurityInfo(Image,1,4,IntPtr.Zero,IntPtr.Zero,out Dacl,IntPtr.Zero,out Original);
            if (result!=0) { throw new System.ComponentModel.Win32Exception((int)result); }
            ushort control; uint revision;
            if (Dacl==IntPtr.Zero || !GetSecurityDescriptorControl(Original,out control,out revision)) { throw new InvalidOperationException("Missing original fixture DACL"); }
            Protection=(control&0x1000)!=0?0x80000000U:0x20000000U;
        } catch { Dispose(); throw; }
    }
    /** Restores the image after an exited supervisor; later extended with exact journal-owned profile cleanup. */
    public void Recover(string journal) {
        if (Original==IntPtr.Zero) { throw new ObjectDisposedException("FixtureRecoveryOwner"); }
        string[] records=File.Exists(journal)?File.ReadAllLines(journal):new string[0];
        HashSet<string> profiles=new HashSet<string>(StringComparer.Ordinal);
        foreach (string record in records) {
            if (Regex.IsMatch(record,@"\AP HelenHookProof\.[0-9a-f]{32}\z")) {
                if (!profiles.Add(record.Substring(2))) { throw new InvalidOperationException("Duplicate profile ownership record"); }
            } else if (!Regex.IsMatch(record,@"\AW [1-9][0-9]{0,9} [1-9][0-9]{0,18}\z")) {
                throw new InvalidOperationException("Invalid fixture ownership journal; recovery refuses untrusted targets");
            }
        }
        foreach (string record in records) {
            if (!record.StartsWith("W ",StringComparison.Ordinal)) { continue; }
            string[] fields=record.Split(' ');
            int id=int.Parse(fields[1],CultureInfo.InvariantCulture);
            long created=long.Parse(fields[2],CultureInfo.InvariantCulture);
            Process worker;
            try { worker=Process.GetProcessById(id); }
            catch (ArgumentException) { continue; }
            using (worker) {
                try {
                    if (worker.StartTime.ToUniversalTime().ToFileTimeUtc()!=created) { continue; }
                    if (!worker.WaitForExit(5000)) { throw new InvalidOperationException("Owned worker remains alive after supervisor exit"); }
                } catch (InvalidOperationException) { if (!worker.HasExited) { throw; } }
            }
        }
        uint result=SetSecurityInfo(Image,1,4|Protection,IntPtr.Zero,IntPtr.Zero,Dacl,IntPtr.Zero);
        if (result!=0) { throw new System.ComponentModel.Win32Exception((int)result); }
        foreach (string profile in profiles) {
            int deleted=DeleteAppContainerProfile(profile);
            if (deleted!=0 && deleted!=unchecked((int)0x80070002)) { throw new System.ComponentModel.Win32Exception(deleted,"Recover exact fixture profile"); }
        }
    }
    /** Releases retained identities; callers must invoke checked recovery before disposal. */
    public void Dispose() {
        if (Original!=IntPtr.Zero) { LocalFree(Original); Original=IntPtr.Zero; }
        if (Image!=null) { Image.Dispose(); }
        for (int index=Directories.Count-1;index>=0;--index) { Directories[index].Dispose(); }
        Directories.Clear();
    }
}
