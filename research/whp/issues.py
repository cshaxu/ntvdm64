from pathlib import Path
from collections import Counter
import re
s=Path('linktest/link.log').read_text(errors='replace')
print(Counter(re.findall('error (LNK[0-9]+)',s)))
print(Counter(re.findall('^([^ ]+).*?error LNK2005',s,re.M)))
u=sorted(set(re.findall('unresolved external symbol ([^ \n]+)',s)))
print(' '.join(u))
