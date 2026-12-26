from pathlib import Path
import sys
assert len(sys.argv)==1
sys.argv.append("203")
source=Path('early-ui.py').read_text()
source=source.replace("dst=home/('W'+ver+mode)","dst=home/'WL203'")
source=source.replace("'MSDOS.EXE' if ver=='203' else ''","''")
source=source.replace("ver+'-'","'load'+ver+'-'").replace("ver+'desk.bmp'","'load'+ver+'desk.bmp'").replace("ver+mode+'desk.bmp'","'load'+ver+mode+'desk.bmp'")
source=source.replace("--program',d/'COMMAND.COM'","--program',dst/'WIN.COM'").replace("'--arguments','/c LAUNCH.BAT'","'--arguments',''")
source=source.replace("done.exists() and done.read_bytes().strip()==b'BACK' and rc==0 and phase>=7","rc==0 and phase>=7")
source=source.replace("done=dst/'DONE.TXT'",r"""buf=ini.read_bytes()
buf,n=re.subn(rb'(?im)^run=PEHOOK16.EXE\r?$',b'run=\r',buf)
assert n==1
buf,n=re.subn(rb'(?im)^load=\r?$',b'load=PEHOOK16.EXE\r',buf)
assert n==1
ini.write_bytes(buf)
done=dst/'DONE.TXT'""")
exec(source)
