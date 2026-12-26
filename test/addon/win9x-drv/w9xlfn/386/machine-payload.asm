%include "w9xlfn.asm"
segment _LDATA
    dd prepare_request, path_buffer, operation, volume_capacity
    dd exec_pm, previous_pm, last_ax, last_cf, convert_find_times, attribute_output
    dd copy_path, client_unicode, client_write, client_binary, encode_path, control, direct21
    dd lfn_operations, is_direct, client_offset, client_selector
    dd classic_operations, needs_lfn
    dd search_output.search_failed, request_error, unlock_lfn, dos_entry, v86_file
