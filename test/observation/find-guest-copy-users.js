// Windows Script Host supplies the WMI process fields used by guest-copy cleanup.
var args = WScript.Arguments;
if (args.length !== 3) WScript.Quit(2);
var prefix = args.Item(0).toLowerCase() + "\\";
var processes = new Enumerator(GetObject("winmgmts:root\\cimv2").ExecQuery(
    "SELECT ProcessId, ParentProcessId, ExecutablePath, CommandLine FROM Win32_Process"));
for (; !processes.atEnd(); processes.moveNext()) {
    var row = processes.item();
    if (row.ProcessId == Number(args.Item(1)) || row.ProcessId == Number(args.Item(2))) continue;
    var image = String(row.ExecutablePath || "");
    var command = String(row.CommandLine || "");
    if (image.toLowerCase().indexOf(prefix) === 0 || command.toLowerCase().indexOf(prefix) >= 0) {
        WScript.Echo("PID=" + row.ProcessId + " parent=" + row.ParentProcessId + " image=" + image);
    }
}
