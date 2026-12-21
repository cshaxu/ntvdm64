#pragma once

#define SAS_SLOT(api, field, result, args) typedef result TYPE_##api args;
#define SAS_CALL(api, field, fn, result, args) \
    SAS_SLOT(api, field, result, args) extern TYPE_##api fn;
#include "sas_entries.inc"
#undef SAS_CALL
#undef SAS_SLOT

struct SasVector {
#define SAS_SLOT(api, field, result, args) TYPE_##api *field;
#define SAS_CALL(api, field, fn, result, args) SAS_SLOT(api, field, result, args)
#include "sas_entries.inc"
#undef SAS_CALL
#undef SAS_SLOT
};
extern struct SasVector Sas;

#define sas_memory_size() c_sas_memory_size()
#define sas_connect_memory(x0,x1,x2) c_sas_connect_memory(x0,x1,x2)
#define sas_enable_20_bit_wrapping() c_sas_enable_20_bit_wrapping()
#define sas_disable_20_bit_wrapping() c_sas_disable_20_bit_wrapping()
#define sas_twenty_bit_wrapping_enabled() c_sas_twenty_bit_wrapping_enabled()
#define sas_memory_type(x0) c_sas_memory_type(x0)
#define sas_hw_at(x0) c_sas_hw_at(x0)
#define sas_w_at(x0) c_sas_w_at(x0)
#define sas_dw_at(x0) c_sas_dw_at(x0)
#define sas_hw_at_no_check(x0) c_sas_hw_at(x0)
#define sas_w_at_no_check(x0) c_sas_w_at(x0)
#define sas_dw_at_no_check(x0) c_sas_dw_at(x0)
#define sas_store(x0,x1) c_sas_store(x0,x1)
#define sas_storew(x0,x1) c_sas_storew(x0,x1)
#define sas_storedw(x0,x1) c_sas_storedw(x0,x1)
#define sas_store_no_check(x0,x1) c_sas_store(x0,x1)
#define sas_storew_no_check(x0,x1) c_sas_storew(x0,x1)
#define sas_storedw_no_check(x0,x1) c_sas_storedw(x0,x1)
#define sas_loads(x0,x1,x2) c_sas_loads(x0,x1,x2)
#define sas_stores(x0,x1,x2) c_sas_stores(x0,x1,x2)
#define sas_loads_no_check(x0,x1,x2) c_sas_loads_no_check(x0,x1,x2)
#define sas_stores_no_check(x0,x1,x2) c_sas_stores_no_check(x0,x1,x2)
#define sas_move_bytes_forward(x0,x1,x2) c_sas_move_bytes_forward(x0,x1,x2)
#define sas_move_words_forward(x0,x1,x2) c_sas_move_words_forward(x0,x1,x2)
#define sas_move_doubles_forward(x0,x1,x2) c_sas_move_doubles_forward(x0,x1,x2)
#define sas_move_bytes_backward(x0,x1,x2) c_sas_move_bytes_backward(x0,x1,x2)
#define sas_move_words_backward(x0,x1,x2) c_sas_move_words_backward(x0,x1,x2)
#define sas_move_doubles_backward(x0,x1,x2) c_sas_move_doubles_backward(x0,x1,x2)
#define sas_fills(x0,x1,x2) c_sas_fills(x0,x1,x2)
#define sas_fillsw(x0,x1,x2) c_sas_fillsw(x0,x1,x2)
#define sas_fillsdw(x0,x1,x2) c_sas_fillsdw(x0,x1,x2)
#define sas_scratch_address(x0) c_sas_scratch_address(x0)
#define sas_transbuf_address(x0,x1) c_sas_transbuf_address(x0,x1)
#define sas_loads_to_transbuf(x0,x1,x2) c_sas_loads(x0,x1,x2)
#define sas_stores_from_transbuf(x0,x1,x2) c_sas_stores(x0,x1,x2)
#define sas_PR8(x0) phy_r8(x0)
#define sas_PR16(x0) phy_r16(x0)
#define sas_PR32(x0) phy_r32(x0)
#define sas_PW8(x0,x1) phy_w8(x0,x1)
#define sas_PW16(x0,x1) phy_w16(x0,x1)
#define sas_PW32(x0,x1) phy_w32(x0,x1)
#define sas_PW8_no_check(x0,x1) phy_w8_no_check(x0,x1)
#define sas_PW16_no_check(x0,x1) phy_w16_no_check(x0,x1)
#define sas_PW32_no_check(x0,x1) phy_w32_no_check(x0,x1)
#define getPtrToPhysAddrByte(x0) c_GetPhyAdd(x0)
#define get_byte_addr(x0) c_get_byte_addr(x0)
#define getPtrToLinAddrByte(x0) c_GetLinAdd(x0)
#define sas_init_pm_selectors(x0,x1) c_SasRegisterVirtualSelectors(x0,x1)
#define sas_PWS(x0,x1,x2) c_sas_PWS(x0,x1,x2)
#define sas_PWS_no_check(x0,x1,x2) c_sas_PWS_no_check(x0,x1,x2)
#define sas_PRS(x0,x1,x2) c_sas_PRS(x0,x1,x2)
#define sas_PRS_no_check(x0,x1,x2) c_sas_PRS_no_check(x0,x1,x2)
#define sas_PigCmpPage(x0,x1,x2) c_sas_PigCmpPage(x0,x1,x2)
#define sas_touch(x0,x1) c_sas_touch(x0,x1)
#define IOVirtualised(x0,x1,x2,x3) c_IOVirtualised(x0,x1,x2,x3)
#define VirtualiseInstruction(x0,x1,x2,x3) c_VirtualiseInstruction(x0,x1,x2,x3)
