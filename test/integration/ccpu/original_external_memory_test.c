#include <stdint.h>
#include <stdlib.h>
#include <windows.h>
#include "ntvdm-exe/session/session.h"
#include "ntvdm-exe/softpc/include/mvdm_softpc_guest_memory.h"
#include "ntvdm-exe/softpc/include/mvdm_dpmi_binding.h"
#include "compat/include/physical_mapping_host.h"
#include "compat/include/nt_memory_win32.h"

/* Link the formal CCPU40/nt_mem libraries, never replacement memory bodies. */
extern void sas_init(uint32_t);
extern void sas_term(void);
extern void c_sas_disable_20_bit_wrapping(void);
extern int c_sas_twenty_bit_wrapping_enabled(void);
extern void *setup_global_data_ptr(void);
extern void setup_vga_globals(void);
extern uint8_t *c_GetPhyAdd(uint32_t);
extern void c_sas_loads(uint32_t, uint8_t *, uint32_t);
extern void c_sas_stores(uint32_t, uint8_t *, uint32_t);
extern void c_sas_move_bytes_forward(uint32_t, uint32_t, uint32_t);
extern LONG VdmAddVirtualMemory(ULONG, ULONG, PULONG);
extern LONG VdmRemoveVirtualMemory(ULONG);
extern LONG VdmAllocateVirtualMemory(PULONG, ULONG, BOOL);
extern LONG VdmFreeVirtualMemory(ULONG);
extern LONG VdmQueryFreeVirtualMemory(PULONG, PULONG);
extern LONG VdmReallocateVirtualMemory(ULONG, PULONG, ULONG);
extern LONG DpmiAllocateVirtualMemory(PVOID *, PULONG);
extern LONG DpmiFreeVirtualMemory(PVOID *, PULONG);
extern LONG DpmiReallocateVirtualMemory(PVOID, ULONG, PVOID *, PULONG);
#pragma comment(linker, "/EXPORT:VdmQueryFreeVirtualMemory=_VdmQueryFreeVirtualMemory,@270")
#pragma comment(linker, "/EXPORT:VdmReallocateVirtualMemory=_VdmReallocateVirtualMemory,@271")
extern int host_copy_con_to_con(int, unsigned short, unsigned short,
    unsigned short, unsigned short);
extern void fwd_word_fill(unsigned short, unsigned char *, int);
extern PBYTE get_aligned_disk_buffer(void);
extern DWORD disk_buffer_pool, max_align_factor, cur_align_factor;

static void report(const char *message)
{
    DWORD written;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), message,
        (DWORD)lstrlenA(message), &written, NULL);
}
#define CHECK(c) do { if (!(c)) { \
    report("failed: " #c "\n"); return 1; \
} } while (0)

static LONG WINAPI report_exception(EXCEPTION_POINTERS *e)
{
    char message[160];
    wsprintfA(message, "exception=%08lx image=%p address=%p\n",
        e->ExceptionRecord->ExceptionCode, GetModuleHandle(NULL),
        e->ExceptionRecord->ExceptionAddress);
    report(message);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(void)
{
    session owner;
    uint8_t *external = VirtualAlloc(NULL, 8192,
        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    uint8_t *resolved;
    ULONG guest = 0, normal;
    void *gdp;
    SetUnhandledExceptionFilter(report_exception);
    {
        static const DWORD masks[] = {0, 1, 3, 15, 511, 4095};
        unsigned i;
        CHECK(disk_buffer_pool == 0);
        max_align_factor = 4095;
        for (i = 0; i < sizeof(masks) / sizeof(masks[0]); ++i) {
            PBYTE aligned;
            cur_align_factor = masks[i];
            aligned = get_aligned_disk_buffer();
            CHECK(aligned != NULL);
            CHECK(((uintptr_t)aligned & masks[i]) == 0);
            CHECK((uintptr_t)aligned >= disk_buffer_pool &&
                (uintptr_t)aligned - disk_buffer_pool <= masks[i]);
            aligned[0] = 0x12;
            aligned[511] = 0x34;
            CHECK(aligned[0] == 0x12 && aligned[511] == 0x34);
        }
        free((void *)(uintptr_t)disk_buffer_pool);
        disk_buffer_pool = max_align_factor = cur_align_factor = 0;
        report("original disk-buffer alignment PASS (no disk I/O)\n");
    }
    {
        uint8_t buffer[96];
        uint32_t digest = 2166136261u;
        unsigned offset, words, i;
        char message[80];
        for (offset = 4; offset < 8; ++offset) {
            for (words = 0; words <= 32; ++words) {
                for (i = 0; i < sizeof(buffer); ++i) buffer[i] = 0xcc;
                fwd_word_fill(0x1234, buffer + offset, words);
                for (i = 0; i < sizeof(buffer); ++i) {
                    if (i < offset || i >= offset + words * 2)
                        CHECK(buffer[i] == 0xcc);
                    digest = (digest ^ buffer[i]) * 16777619u;
                }
            }
        }
        wsprintfA(message, "word-fill 132 alignment/length cases digest=%08lx\n",
            (ULONG)digest);
        report(message);
        CHECK(digest == 0x91153575u);
    }
    session_initialize(&owner, 406);
    CHECK(external && session_activate(&owner) && session_thread_bind(&owner));
    gdp = setup_global_data_ptr();
    CHECK(gdp != NULL);
    CHECK(ntvdm_dpmi_initialize());
    report("before sas_init\n");
    sas_init(0x200000);
    report("after sas_init\n");
    CHECK(mvdm_softpc_guest_memory_begin(&owner));
    setup_vga_globals();
    {
        ULONG before, after, largest, result = 0xdeadbeef;
        uint8_t *base = c_GetPhyAdd(0);
        CHECK(VdmQueryFreeVirtualMemory(&before, &largest) == 0);
        CHECK(VdmFreeVirtualMemory(0) < 0);
        CHECK(VdmReallocateVirtualMemory(0, &result, 4096) < 0);
        CHECK(VdmQueryFreeVirtualMemory(&after, &largest) == 0);
        CHECK(before == after && c_GetPhyAdd(0) == base);
        CHECK(c_GetPhyAdd(0xfffff) == base + 0xfffff);
        CHECK(c_GetPhyAdd(0x100000) == base + 0x100000);
        CHECK(c_GetPhyAdd(0x10ffff) == base + 0x10ffff);
        CHECK(c_GetPhyAdd(0x110000) == base + 0x110000);
        {
            ULONG first = 0;
            CHECK(VdmAddVirtualMemory((ULONG)(uintptr_t)external,4096,&first)==0);
            CHECK(first==0x110000);
            CHECK(c_GetPhyAdd(first)==external);
            CHECK(c_GetPhyAdd(first+4095)==external+4095);
            CHECK(c_GetPhyAdd(0x10ffff)==base+0x10ffff);
            CHECK(VdmRemoveVirtualMemory(first)==0);
            CHECK(c_GetPhyAdd(first)==base+first);
            CHECK(VdmQueryFreeVirtualMemory(&after,&largest)==0 && before==after);
            report("initial wrap upper boundary and first external registration PASS\n");
        }
        report("original low-region free/reallocate rejection and boundary PASS\n");
    }
    /* External guest allocations are above 1MiB; preserve SAS A20 semantics. */
    CHECK(c_sas_twenty_bit_wrapping_enabled());
    c_sas_disable_20_bit_wrapping();
    CHECK(!c_sas_twenty_bit_wrapping_enabled());
    {
        ULONG reserved = 0, size = 4096, new_size = 8192;
        ULONG before_free, after_free, largest;
        PVOID address = NULL, resized = NULL;
        CHECK(VdmQueryFreeVirtualMemory(&before_free, &largest) == 0);
        /* XMS reserves its own span; DPMI uses the remaining machine memory. */
        CHECK(VdmAllocateVirtualMemory(&reserved, 0x40000, FALSE) == 0);
        CHECK(DpmiAllocateVirtualMemory(&address, &size) == 0);
        CHECK((ULONG)(uintptr_t)address >= reserved + 0x40000);
        *c_GetPhyAdd((ULONG)(uintptr_t)address) = 0x6b;
        CHECK(DpmiReallocateVirtualMemory(address, size, &resized, &new_size) == 0);
        CHECK(*c_GetPhyAdd((ULONG)(uintptr_t)resized) == 0x6b);
        CHECK(DpmiFreeVirtualMemory(&resized, &new_size) == 0);
        CHECK(VdmFreeVirtualMemory(reserved) == 0);
        CHECK(VdmQueryFreeVirtualMemory(&after_free, &largest) == 0);
        CHECK(after_free == before_free);
        report("original DPMI allocation outside reserved XMS span PASS\n");
    }
    {
        ULONG unavailable = 0;
        CHECK(VdmAddVirtualMemory((ULONG)(uintptr_t)(external + 1),
            0x40000000, &unavailable) == (LONG)0xc0000017);
        CHECK(external[1] == 0);
    }
    /* No publication/prepare call: this is the unchanged WOW caller shape. */
    CHECK(VdmAddVirtualMemory((ULONG)(uintptr_t)(external + 1), 4096, &guest) == 0);
    report("after original add\n");
    CHECK((guest & 4095) == 1);
    CHECK(c_GetPhyAdd(guest) == external + 1);
    *c_GetPhyAdd(guest) = 0x5a;
    CHECK(external[1] == 0x5a);
    external[4096] = 0xa5;
    CHECK(*c_GetPhyAdd(guest + 4095) == 0xa5);
    CHECK(c_GetPhyAdd((guest & ~4095u) + 8191) == external + 8191);
    {
        uint8_t bytes[4] = {0};
        uint8_t replacement[4] = {0x31, 0x32, 0x33, 0x34};
        ULONG page_base = guest & ~4095u;
        ULONG crossing = page_base + 4094;
        /* External-page registration is independent of native 16KiB EMS.
         * Exercise noncontiguous adjacent external records directly instead
         * of the retired software-alias interpretation of VdmMapDosMemory. */
        VdmSetPhysRecStructs((ULONG)(uintptr_t)(external + 4096), page_base, 4096);
        VdmSetPhysRecStructs((ULONG)(uintptr_t)external, page_base + 4096, 4096);
        external[8190] = 0x11;
        external[8191] = 0x12;
        external[0] = 0x13;
        external[1] = 0x14;
        {
            char message[200];
            wsprintfA(message, "external crossing=%08lx direct=%02x,%02x,%02x,%02x\n",
                crossing, *c_GetPhyAdd(crossing), *c_GetPhyAdd(crossing + 1),
                *c_GetPhyAdd(crossing + 2), *c_GetPhyAdd(crossing + 3));
            report(message);
        }
        c_sas_loads(crossing, bytes, 4);
        {
            char message[100];
            wsprintfA(message, "external SAS=%02x,%02x,%02x,%02x\n",
                bytes[0], bytes[1], bytes[2], bytes[3]);
            report(message);
        }
        CHECK(bytes[0] == 0x11 && bytes[1] == 0x12 &&
            bytes[2] == 0x13 && bytes[3] == 0x14);
        c_sas_stores(crossing, replacement, 4);
        CHECK(external[8190] == 0x31 && external[8191] == 0x32 &&
            external[0] == 0x33 && external[1] == 0x34);
        c_sas_move_bytes_forward(crossing, 0x70000, 4);
        c_sas_loads(0x70000, bytes, 4);
        CHECK(bytes[0] == 0x31 && bytes[1] == 0x32 &&
            bytes[2] == 0x33 && bytes[3] == 0x34);
        VdmSetPhysRecStructs((ULONG)(uintptr_t)external, page_base, 8192);
        external[1] = 0x5a;
        report("original SAS external reversed-page loads/stores/move PASS\n");
    }
    normal = guest & ~4095u;
    CHECK(VdmRemoveVirtualMemory(guest) == 0);
    CHECK(!mvdm_softpc_physical_mapping_resolve(guest, &resolved));
    CHECK(VdmAllocateVirtualMemory(&normal, 8192, TRUE) == 0);
    CHECK(normal == (guest & ~4095u));
    CHECK(c_GetPhyAdd(normal + 1) != external + 1);
    *c_GetPhyAdd(normal + 1) = 0x19;
    CHECK(external[1] == 0x5a);
    {
        ULONG resized = 0;
        ULONG free_bytes = 0, largest = 0;
        ULONG before_resize;
        HMODULE self = GetModuleHandleW(NULL);
        LONG (__cdecl *query)(PULONG, PULONG) =
            (LONG (__cdecl *)(PULONG, PULONG))GetProcAddress(self, "VdmQueryFreeVirtualMemory");
        LONG (__cdecl *reallocate)(ULONG, PULONG, ULONG) =
            (LONG (__cdecl *)(ULONG, PULONG, ULONG))GetProcAddress(self, "VdmReallocateVirtualMemory");
        CHECK(query && reallocate);
        CHECK((FARPROC)query == GetProcAddress(self, MAKEINTRESOURCEA(270)));
        CHECK((FARPROC)reallocate == GetProcAddress(self, MAKEINTRESOURCEA(271)));
        CHECK(query(&free_bytes, &largest) == 0 && free_bytes >= largest);
        before_resize = free_bytes;
        CHECK(reallocate(normal, &resized, 16384) == 0);
        CHECK(*c_GetPhyAdd(resized + 1) == 0x19);
        CHECK(query(&free_bytes, &largest) == 0);
        CHECK(free_bytes == before_resize - 8192);
        normal = resized;
        CHECK(reallocate(normal, &resized, 4096) == 0);
        CHECK(*c_GetPhyAdd(resized + 1) == 0x19);
        CHECK(query(&free_bytes, &largest) == 0);
        CHECK(free_bytes == before_resize + 4096);
        normal = resized;
        report("original allocation grow/shrink content PASS\n");
        report("original memory exported name/ordinal query and reallocate PASS\n");
    }
    CHECK(VdmFreeVirtualMemory(normal) == 0);
    {
        ULONG pool = 0, other = 0, free_before, free_after, largest;
        DWORD handles_before, handles_after;
        uint8_t bytes[4] = {0};
        uint8_t *base = c_GetPhyAdd(0);
        uint8_t *first, *second;
        CHECK(GetProcessHandleCount(GetCurrentProcess(), &handles_before));
        CHECK(VdmQueryFreeVirtualMemory(&free_before,&largest)==0);
        CHECK(mvdm_softpc_ems_pool_create(&pool, 32768) == 0);
        CHECK(VdmQueryFreeVirtualMemory(&free_after,&largest)==0 && free_after+32768==free_before);
        CHECK(mvdm_softpc_physical_commit(base + pool, 16384) != NULL);
        CHECK(mvdm_softpc_physical_commit(base + pool + 16384, 16384) != NULL);
        first = c_GetPhyAdd(pool);
        CHECK(first==base+pool);
        CHECK(!mvdm_softpc_physical_mapping_resolve(pool,&resolved));
        second = c_GetPhyAdd(pool + 16384);
        CHECK(VdmAddVirtualMemory((ULONG)(uintptr_t)external,4096,&other)==0);
        CHECK(other<pool || other>=pool+32768);
        CHECK(c_GetPhyAdd(other)==external && c_GetPhyAdd(pool)==first);

        /* Native EMS maps 16KiB windows; raw external registration above
         * independently exercises the 4KiB pointer-table contract. */
        CHECK(VdmMapDosMemory(0x80, (pool >> 12) + 4, 4) == 0);
        CHECK(VdmMapDosMemory(0x84, pool >> 12, 4) == 0);
        CHECK(c_GetPhyAdd(0x83ffe) == base + 0x83ffe);
        CHECK(c_GetPhyAdd(0x84000) == base + 0x84000);
        second[16382] = 0x41; second[16383] = 0x42;
        first[0] = 0x43; first[1] = 0x44;
        CHECK(host_copy_con_to_con(4, 0x8000, 0x3ffe, 0x7000, 0) == 0);
        c_sas_loads(0x70000, bytes, 4);
        CHECK(bytes[0] == 0x41 && bytes[1] == 0x42 &&
            bytes[2] == 0x43 && bytes[3] == 0x44);
        bytes[0] = 0x51; bytes[1] = 0x52; bytes[2] = 0x53; bytes[3] = 0x54;
        c_sas_stores(0x70000, bytes, 4);
        CHECK(host_copy_con_to_con(4, 0x7000, 0, 0x8000, 0x3ffe) == 0);
        CHECK(second[16382] == 0x51 && second[16383] == 0x52 &&
            first[0] == 0x53 && first[1] == 0x54);
        CHECK(mvdm_softpc_physical_decommit(base+pool,16384));
        CHECK(mvdm_softpc_physical_commit(base+pool,16384)==base+pool);
        CHECK(c_GetPhyAdd(pool)==first && first[0]==0 && base[0x84000]==0);
        CHECK(VdmUnmapDosMemory(0x80, 4) == 0);
        CHECK(VdmUnmapDosMemory(0x84, 4) == 0);
        mvdm_softpc_ems_pool_destroy(pool);
        CHECK(c_GetPhyAdd(other)==external);
        CHECK(VdmRemoveVirtualMemory(other)==0);
        CHECK(VdmQueryFreeVirtualMemory(&free_after,&largest)==0 && free_after==free_before);
        CHECK(mvdm_softpc_ems_pool_create(&pool,32768)==0);
        CHECK(mvdm_softpc_physical_commit(base+pool,16384)==base+pool);
        CHECK(*c_GetPhyAdd(pool)==0);
        mvdm_softpc_ems_pool_destroy(pool);
        CHECK(VdmQueryFreeVirtualMemory(&free_after,&largest)==0 && free_after==free_before);
        {ULONG reused=0;CHECK(VdmAllocateVirtualMemory(&reused,65536,TRUE)==0);
          CHECK(reused==pool);CHECK(c_GetPhyAdd(reused)==base+reused);
          CHECK(*c_GetPhyAdd(reused)==0);CHECK(VdmFreeVirtualMemory(reused)==0);}
        report("canonical EMS direct address, original allocator, coexistence, zero, recreate and cross-reservation reuse PASS\n");

        {ULONG prefix=0, moved=0;unsigned cycle;
          for(cycle=1;cycle<=4;cycle++) {
            CHECK(VdmAllocateVirtualMemory(&prefix,cycle*4096,FALSE)==0);
            CHECK(mvdm_softpc_ems_pool_create(&pool,32768)==0);
            CHECK(c_GetPhyAdd(pool)==base+pool);
            CHECK(mvdm_softpc_physical_commit(base+pool,16384)==base+pool);
            CHECK(*c_GetPhyAdd(pool)==0);*c_GetPhyAdd(pool)=0xa5;
            mvdm_softpc_ems_pool_destroy(pool);
            CHECK(VdmFreeVirtualMemory(prefix)==0);
            CHECK(VdmAllocateVirtualMemory(&prefix,4096,TRUE)==0);
            *c_GetPhyAdd(prefix)=0x5a;
            CHECK(VdmReallocateVirtualMemory(prefix,&moved,65536)==0);
            CHECK(*c_GetPhyAdd(moved)==0x5a && *c_GetPhyAdd(moved+65535)==0);
            CHECK(VdmReallocateVirtualMemory(moved,&prefix,4096)==0);
            CHECK(*c_GetPhyAdd(prefix)==0x5a);CHECK(VdmFreeVirtualMemory(prefix)==0);
            CHECK(VdmQueryFreeVirtualMemory(&free_after,&largest)==0 && free_after==free_before);
          }
          report("four original allocator shifted EMS cycles plus grow/shrink across retired boundaries PASS\n");
        }
        {ULONG unaligned=0;unsigned j;
          CHECK(VdmAllocateVirtualMemory(&unaligned,65536,FALSE)==0);
          CHECK(mvdm_nt_memory_virtual_alloc(base+unaligned,0,MEM_COMMIT,PAGE_READWRITE)==NULL);
          CHECK(mvdm_nt_memory_virtual_alloc(base+unaligned+1,65534,MEM_COMMIT,PAGE_READWRITE)==base+unaligned);
          FillMemory(base+unaligned,65536,0xcc);
          CHECK(mvdm_nt_memory_virtual_free(base+unaligned+1,65534,MEM_DECOMMIT));
          CHECK(mvdm_nt_memory_virtual_alloc(base+unaligned+1,65534,MEM_COMMIT,PAGE_READWRITE)==base+unaligned);
          for(j=0;j<65536;j++)CHECK(base[unaligned+j]==0xcc);
          CHECK(VdmFreeVirtualMemory(unaligned)==0);
          CHECK(VdmQueryFreeVirtualMemory(&free_after,&largest)==0&&free_after==free_before);
          report("native zero-size result, unaligned cross-reservation range and ordinary RAM preservation PASS\n");
        }
        CHECK(GetProcessHandleCount(GetCurrentProcess(), &handles_after));
        CHECK(handles_after == handles_before);
        report("native EMS original copy across 16KiB windows and handle balance PASS\n");
    }
    {
        BITMAPINFO info = {0};
        void *bits = NULL;
        HDC dc = CreateCompatibleDC(NULL);
        HBITMAP bitmap;
        HGDIOBJ prior;
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = 4;
        info.bmiHeader.biHeight = -4;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, NULL, 0);
        CHECK(dc && bitmap && bits);
        prior = SelectObject(dc, bitmap);
        guest = 0;
        CHECK(VdmAddVirtualMemory((ULONG)(uintptr_t)bits, 64, &guest) == 0);
        CHECK(SetPixelV(dc, 0, 0, RGB(0x12, 0x34, 0x56)));
        CHECK(GdiFlush());
        CHECK(*c_GetPhyAdd(guest) == 0x56);
        CHECK(*c_GetPhyAdd(guest + 2) == 0x12);
        *c_GetPhyAdd(guest + 2) = 0xab;
        CHECK(GetPixel(dc, 0, 0) == RGB(0xab, 0x34, 0x56));
        CHECK(VdmRemoveVirtualMemory(guest) == 0);
        CHECK(!mvdm_softpc_physical_mapping_resolve(guest, &resolved));
        SelectObject(dc, prior);
        CHECK(DeleteObject(bitmap) && DeleteDC(dc));
        report("real DIB GDI/guest bidirectional sharing PASS\n");
    }
    mvdm_softpc_guest_memory_end(&owner);
    sas_term();
    free(gdp);
    CHECK(session_thread_unbind(&owner) && session_dispose(&owner));
    CHECK(VirtualFree(external, 0, MEM_RELEASE));
    report("original add/remove unaligned sharing and normal-backing PASS\n");
    return 0;
}
