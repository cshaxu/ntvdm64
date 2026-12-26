from pathlib import Path
import re
s=Path('pass6/core_test.c').read_text()
head,s=s.rsplit('    sas_term();',1)
s=head+'    /* final */ sas_term();'+s
s=s.replace('int main(void)', '''ULONG whp_getCR0(void);
void whp_setGDT_BASE_LIMIT(ULONG,USHORT);
BOOL selector_outside_GDT_LDT(USHORT,ULONG *);
void whp_read_descriptor_fields(ULONG,ULONG *,ULONG *,USHORT *);
int main(void)''').replace('    /* final */ sas_term();','''    CHECK(whp_getCR0()==0x30);
    ULONG a,b,l;USHORT ar;
    whp_setGDT_BASE_LIMIT(0x2000,15);
    *(UINT64*)(mem+0x2008)=0x12cf9b345678ffffull;
    CHECK(!selector_outside_GDT_LDT(8,&a) && a==0x2008);
    whp_read_descriptor_fields(a,&b,&l,&ar);
    CHECK(b==0x12345678 && l==0xffffffff && ar==0xcf9b);
    CHECK(selector_outside_GDT_LDT(16,&a) && selector_outside_GDT_LDT(0,&a));
    puts("GDTR bounds and granularity PASS");
    sas_term();''')
Path('pass6/regs_test.c').write_text(s)
import sys
if '--probe' in sys.argv: sys.exit(0)
p=Path('../../src/ntvdm-exe/softpc/mvdm_dpmi_binding.c').resolve()
b=p.read_text()
b=re.sub(r'\bc_(get(?:EFLAGS|EIP|EDX|ESI|EBX|MSW|PE|DS|ES)|set(?:EAX|EBX|EDX|ESI|CF)|sas_\w+)\b',r'\1',b)
b=b.replace('c_GetPhyAdd','whp_physical').replace('ccpu_read_descriptor_fields','whp_read_descriptor_fields')
b=re.sub(r'\bc_(get|set)',r'whp_\1',b)
d=Path('pass11')
d.mkdir(exist_ok=True)
(d/'binding.c').write_text(b)
flags=next(Path('outer').glob('610*.rsp')).read_text().split('/Fo')[0]
(d/'binding.rsp').write_text(flags+' /I'+str(p.parent)+' /c binding.c')
