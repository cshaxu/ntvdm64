from pathlib import Path
import subprocess
p=Path('xp64/softpc.new/base/video')
s=(p/'group.rsp').read_text().splitlines()
src=next(Path(f) for f in s if Path(f).name=='video.c')
b=src.read_text().replace('*((unsigned char *)( video_pc_low_regen + cpos)) =  getAL();','sas_store(video_pc_low_regen + cpos,getAL());').replace('*((unsigned short *)( video_pc_low_regen + cpos)) = (getBL() << 8) | getAL();','sas_storew(video_pc_low_regen + cpos,(getBL() << 8) | getAL());').replace('set_screen_ptr( (IU8*)0xB8000 );','set_screen_ptr( Start_of_M_area+0xB8000 );')
(p/'vid.c').write_text(b)
(p/'vid.rsp').write_text(s[0]+' /I"'+str(src.parent)+'"\nvid.c')
subprocess.run(['cl','@vid.rsp'],cwd=p,check=True)
r=Path('linktest/debug.rsp')
r.write_text(r.read_text().replace(str(p/'video.obj'),str(p/'vid.obj')))
