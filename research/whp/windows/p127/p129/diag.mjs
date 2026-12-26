import '../p127/whp.mjs';
import {registerHooks} from "node:module";
registerHooks({load(url,context,next){
 const mod=next(url,context);
 if(!url.endsWith('/private-drives/run-win95.mjs'))return mod;
 const source=mod.source
 .replace('test/integration/private-drives/multivol-win.asm','build/p129/multivol-win.asm')
 .replace("path.join(release, 'W9XFAT.DLL')","path.join(repo, 'build/p129/W9XFAT.DLL')")
 .replace("    const mappedRoot =", "    fs.copyFileSync(path.join(repo,'build/p129/W9XFAT.DLL'),path.join(destination,'PATCH/W9XFAT.DLL'));\n    const mappedRoot =")
 .replace('        if (fs.existsSync(witness))', "        for(const f of fs.readdirSync(path.join(destination,'PATCH'))) if(/^FAT[1-9]\\.RAW$/i.test(f)) fs.copyFileSync(path.join(destination,'PATCH',f),path.join(out,f));\n$&");
 return {...mod,source};
}});
