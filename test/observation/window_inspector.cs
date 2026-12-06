using System;
using System.Text;
using System.Runtime.InteropServices;
public static class WindowInspector {
 public static int Main(string[] args) {
    int actions;
    if(args.Length<3 || !int.TryParse(args[1],out actions) || actions<0 || actions>15 ||
       ((actions&9)==9)) return 64;
    string desktop=args[0]=="-" ? "" : args[0];
    if(actions!=0 && (!desktop.StartsWith("NTVDMConsoleTest-",StringComparison.Ordinal) ||
       !System.Text.RegularExpressions.Regex.IsMatch(desktop,@"^NTVDMConsoleTest-[1-9][0-9]*$"))) return 64;
    var ids=new int[args.Length-2];
    for(int i=0;i<ids.Length;i++) if(!int.TryParse(args[i+2],out ids[i]) || ids[i]<=0) return 64;
    try {
        string report=Read(ids,desktop,(actions&1)!=0,(actions&2)!=0,(actions&4)!=0,(actions&8)!=0);
        // Keep Unicode and line breaks intact across the legacy command host.
        Console.WriteLine(Convert.ToBase64String(Encoding.UTF8.GetBytes(report)));
        return 0;
    } catch(System.ComponentModel.Win32Exception failure) {
        Console.Error.WriteLine("desktop-error="+failure.NativeErrorCode);
        return failure.NativeErrorCode==0 ? 1 : failure.NativeErrorCode;
    }
 }
 public delegate bool Visit(IntPtr w,IntPtr p);
 [DllImport("user32.dll")] static extern bool EnumWindows(Visit v,IntPtr p);
 [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr w,Visit v,IntPtr p);
 [DllImport("user32.dll",CharSet=CharSet.Unicode,SetLastError=true)] static extern IntPtr OpenDesktop(string n,uint f,bool inherit,uint access);
 [DllImport("user32.dll")] static extern bool EnumDesktopWindows(IntPtr d,Visit v,IntPtr p);
 [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr d);
 [DllImport("user32.dll")] static extern int GetDlgCtrlID(IntPtr w);
 [DllImport("user32.dll")] static extern IntPtr GetDlgItem(IntPtr w,int id);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr SendMessageTimeout(IntPtr w,uint msg,IntPtr wp,IntPtr lp,uint flags,uint timeout,out IntPtr result);
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w,out uint p);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr w,StringBuilder s,int n);
 [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w);
 [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr w);
 [DllImport("user32.dll")] static extern bool IsWindow(IntPtr w);
 static string Text(IntPtr w){var s=new StringBuilder(2048);GetWindowText(w,s,s.Capacity);return s.ToString();}
 public static string Read(int[] ids,string desktop,bool ignoreSerial,bool ignoreDisk,bool ignoreIllegalOpcode){return Read(ids,desktop,ignoreSerial,ignoreDisk,ignoreIllegalOpcode,false);}
 public static string Read(int[] ids,string desktop,bool ignoreSerial,bool ignoreDisk,bool ignoreIllegalOpcode,bool closeSerial){var result=new StringBuilder();
  Visit visit=(w,p)=>{uint pid;GetWindowThreadProcessId(w,out pid);if(Array.IndexOf(ids,(int)pid)<0)return true;
   result.AppendLine("PID="+pid+" visible="+IsWindowVisible(w)+" title="+Text(w));
   bool serial=false,disk=false,illegalOpcode=false;
   Visit child=(c,x)=>{string text=Text(c);result.AppendLine("  id="+GetDlgCtrlID(c)+" "+text);
    for(int port=1;port<=4;port++)if(text.Contains("The system cannot open COM"+port+" port requested by the application."))serial=true;
    if(text.Contains("An application has attempted to directly access the hard disk, which cannot be supported. This may cause the application to function incorrectly."))disk=true;
    if(text.Contains("The NTVDM CPU has encountered an illegal instruction."))illegalOpcode=true;
    return true;};EnumChildWindows(w,child,IntPtr.Zero);
   if(closeSerial && serial && desktop.StartsWith("NTVDMConsoleTest-")){IntPtr button=GetDlgItem(w,100),reply; if(button!=IntPtr.Zero && Text(button)=="&Terminate" && IsWindowVisible(button) && IsWindowEnabled(button)) result.AppendLine("serial-close="+(SendMessageTimeout(button,0xF5,IntPtr.Zero,IntPtr.Zero,2,2000,out reply)!=IntPtr.Zero));}
   if((ignoreSerial && serial) || (ignoreDisk && disk) || (ignoreIllegalOpcode && illegalOpcode)){IntPtr button=GetDlgItem(w,102),reply;
    if(button!=IntPtr.Zero && Text(button)=="&Ignore"){string action=serial ? "serial-ignore=" : (disk ? "denied-disk-ignore=" : "illegal-opcode-ignore=");
     bool visible=IsWindowVisible(button),enabled=IsWindowEnabled(button);
     bool sent=SendMessageTimeout(button,0xF5,IntPtr.Zero,IntPtr.Zero,2,1000,out reply)!=IntPtr.Zero;
     result.AppendLine(action+sent);
     result.AppendLine("ignore-diagnostic button-visible="+visible+" button-enabled="+enabled+" dialog-exists="+IsWindow(w)+" dialog-visible="+IsWindowVisible(w));}}
   return true;};
  if(String.IsNullOrEmpty(desktop))EnumWindows(visit,IntPtr.Zero);
  else {IntPtr d=OpenDesktop(desktop,0,false,0x41);if(d==IntPtr.Zero)throw new System.ComponentModel.Win32Exception();
   try{EnumDesktopWindows(d,visit,IntPtr.Zero);}finally{CloseDesktop(d);}}
  return result.ToString();}
}
