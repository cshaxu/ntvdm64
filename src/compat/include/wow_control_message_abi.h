#ifndef WOW_CONTROL_MESSAGE_ABI_H
#define WOW_CONTROL_MESSAGE_ABI_H

/* XP WOW message dispatch slots shared with the recovered USER controls. */
/* XP user.h:2517; moved from usercli.h upstream. */
#define CBEC_SETCOMBOFOCUS 0x0166
#define CBEC_KILLCOMBOFOCUS 0x0167
#ifndef LBCB_CARETON
#define LBCB_CARETON 0x01A3
#define LBCB_CARETOFF 0x01A4
#endif
#define LB_INSERTSTRINGUPPER 0x01AA
#define LB_INSERTSTRINGLOWER 0x01AB
#define LB_ADDSTRINGUPPER 0x01AC
#define LB_ADDSTRINGLOWER 0x01AD
#define LBCB_STARTTRACK 0x01AE
#define LBCB_ENDTRACK 0x01AF
#ifndef WM_DRAGLOOP
#define WM_DRAGLOOP 0x022D
#define WM_DRAGSELECT 0x022E
#define WM_DRAGMOVE 0x022F
#endif
#endif
