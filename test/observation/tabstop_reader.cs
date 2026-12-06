using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Text;
using System.Runtime.InteropServices;

public static class TabstopReader
{
    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool ReadProcessMemory(IntPtr process, IntPtr address, byte[] bytes,
        UIntPtr count, out UIntPtr read);

    [StructLayout(LayoutKind.Sequential)]
    private struct ModuleInfo
    {
        internal IntPtr Address;
        internal uint Size;
        internal IntPtr Entry;
    }

    [DllImport("psapi.dll", SetLastError = true)]
    private static extern bool EnumProcessModulesEx(IntPtr process, [Out] IntPtr[] modules,
        uint capacity, out uint bytes, uint filter);

    [DllImport("psapi.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern uint GetModuleFileNameEx(IntPtr process, IntPtr module, StringBuilder path, int capacity);

    [DllImport("psapi.dll", SetLastError = true)]
    private static extern bool GetModuleInformation(IntPtr process, IntPtr module, out ModuleInfo info, uint bytes);

    public static int Main(string[] args)
    {
        int pid, rva;
        if (args.Length != 3 || !int.TryParse(args[0], out pid) || pid <= 0 ||
            !int.TryParse(args[2], NumberStyles.HexNumber, CultureInfo.InvariantCulture, out rva) || rva <= 0)
            return 2;
        string worker = Path.GetFullPath(args[1]);
        if (!String.Equals(Path.GetFileName(worker), "ntvdm.exe", StringComparison.OrdinalIgnoreCase))
            return 2;
        string expected = Path.Combine(Path.GetDirectoryName(worker), "WOW32.DLL");
        using (Process process = Process.GetProcessById(pid))
        {
            IntPtr handle = process.Handle;
            if (process.HasExited ||
                !String.Equals(process.MainModule.FileName, worker, StringComparison.OrdinalIgnoreCase))
            {
                Console.Error.WriteLine("Worker image mismatch for process {0}", pid);
                return 3;
            }
            IntPtr[] modules = new IntPtr[256];
            uint capacity = (uint)(modules.Length * IntPtr.Size), needed;
            const uint ListModules32Bit = 1;
            if (!EnumProcessModulesEx(handle, modules, capacity, out needed, ListModules32Bit) || needed > capacity)
                return 3;
            ModuleInfo provider = new ModuleInfo();
            StringBuilder image = new StringBuilder(32768);
            for (int index = 0; index < needed / IntPtr.Size; ++index)
            {
                IntPtr module = modules[index];
                uint length = GetModuleFileNameEx(handle, module, image, image.Capacity);
                if (length == 0 || length >= image.Capacity)
                    return 3;
                string file = image.ToString();
                if (!String.Equals(Path.GetFileName(file), "WOW32.DLL", StringComparison.OrdinalIgnoreCase))
                    continue;
                if (provider.Address != IntPtr.Zero || !String.Equals(file, expected, StringComparison.OrdinalIgnoreCase) ||
                    !GetModuleInformation(handle, module, out provider, (uint)Marshal.SizeOf(typeof(ModuleInfo))))
                {
                    Console.Error.WriteLine("WOW32 module identity mismatch: {0}", file);
                    return 3;
                }
            }
            if (provider.Address == IntPtr.Zero || provider.Size < 4 || (uint)rva > provider.Size - 4)
            {
                Console.Error.WriteLine("WOW32 module absent or RVA outside the mapped image: RVA={0:X}, size={1:X}", rva, provider.Size);
                return 3;
            }
            byte[] bytes = new byte[4];
            UIntPtr read;
            if (!ReadProcessMemory(handle, IntPtr.Add(provider.Address, rva), bytes, (UIntPtr)4, out read) ||
                read.ToUInt64() != 4)
                return 4;
            Console.WriteLine("pid={0} base={1:X} value={2:X8}", pid, provider.Address.ToInt64(), BitConverter.ToUInt32(bytes, 0));
            return 0;
        }
    }
}
