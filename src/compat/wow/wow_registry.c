#include "../xp-abi/nt.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "compat/include/mvdm_shadow_registry.h"
#include "compat/include/system_root.h"
#undef RegCloseKey

typedef struct compat_wow_value {
    struct compat_wow_value *next;
    PSTR name;
    PBYTE data;
    DWORD type, data_size;
    enum { COMPAT_WOW_RAW, COMPAT_WOW_QUOTED, COMPAT_WOW_REMOVED } encoding;
} compat_wow_value;
typedef struct compat_wow_view {
    struct compat_wow_view *next;
    HKEY root, handle;
    PSTR path;
    compat_wow_value *values;
    BOOL hidden;
} compat_wow_view;
typedef struct { compat_wow_view *keys; PSTR contents; DWORD base_size; } compat_wow_shadow_image;
static compat_wow_shadow_image compat_wow_image;
static compat_wow_view *compat_wow_open_keys;
static SRWLOCK compat_wow_views = SRWLOCK_INIT;
static ULONG_PTR compat_wow_next_id = 65536;
static const char compat_wow_shadow_overlay_header[] = ";NTVDM64-OVERLAY-V1\r\n";
static const char compat_wow_hkcr[] = "HKEY_CLASSES_ROOT\\", compat_wow_hklm[] = "HKEY_LOCAL_MACHINE\\";
static const char compat_wow_serial_path[] = "HARDWARE\\DEVICEMAP\\SERIALCOMM";
static const WCHAR compat_wow_file_name[] = L"system32\\NTVDM.REG";

static void compat_wow_empty(compat_wow_value *v) {
    while (v) {
        compat_wow_value *item = v;
        v = v->next;
        free(item);
    }
}
static void compat_wow_dispose(compat_wow_view *list) {
    while (list) {
        compat_wow_view *item = list;
        list = item->next;
        compat_wow_empty(item->values);
        free(item->path);
        free(item);
    }
}
static void compat_wow_unload(compat_wow_shadow_image old) {
    compat_wow_dispose(old.keys);
    free(old.contents);
}
void compat_wow_shadow_registry_shutdown(void) {
    compat_wow_dispose(compat_wow_open_keys);
    compat_wow_open_keys = NULL;
    compat_wow_unload(compat_wow_image);
    compat_wow_image = (compat_wow_shadow_image){0};
}
static compat_wow_value **compat_wow_named(compat_wow_value **link, PCSTR field) {
    for (; *link; link = &(*link)->next)
        if (!_stricmp(field, (*link)->name)) break;
    return link;
}
static void compat_wow_install(compat_wow_value **link, compat_wow_value *value) {
    compat_wow_value *old = *link, *tail = old ? old->next : NULL;
    if (value) value->next = tail;
    *link = value ? value : tail;
    free(old);
}
static LONG compat_wow_assign(compat_wow_value **list, PCSTR field, DWORD type, const void *src, DWORD bytes, int encoding) {
    compat_wow_value **link = compat_wow_named(list, field);
    compat_wow_value *v = NULL;
    if (src) {
        size_t chars = strlen(field) + 1;
        if ((ULONGLONG)chars + bytes + sizeof *v > SIZE_MAX) return ERROR_ARITHMETIC_OVERFLOW;
        v = malloc(sizeof *v + chars + bytes);
        if (!v) return ERROR_NOT_ENOUGH_MEMORY;
        v->name = (PSTR)(v + 1);
        v->data = (PBYTE)(v->name + chars);
        v->encoding = encoding;
        v->type = type;
        v->data_size = bytes;
        memcpy(v->name, field, chars);
        memcpy(v->data, src, bytes);
    }
    compat_wow_install(link, v);
    return 0;
}
static compat_wow_view *compat_wow_section(PCSTR path, BOOL add) {
    compat_wow_view **link = &compat_wow_image.keys;
    for (; *link; link = &(*link)->next)
        if (!_stricmp(path, (*link)->path)) return *link;
    if (!add) return NULL;
    compat_wow_view *v = calloc(1, sizeof *v);
    if (v && !(v->path = _strdup(path))) { free(v); return NULL; }
    return *link = v;
}
static int compat_wow_unhex(PSTR s, BOOL binary) {
    size_t n = strlen(s);
    if ((n & 1) || strspn(s, "0123456789ABCDEFabcdef") != n) return -1;
    for (size_t i = 0; i < n; i += 2) {
        char pair[3] = {s[i], s[i+1]};
        s[i/2] = (char)strtoul(pair, NULL, 16);
        if (!binary && !s[i/2]) return -1;
    }
    s[n/2] = 0;
    return (int)(n/2);
}
static LONG compat_wow_decode_line(PSTR line) {
    if (strncmp(line, ";K:", 3) && strncmp(line, ";V:", 3)) return ERROR_BAD_FORMAT;
    if ((line[3] != '1' && line[3] != '0') || line[4] != ':') return ERROR_BAD_FORMAT;
    BOOL remove = line[3] == '1';
    PSTR path = line + 5, field = NULL, bytes = NULL;
    DWORD type = 0;
    int size = 0;
    if (line[1] == 'V') {
        if (strspn(path, "0123456789ABCDEFabcdef") != 8 || path[8] != ':') return ERROR_BAD_FORMAT;
        type = strtoul(path, NULL, 16);
        path += 9;
        field = strchr(path, ':');
        if (!field || !(bytes = strchr(field+1, ':'))) return ERROR_BAD_FORMAT;
        *field++ = 0;
        *bytes++ = 0;
        if (compat_wow_unhex(field, FALSE) < 0 || (size = compat_wow_unhex(bytes, TRUE)) < 0) return ERROR_BAD_FORMAT;
    }
    if (compat_wow_unhex(path, FALSE) < 0 || _strnicmp(compat_wow_hkcr, path, sizeof compat_wow_hkcr-1)) return ERROR_BAD_FORMAT;
    compat_wow_view *v = compat_wow_section(path + sizeof compat_wow_hkcr-1, TRUE);
    if (!v) return ERROR_NOT_ENOUGH_MEMORY;
    if (field) return compat_wow_assign(&v->values, field, type, bytes, size, remove ? COMPAT_WOW_REMOVED : COMPAT_WOW_RAW);
    v->hidden = remove;
    return 0;
}
static LONG compat_wow_reload(void) {
    WCHAR path[MAX_PATH];
    LONG e = compat_guest_fs_product_path_w(compat_wow_file_name, path, MAX_PATH);
    if (e) return e;
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_DELETE|FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        e = GetLastError();
        return e == ERROR_FILE_NOT_FOUND ? 0 : e;
    }
    LARGE_INTEGER size;
    DWORD n = 0;
    if (!GetFileSizeEx(f, &size)) e = GetLastError();
    else if (size.QuadPart > 65535) e = ERROR_FILE_TOO_LARGE;
    else if (!(compat_wow_image.contents = malloc(size.LowPart + 1))) e = ERROR_NOT_ENOUGH_MEMORY;
    else if (!ReadFile(f, compat_wow_image.contents, size.LowPart, &n, NULL)) e = GetLastError();
    else if (n != size.LowPart || memchr(compat_wow_image.contents, 0, n)) e = ERROR_BAD_FORMAT;
    CloseHandle(f);
    if (e) return e;
    compat_wow_image.contents[n] = 0;
    compat_wow_image.base_size = n;
    PSTR marker = strstr(compat_wow_image.contents, compat_wow_shadow_overlay_header), state;
    if (marker && (marker == compat_wow_image.contents || marker[-1] == '\n')) {
        compat_wow_image.base_size = (DWORD)(marker - compat_wow_image.contents);
        PSTR tail = marker + sizeof compat_wow_shadow_overlay_header - 1;
        for (PSTR s = strtok_s(tail, "\n\r", &state); s; s = strtok_s(NULL, "\n\r", &state))
            if ((e = compat_wow_decode_line(s))) break;
    }
    return e;
}
static LONG compat_wow_host_values(compat_wow_view *v) {
    HKEY native;
    LONG e = RegOpenKeyExA(v->root, v->path, 0, KEY_QUERY_VALUE, &native);
    if (e) return e;
    DWORD chars, capacity;
    e = RegQueryInfoKeyA(native,NULL,NULL,NULL,NULL,NULL,NULL,NULL,&chars,&capacity,NULL,NULL);
    if (!e) {
        PSTR field = malloc(chars+1);
        PBYTE data = malloc(capacity+1);
        if (!field || !data) e = ERROR_NOT_ENOUGH_MEMORY;
        for (DWORD i = 0; !e; ++i) {
            DWORD len = chars+1, bytes = capacity, type;
            e = RegEnumValueA(native,i,field,&len,NULL,&type,data,&bytes);
            if (e == ERROR_NO_MORE_ITEMS) { e = 0; break; }
            if (!e) e = compat_wow_assign(&v->values, field, type, data, bytes, COMPAT_WOW_RAW);
        }
        free(field);
        free(data);
    }
    RegCloseKey(native);
    return e;
}
static LONG compat_wow_parse_value(compat_wow_value **out, PSTR text) {
    PSTR field = "", p, end;
    if (!strncmp(text, "@=", 2)) p = text+2;
    else {
        if (*text != '"' || !(end = strstr(text+1, "\"="))) return ERROR_INVALID_DATA;
        field = text+1;
        *end = 0;
        p = end+2;
    }
    if (!strcmp(p,"-")) return compat_wow_assign(out,field,0,NULL,0,COMPAT_WOW_RAW);
    if (*p == '"') {
        PSTR start = p, w = p;
        for (++p; *p && *p != '"'; ++p) {
            if (*p == '\\' && p[1]) ++p;
            *w++ = *p;
        }
        if (!*p) return ERROR_INVALID_DATA;
        *w = 0;
        return compat_wow_assign(out,field,REG_SZ,start,(DWORD)(w-start+1),COMPAT_WOW_QUOTED);
    }
    if (!_strnicmp(p,"dword:",6)) {
        DWORD number = strtoul(p+6,&end,16);
        if (*end || end == p+6) return ERROR_INVALID_DATA;
        return compat_wow_assign(out,field,REG_DWORD,&number,sizeof number,COMPAT_WOW_RAW);
    }
    DWORD type = REG_BINARY;
    if (!_strnicmp(p,"hex:",4)) p += 4;
    else {
        if (_strnicmp(p,"hex(",4)) return ERROR_INVALID_DATA;
        type = strtoul(p+4,&end,16);
        if (end == p+4 || strncmp(end,"):",2)) return ERROR_INVALID_DATA;
        p = end+2;
    }
    PBYTE data = (PBYTE)p;
    DWORD count = 0;
    while (*p) {
        DWORD number = strtoul(p,&end,16);
        if (number > 255 || p == end || (*end && *end != ',')) return ERROR_INVALID_DATA;
        data[count++] = (BYTE)number;
        p = end + (*end != 0);
    }
    return compat_wow_assign(out,field,type,data,count,COMPAT_WOW_RAW);
}
static LONG compat_wow_include_child(compat_wow_view *v, compat_wow_value **names, PCSTR path, BOOL hidden, LONG *status) {
    size_t n = strlen(v->path);
    if (n && (_strnicmp(path,v->path,n) || path[n] != '\\')) return 0;
    if (!hidden || compat_wow_section(path,FALSE)) *status = 0;
    PCSTR child = path + n + (n != 0);
    if (!names || !*child) return 0;
    PCSTR slash = strchr(child,'\\');
    if (!slash) return compat_wow_assign(names,child,0,hidden ? NULL : "",0,COMPAT_WOW_RAW);
    size_t len = slash-path;
    PSTR prefix = malloc(len+1);
    if (!prefix) return ERROR_NOT_ENOUGH_MEMORY;
    memcpy(prefix,path,len);
    prefix[len] = 0;
    compat_wow_view *parent = compat_wow_section(prefix,FALSE);
    LONG e = parent && parent->hidden ? 0 : compat_wow_assign(names,prefix+(child-path),0,"",0,COMPAT_WOW_RAW);
    free(prefix);
    return e;
}
/* Collect immediate children without materializing unrelated host values. */
static LONG compat_wow_project(compat_wow_view *v, compat_wow_value **names, BOOL list_only) {
    LONG status = list_only ? 0 : compat_wow_host_values(v);
    if (!compat_wow_image.contents || (status && status != ERROR_FILE_NOT_FOUND && status != ERROR_PATH_NOT_FOUND))
        return status;
    PCSTR prefix = v->root == HKEY_CLASSES_ROOT ? compat_wow_hkcr : compat_wow_hklm;
    PSTR text = malloc(compat_wow_image.base_size+1), ctx;
    if (!text) return ERROR_NOT_ENOUGH_MEMORY;
    PSTR w = text;
    for (PSTR r = compat_wow_image.contents; r < compat_wow_image.contents+compat_wow_image.base_size;) {
        if (*r == '\\' && (r[1] == '\n' || r[1] == '\r')) r += 1 + strspn(r+1,"\r\n \t");
        else *w++ = *r++;
    }
    *w = 0;
    BOOL selected = FALSE;
    LONG e = 0;
    for (PSTR s = strtok_s(text,"\r\n",&ctx); s && !e; s = strtok_s(NULL,"\r\n",&ctx)) {
        if (*s != '[') {
            if (selected && (*s == '"' || *s == '@')) e = compat_wow_parse_value(&v->values,s);
            continue;
        }
        selected = FALSE;
        BOOL hidden = s[1] == '-';
        PSTR end = strrchr(s,']');
        if (!end) continue;
        *end = 0;
        s += 1+hidden;
        if (_strnicmp(s,prefix,strlen(prefix))) continue;
        s += strlen(prefix);
        if (!_stricmp(s,v->path)) {
            selected = !hidden && !list_only;
            if (hidden) { compat_wow_empty(v->values); v->values = NULL; }
            status = hidden ? ERROR_FILE_NOT_FOUND : 0;
        } else if (v->root == HKEY_CLASSES_ROOT) e = compat_wow_include_child(v,names,s,hidden,&status);
    }
    free(text);
    if (e || v->root != HKEY_CLASSES_ROOT) return e ? e : status;
    compat_wow_view *match = NULL;
    for (compat_wow_view *k = compat_wow_image.keys; k; k = k->next) {
        if (!_stricmp(k->path,v->path)) match = k;
        else if ((e = compat_wow_include_child(v,names,k->path,k->hidden,&status))) return e;
    }
    if (list_only) return 0;
    if (!match) return status;
    if (match->hidden) return ERROR_FILE_NOT_FOUND;
    for (compat_wow_value *p = match->values; p && !e; p = p->next)
        e = compat_wow_assign(&v->values,p->name,p->type,p->encoding == COMPAT_WOW_REMOVED ? NULL : p->data,p->data_size,COMPAT_WOW_RAW);
    return e;
}
static LONG compat_wow_populate(compat_wow_view *v) {
    static PCSTR const machine[] = {
        "Software\\Microsoft\\Windows NT\\CurrentVersion\\WOW\\Compatibility",
        "Software\\Microsoft\\Windows\\CurrentVersion\\Setup",
        "SYSTEM\\CurrentControlSet\\Control\\WOW",
        "SYSTEM\\CurrentControlSet\\Control\\WOW\\CpuEnv",
        "SYSTEM\\CurrentControlSet\\Control\\Keyboard Layout\\DosKeybCodes",
        "SYSTEM\\CurrentControlSet\\Control\\Keyboard Layout\\DosKeybIDs",
        "SYSTEM\\CurrentControlSet\\Control\\VirtualDeviceDrivers"
    };
    static const char fax[] = "Software\\Microsoft\\Windows NT\\CurrentVersion\\WOW\\WowFax";
    if (v->root == HKEY_CLASSES_ROOT || (!_strnicmp(v->path,fax,sizeof fax-1) &&
        (!v->path[sizeof fax-1] || v->path[sizeof fax-1] == '\\'))) return compat_wow_project(v,NULL,FALSE);
    for (size_t i = 0; i < ARRAYSIZE(machine); ++i)
        if (!_stricmp(machine[i],v->path)) return compat_wow_project(v,NULL,FALSE);
    if (!_stricmp(v->path,compat_wow_serial_path)) {
        char link[1024], port[] = "COM0";
        while (++port[3] <= '9') {
            if (!QueryDosDeviceA(port,link,sizeof link)) continue;
            LONG e = compat_wow_assign(&v->values,port,REG_SZ,port,sizeof port,COMPAT_WOW_RAW);
            if (e) return e;
        }
    }
    return v->values ? 0 : ERROR_FILE_NOT_FOUND;
}
static compat_wow_view **compat_wow_lookup(HKEY id) {
    compat_wow_view **link = &compat_wow_open_keys;
    for (; *link && (*link)->handle != id; link = &(*link)->next) {}
    return link;
}
static LONG compat_wow_qualify(compat_wow_view *v, HKEY root, PCSTR sub) {
    compat_wow_view *parent = *compat_wow_lookup(root);
    PCSTR base = parent ? parent->path : "";
    v->root = parent ? parent->root : root;
    if (v->root != HKEY_CLASSES_ROOT && v->root != HKEY_LOCAL_MACHINE) return ERROR_INVALID_HANDLE;
    if (!sub || strpbrk(sub,"\r\n[]")) return ERROR_INVALID_PARAMETER;
    size_t capacity = strlen(base)+strlen(sub)+2;
    v->path = malloc(capacity);
    if (!v->path) return ERROR_NOT_ENOUGH_MEMORY;
    sprintf_s(v->path,capacity,"%s%s%s",base,*base && *sub ? "\\" : "",sub);
    return 0;
}
LONG WINAPI RegOpenKeyEx(HKEY h, PCSTR path, DWORD flags, REGSAM rights, PHKEY out) {
    if (flags || !out) return ERROR_INVALID_PARAMETER;
    *out = NULL;
    if (rights & ~KEY_READ) return ERROR_ACCESS_DENIED;
    compat_wow_view *v = calloc(1,sizeof *v);
    if (!v) return ERROR_NOT_ENOUGH_MEMORY;
    AcquireSRWLockExclusive(&compat_wow_views);
    LONG e = compat_wow_qualify(v,h,path);
    if (!e) e = compat_wow_populate(v);
    if (!e && compat_wow_next_id >= 0x80000000u) e = ERROR_NOT_ENOUGH_MEMORY;
    if (!e) {
        v->handle = (HKEY)compat_wow_next_id++;
        v->next = compat_wow_open_keys;
        compat_wow_open_keys = v;
        *out = v->handle;
    } else compat_wow_dispose(v);
    ReleaseSRWLockExclusive(&compat_wow_views);
    return e;
}
LONG WINAPI ntvdm_shadow_reg_open_key(HKEY h, PCSTR sub, PHKEY out) {
    if (h != HKEY_LOCAL_MACHINE || !sub || _stricmp(sub,compat_wow_serial_path)) return RegOpenKeyEx(h,sub,0,KEY_READ,out);
    if (out) *out = NULL;
    return ERROR_FILE_NOT_FOUND;
}
LONG WINAPI ntvdm_shadow_reg_close_key(HKEY id) {
    AcquireSRWLockExclusive(&compat_wow_views);
    compat_wow_view **link = compat_wow_lookup(id), *v = *link;
    if (v) { *link = v->next; v->next = NULL; }
    ReleaseSRWLockExclusive(&compat_wow_views);
    if (!v) return ERROR_INVALID_HANDLE;
    compat_wow_dispose(v);
    return 0;
}
static compat_wow_value *compat_wow_nth(compat_wow_value *p, DWORD i) {
    while (p && i--) p = p->next;
    return p;
}
static LONG compat_wow_transfer(compat_wow_value *v, PDWORD type, PBYTE dst, PDWORD bytes) {
    if (!v) return ERROR_FILE_NOT_FOUND;
    if (!bytes && dst) return ERROR_INVALID_PARAMETER;
    if (type) *type = v->type;
    if (!bytes) return 0;
    BOOL short_buffer = dst && *bytes < v->data_size;
    *bytes = v->data_size;
    if (short_buffer) return ERROR_MORE_DATA;
    if (dst && v->data_size) memcpy(dst,v->data,v->data_size);
    return 0;
}
static LONG compat_wow_label(compat_wow_value *v, PSTR out, PDWORD chars) {
    if (!v) return ERROR_NO_MORE_ITEMS;
    DWORD len = (DWORD)strlen(v->name);
    if (*chars <= len) return ERROR_MORE_DATA;
    memcpy(out,v->name,len+1);
    *chars = len;
    return 0;
}
LONG WINAPI RegQueryValueEx(HKEY id, PCSTR field, PDWORD reserved, PDWORD type, PBYTE dst, PDWORD bytes) {
    if (reserved) return ERROR_INVALID_PARAMETER;
    AcquireSRWLockShared(&compat_wow_views);
    __try {
        compat_wow_view *v = *compat_wow_lookup(id);
        return v ? compat_wow_transfer(*compat_wow_named(&v->values,field ? field : ""),type,dst,bytes) : ERROR_INVALID_HANDLE;
    } __finally { ReleaseSRWLockShared(&compat_wow_views); }
}
LONG WINAPI RegEnumValue(HKEY id, DWORD i, PSTR out, PDWORD chars, PDWORD reserved, PDWORD type, PBYTE dst, PDWORD bytes) {
    if (reserved || !out || !chars) return ERROR_INVALID_PARAMETER;
    AcquireSRWLockShared(&compat_wow_views);
    __try {
        compat_wow_view *v = *compat_wow_lookup(id);
        if (!v) return ERROR_INVALID_HANDLE;
        compat_wow_value *p = compat_wow_nth(v->values,i);
        LONG e = compat_wow_label(p,out,chars);
        return e ? e : compat_wow_transfer(p,type,dst,bytes);
    } __finally { ReleaseSRWLockShared(&compat_wow_views); }
}
LONG WINAPI ntvdm_shadow_reg_enum_key(HKEY id, DWORD i, PSTR out, DWORD chars) {
    compat_wow_view tmp = {0};
    compat_wow_value *names = NULL;
    AcquireSRWLockShared(&compat_wow_views);
    LONG e = compat_wow_qualify(&tmp,id,"");
    if (!e) e = tmp.root == HKEY_CLASSES_ROOT ? compat_wow_project(&tmp,&names,TRUE) : ERROR_NO_MORE_ITEMS;
    ReleaseSRWLockShared(&compat_wow_views);
    if (!e) e = compat_wow_label(compat_wow_nth(names,i),out,&chars);
    compat_wow_empty(names);
    free(tmp.path);
    return e;
}
static void compat_wow_measure(compat_wow_value *v, PDWORD count, PDWORD longest, PDWORD bytes) {
    DWORD n = 0, width = 0, size = 0;
    for (; v; v = v->next) {
        ++n;
        width = max(width,(DWORD)strlen(v->name));
        size = max(size,v->data_size);
    }
    if (count) *count = n;
    if (longest) *longest = width;
    if (bytes) *bytes = size;
}
LONG WINAPI RegQueryInfoKey(HKEY id,PSTR cls,PDWORD len,PDWORD reserved,PDWORD subs,PDWORD sublen,
    PDWORD classlen,PDWORD count,PDWORD width,PDWORD size,PDWORD security,PFILETIME when) {
    if (reserved || (cls && !len)) return ERROR_INVALID_PARAMETER;
    compat_wow_value *names = NULL;
    AcquireSRWLockShared(&compat_wow_views);
    __try {
        compat_wow_view *v = *compat_wow_lookup(id);
        if (!v) return ERROR_INVALID_HANDLE;
        if ((subs || sublen) && v->root == HKEY_CLASSES_ROOT) {
            compat_wow_view tmp = {.root=v->root,.path=v->path};
            LONG e = compat_wow_project(&tmp,&names,TRUE);
            if (e) return e;
        }
        compat_wow_measure(names,subs,sublen,NULL);
        compat_wow_measure(v->values,count,width,size);
        if (cls && *len) *cls = 0;
        if (len) *len = 0;
        if (classlen) *classlen = 0;
        if (security) *security = 0;
        if (when) ZeroMemory(when,sizeof *when);
        return 0;
    } __finally { ReleaseSRWLockShared(&compat_wow_views); compat_wow_empty(names); }
}
static NTSTATUS compat_wow_section_from_nt_name(const UNICODE_STRING *s, PSTR out, DWORD cap) {
    static const WCHAR machine[] = L"\\REGISTRY\\MACHINE\\";
    int prefix = ARRAYSIZE(machine)-1, chars = s->Length/2-prefix;
    if (!s->Buffer || chars <= 0 || s->Length % 2 || s->Length > s->MaximumLength ||
        cap < 2 || _wcsnicmp(machine,s->Buffer,prefix)) return STATUS_OBJECT_NAME_NOT_FOUND;
    PCWSTR sub = s->Buffer+prefix;
    if (wmemchr(sub,0,chars)) return STATUS_INVALID_PARAMETER;
    int used = WideCharToMultiByte(CP_ACP,0,sub,chars,out,cap-1,NULL,NULL);
    if (!used) return STATUS_BUFFER_TOO_SMALL;
    out[used] = 0;
    return STATUS_SUCCESS;
}
NTSTATUS NTAPI compat_wow_shadow_nt_open_key(PHANDLE out, ACCESS_MASK rights, POBJECT_ATTRIBUTES obj) {
    if (!obj || !out || !obj->ObjectName || obj->RootDirectory) return STATUS_INVALID_PARAMETER;
    *out = NULL;
    char path[MAX_PATH-sizeof compat_wow_hklm+1];
    NTSTATUS status = compat_wow_section_from_nt_name(obj->ObjectName,path,sizeof path);
    if (status) return status;
    switch (RegOpenKeyEx(HKEY_LOCAL_MACHINE,path,0,rights,(PHKEY)out)) {
    case 0: return STATUS_SUCCESS;
    case ERROR_ACCESS_DENIED: return STATUS_ACCESS_DENIED;
    case ERROR_NOT_ENOUGH_MEMORY: return STATUS_NO_MEMORY;
    default: return STATUS_OBJECT_NAME_NOT_FOUND;
    }
}
NTSTATUS NTAPI compat_wow_shadow_nt_close(HANDLE h) {
    return ntvdm_shadow_reg_close_key((HKEY)h) == 0 ? STATUS_SUCCESS : STATUS_INVALID_HANDLE;
}
NTSTATUS NTAPI compat_wow_shadow_nt_enumerate_value_key(HANDLE id,ULONG i,ULONG format,PVOID out,ULONG cap,PULONG need) {
    if (format != KeyValueFullInformation) return STATUS_UNSUCCESSFUL;
    if (!need || (!out && cap)) return STATUS_INVALID_PARAMETER;
    AcquireSRWLockShared(&compat_wow_views);
    __try {
        compat_wow_view *v = *compat_wow_lookup((HKEY)id);
        if (!v) return STATUS_INVALID_HANDLE;
        compat_wow_value *p = compat_wow_nth(v->values,i);
        if (!p) return STATUS_NO_MORE_ENTRIES;
        BOOL wide = p->type == REG_MULTI_SZ || p->type == REG_EXPAND_SZ || p->type == REG_SZ;
        int input = p->data_size - (p->encoding == COMPAT_WOW_QUOTED), len = (int)strlen(p->name);
        int n = len ? MultiByteToWideChar(CP_ACP,0,p->name,len,NULL,0) : 0;
        int m = wide && input ? MultiByteToWideChar(CP_ACP,0,(PCSTR)p->data,input,NULL,0) : 0;
        if ((len && !n) || (wide && input && !m)) return STATUS_INVALID_PARAMETER;
        DWORD offset = (FIELD_OFFSET(KEY_VALUE_FULL_INFORMATION,Name) + 2u*n + 3u) & ~3u;
        DWORD bytes = wide ? 2u*m : p->data_size;
        if (bytes > MAXDWORD-offset) return STATUS_INTEGER_OVERFLOW;
        *need = bytes+offset;
        if (cap < *need) return STATUS_BUFFER_TOO_SMALL;
        PKEY_VALUE_FULL_INFORMATION info = out;
        info->TitleIndex = 0;
        info->Type = p->type;
        info->DataOffset = offset;
        info->DataLength = bytes;
        info->NameLength = n*2;
        if (n) MultiByteToWideChar(CP_ACP,0,p->name,len,info->Name,n);
        PBYTE data = (PBYTE)out+offset;
        if (m) MultiByteToWideChar(CP_ACP,0,(PCSTR)p->data,input,(PWSTR)data,m);
        else if (bytes) memcpy(data,p->data,bytes);
        return STATUS_SUCCESS;
    } __finally { ReleaseSRWLockShared(&compat_wow_views); }
}
static PSTR compat_wow_hex_bytes(PSTR p, const void *data, size_t n) {
    static const char digits[] = "0123456789ABCDEF";
    const BYTE *src = data;
    while (n--) {
        *p++ = digits[*src >> 4];
        *p++ = digits[*src++ & 15];
    }
    return p;
}
static BOOL compat_wow_shadow_build_persisted(PSTR *out, PDWORD len) {
    DWORD base = compat_wow_image.base_size;
    BOOL newline = base && compat_wow_image.contents[base-1] != '\n';
    PSTR buf = malloc(65536);
    if (!buf) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return FALSE; }
    if (base + 2*newline + sizeof compat_wow_shadow_overlay_header > 65536) goto overflow;
    if (base) memcpy(buf,compat_wow_image.contents,base);
    PSTR w = buf+base;
    if (newline) { *w++ = '\r'; *w++ = '\n'; }
    memcpy(w,compat_wow_shadow_overlay_header,sizeof compat_wow_shadow_overlay_header-1);
    w += sizeof compat_wow_shadow_overlay_header-1;
    for (compat_wow_view *k = compat_wow_image.keys; k; k = k->next) {
        compat_wow_value *p = NULL;
        size_t n = strlen(k->path);
        do {
            size_t required = 2*(sizeof compat_wow_hkcr-1+n) + (p ? 18+2*(strlen(p->name)+p->data_size) : 7);
            if (required > 65535-(size_t)(w-buf)) goto overflow;
            if (p) w += sprintf_s(w,15,";V:%d:%08lX:",p->encoding == COMPAT_WOW_REMOVED,p->type);
            else w += sprintf_s(w,6,";K:%d:",k->hidden);
            w = compat_wow_hex_bytes(w,compat_wow_hkcr,sizeof compat_wow_hkcr-1);
            w = compat_wow_hex_bytes(w,k->path,n);
            if (p) {
                *w++ = ':';
                w = compat_wow_hex_bytes(w,p->name,strlen(p->name));
                *w++ = ':';
                w = compat_wow_hex_bytes(w,p->data,p->data_size);
            }
            *w++ = '\r';
            *w++ = '\n';
            p = p ? p->next : k->values;
        } while (p);
    }
    *w = 0;
    *out = buf;
    *len = (DWORD)(w-buf);
    return TRUE;
overflow:
    free(buf);
    SetLastError(ERROR_FILE_TOO_LARGE);
    return FALSE;
}
static LONG compat_wow_save(void) {
    WCHAR path[MAX_PATH], folder[MAX_PATH], temp[MAX_PATH];
    LONG e = compat_guest_fs_product_path_w(compat_wow_file_name,path,MAX_PATH);
    if (e) return e;
    wcscpy_s(folder,MAX_PATH,path);
    PWSTR leaf = wcsrchr(folder,'\\');
    if (!leaf) return ERROR_BAD_PATHNAME;
    *leaf = 0;
    PSTR bytes;
    DWORD size, done;
    if (!compat_wow_shadow_build_persisted(&bytes,&size)) return GetLastError();
    if (!GetTempFileNameW(folder,L"reg",0,temp)) e = GetLastError();
    else {
        HANDLE h = CreateFileW(temp,GENERIC_WRITE,0,NULL,TRUNCATE_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
        if (h == INVALID_HANDLE_VALUE) e = GetLastError();
        else {
            if (!WriteFile(h,bytes,size,&done,NULL) || !FlushFileBuffers(h)) e = GetLastError();
            else if (done != size) e = ERROR_WRITE_FAULT;
            if (!CloseHandle(h) && !e) e = GetLastError();
        }
        if (!e && !(compat_wow_image.contents ? ReplaceFileW(path,temp,NULL,0,NULL,NULL)
                                  : MoveFileExW(temp,path,MOVEFILE_WRITE_THROUGH))) e = GetLastError();
        if (e) DeleteFileW(temp);
    }
    if (e) free(bytes);
    else { free(compat_wow_image.contents); compat_wow_image.contents = bytes; }
    return e;
}
typedef struct compat_wow_change {
    struct compat_wow_change *next;
    compat_wow_value **slot, *value;
} compat_wow_change;
static LONG compat_wow_edit(compat_wow_view *target, BOOL remove, PCSTR field, DWORD type, const void *data, DWORD bytes, compat_wow_change **plan) {
    if (target->root != HKEY_CLASSES_ROOT) return ERROR_FILE_NOT_FOUND;
    LONG e = 0;
    if (remove) {
        compat_wow_value *names = NULL;
        e = compat_wow_project(target,&names,FALSE);
        if (!e && names) e = ERROR_ACCESS_DENIED;
        compat_wow_empty(names);
        if (e) return e;
    }
    compat_wow_view *k = compat_wow_section(target->path,TRUE);
    if (!k) return ERROR_NOT_ENOUGH_MEMORY;
    k->hidden = remove;
    if (remove) { compat_wow_empty(k->values); k->values = NULL; }
    if (!field) return 0;
    if (!data) data = "";
    e = compat_wow_assign(&k->values,field,type,data,bytes,COMPAT_WOW_RAW);
    for (compat_wow_view *v = compat_wow_open_keys; v && !e; v = v->next) {
        if (v->root != target->root || _stricmp(target->path,v->path)) continue;
        compat_wow_change *c = calloc(1,sizeof *c);
        if (!c) return ERROR_NOT_ENOUGH_MEMORY;
        c->next = *plan;
        *plan = c;
        c->slot = compat_wow_named(&v->values,field);
        e = compat_wow_assign(&c->value,field,type,data,bytes,COMPAT_WOW_RAW);
    }
    return e;
}
/* Null root means initial load. A writer reloads under the interprocess mutex. */
static LONG compat_wow_transact(HKEY root, PCSTR sub, BOOL remove, PCSTR field, DWORD type, const void *data, DWORD bytes) {
    if (bytes > 65535 || (!data && bytes)) return ERROR_INVALID_PARAMETER;
    HANDLE mutex = CreateMutexW(NULL,FALSE,L"Local\\NTVDM64.Registry.Commit.1");
    if (!mutex) return GetLastError();
    if (WaitForSingleObject(mutex,INFINITE) == WAIT_FAILED) {
        LONG e = GetLastError();
        CloseHandle(mutex);
        return e;
    }
    AcquireSRWLockExclusive(&compat_wow_views);
    compat_wow_view target = {0};
    compat_wow_change *plan = NULL;
    compat_wow_shadow_image prior = compat_wow_image;
    compat_wow_image = (compat_wow_shadow_image){0};
    LONG e = sub ? compat_wow_qualify(&target,root,sub) : 0;
    if (!e) e = compat_wow_reload();
    if (!e && sub) {
        e = compat_wow_edit(&target,remove,field,type,data,bytes,&plan);
        if (!e) e = compat_wow_save();
    }
    while (plan) {
        compat_wow_change *item = plan;
        plan = item->next;
        if (e) free(item->value);
        else compat_wow_install(item->slot,item->value);
        free(item);
    }
    compat_wow_empty(target.values);
    free(target.path);
    compat_wow_unload(e ? compat_wow_image : prior);
    if (e) compat_wow_image = prior;
    ReleaseSRWLockExclusive(&compat_wow_views);
    ReleaseMutex(mutex);
    CloseHandle(mutex);
    return e;
}
BOOL compat_wow_shadow_registry_initialize(void) {
    LONG e = compat_wow_transact(NULL,NULL,FALSE,NULL,0,NULL,0);
    if (e) SetLastError(e);
    return !e;
}
LONG WINAPI ntvdm_shadow_reg_create_key(HKEY h,PCSTR sub,PHKEY out) {
    LONG e = ntvdm_shadow_reg_open_key(h,sub,out);
    if (e == ERROR_FILE_NOT_FOUND) {
        e = compat_wow_transact(h,sub,FALSE,NULL,0,NULL,0);
        if (!e) e = ntvdm_shadow_reg_open_key(h,sub,out);
    }
    return e;
}
LONG WINAPI ntvdm_shadow_reg_delete_key(HKEY h,PCSTR sub) {
    return sub && *sub ? compat_wow_transact(h,sub,TRUE,NULL,0,NULL,0) : ERROR_INVALID_PARAMETER;
}
LONG WINAPI ntvdm_shadow_reg_set_value_ex(HKEY h,PCSTR field,DWORD reserved,DWORD type,const BYTE *src,DWORD bytes) {
    if (reserved) return ERROR_INVALID_PARAMETER;
    return compat_wow_transact(h,"",FALSE,field ? field : "",type,src,bytes);
}
LONG WINAPI ntvdm_shadow_reg_set_value(HKEY h,PCSTR sub,DWORD type,PCSTR src,DWORD bytes) {
    return compat_wow_transact(h,sub ? sub : "",FALSE,"",type,src,bytes);
}
LONG WINAPI ntvdm_shadow_reg_query_value(HKEY h,PCSTR sub,PSTR dst,PLONG bytes) {
    if (!sub || !*sub) return RegQueryValueEx(h,NULL,NULL,NULL,(PBYTE)dst,(PDWORD)bytes);
    HKEY opened;
    LONG e = ntvdm_shadow_reg_open_key(h,sub,&opened);
    if (!e) {
        e = RegQueryValueEx(opened,NULL,NULL,NULL,(PBYTE)dst,(PDWORD)bytes);
        ntvdm_shadow_reg_close_key(opened);
    }
    return e;
}
