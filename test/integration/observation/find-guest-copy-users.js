// Windows Script Host supplies the WMI process fields used by guest-copy cleanup.
var args = WScript.Arguments;
var commandSearch = args.length === 1 && args.Item(0) === "--command-contains";
if (!commandSearch && args.length !== 3 && args.length !== 2) WScript.Quit(2);
var commandMarker = commandSearch ? new ActiveXObject("WScript.Shell").Environment("PROCESS").Item("NTVDM_TEST_COMMAND_MARKER").toLowerCase() : "";
if (commandSearch && !commandMarker) WScript.Quit(2);
var descendants = !commandSearch && /^[1-9][0-9]*$/.test(args.Item(0)) && args.Item(1) === "--descendants";
var includeCommand = commandSearch || (args.length === 3 && args.Item(2) === "--command-line");
var imageMode = !commandSearch && (args.length === 2 || includeCommand);
var prefix = args.Item(0).toLowerCase() + "\\";
// Restrict cross-process marshaling for literal guest paths only. Keep the
// exact checks below, and use full enumeration for WQL pattern characters.
var query = "SELECT ProcessId, ParentProcessId, ExecutablePath, CommandLine FROM Win32_Process";
if (!descendants && !imageMode && !commandSearch && /^[a-z]:[a-z0-9.\\-]+$/.test(prefix)) {
    var literal = prefix.split("\\").join("\\\\");
    query += " WHERE ExecutablePath LIKE '" + literal + "%' OR CommandLine LIKE '%" + literal + "%'";
}
var processes = new Enumerator(GetObject("winmgmts:root\\cimv2").ExecQuery(query));
if (descendants) {
    var root = Number(args.Item(0));
    var commandImage = args.length === 3 ? args.Item(2).toLowerCase() : "";
    var children = {};
    for (; !processes.atEnd(); processes.moveNext()) {
        var child = processes.item();
        var parent = child.ParentProcessId;
        if (!children[parent]) children[parent] = [];
        var childImage = String(child.ExecutablePath || "");
        children[parent].push({pid: child.ProcessId, image: childImage,
            command: commandImage && childImage.toLowerCase() === commandImage ? String(child.CommandLine || "") : ""});
    }
    var seen = {};
    seen[root] = true;
    var pending = [root];
    for (var i = 0; i < pending.length; i++) {
        var parent = pending[i];
        var rows = children[parent] || [];
        for (var j = 0; j < rows.length; j++) {
            var row = rows[j];
            if (seen[row.pid]) continue;
            seen[row.pid] = true;
            pending.push(row.pid);
            WScript.Echo("PID=" + row.pid + " parent=" + parent + " image=" + row.image +
                (row.command ? "\t" + encodeURIComponent(row.command) : ""));
        }
    }
    WScript.Quit(0);
}
for (; !processes.atEnd(); processes.moveNext()) {
    var row = processes.item();
    if (!imageMode && !commandSearch &&
        (row.ProcessId == Number(args.Item(1)) || row.ProcessId == Number(args.Item(2)))) continue;
    var image = String(row.ExecutablePath || "");
    var command = String(row.CommandLine || "");
    var found = commandSearch ? command.toLowerCase().indexOf(commandMarker) >= 0 : imageMode ? image.toLowerCase() === args.Item(0).toLowerCase() &&
        command.toLowerCase().indexOf(args.Item(1).toLowerCase()) >= 0 :
        image.toLowerCase().indexOf(prefix) === 0 || command.toLowerCase().indexOf(prefix) >= 0;
    if (found) {
        WScript.Echo("PID=" + row.ProcessId + " parent=" + row.ParentProcessId + " image=" + image +
            (includeCommand ? "\t" + encodeURIComponent(command) : ""));
    }
}
