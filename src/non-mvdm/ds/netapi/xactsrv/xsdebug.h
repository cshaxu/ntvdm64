#ifndef _XSDEBUG_
#define _XSDEBUG_

//
// Debugging macros
//

#ifndef DBG
#define DBG 0
#endif


#undef XSDBG
#define XSDBG 0


#undef IF_DEBUG


#define STATIC static

#define DEBUG if (FALSE)
#define IF_DEBUG(flag) if (FALSE)


#endif // ndef _XSDEBUG_
