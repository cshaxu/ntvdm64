from pathlib import Path
import sys
assert len(sys.argv)==1
sys.argv.append("203")
source=Path('early-ui.py').read_text()
source=source.replace("dst=home/('W'+ver+mode)","dst=home/'WP203'")
source=source.replace("'MSDOS.EXE' if ver=='203' else ''","''")
source=source.replace("ver+'-'","'plain'+ver+'-'").replace("ver+'desk.bmp'","'plain'+ver+'desk.bmp'").replace("ver+mode+'desk.bmp'","'plain'+ver+mode+'desk.bmp'")
source=source.replace('phase=0','phase=0\nrestore=0').replace('global phase','global phase,restore')
source=source.replace('    if phase==0:\n',r'''    if not phase and time.monotonic()-start>=5:
     data=Path('plain'+ver+'desk.bmp').read_bytes()
     if sum(min(pixel)>=240 for pixel in zip(data[54::64],data[55::64],data[56::64]))<4000:
      if restore<4:shutil.copyfile('plain'+ver+'desk.bmp','icon-'+str(restore)+'.bmp')
      def send(code,down):
       scan=u.MapVirtualKeyW(code,0)
       u.PostMessageW(h,256 if down else 257,code,(scan<<16)|1|(0 if down else 0xc0000000))
      if restore==0:send(18,True);send(32,True);send(32,False);send(18,False)
      if restore==2:send(13,True);send(13,False)
      restore+=1
      return
    if phase==0:
''')
exec(source)
