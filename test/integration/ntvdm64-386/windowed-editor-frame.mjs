import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

export function guardProgramGroups(dest) {
    const file=path.join(dest,'PROGMAN.INI');
    const ini=fs.readFileSync(file,'latin1');
    const groups=[...ini.matchAll(/^\s*Group\d+\s*=\s*([^\r\n]+)/gim)];
    assert(groups.length,'No Program Manager groups in owned copy');
    for(const [,name] of groups){
        const match=/^C:\\WINDOWS\\([^\\/:]+\.grp)$/i.exec(name.trim());
        assert(match,'Unexpected group path outside the private DOS disk');
        const file=path.join(dest,match[1]);
        assert.equal(path.dirname(fs.realpathSync(file)).toLowerCase(),fs.realpathSync(dest).toLowerCase(),
            'Program Manager group outside test copy');
    }
}

function raster(file) {
    const b=Buffer.isBuffer(file)?file:fs.readFileSync(file);
    const start=b.readUInt32LE(10), width=b.readInt32LE(18), height=-b.readInt32LE(22);
    assert(b.toString('ascii',0,2)==='BM'&&b.readUInt16LE(28)===32&&width>0&&height>0&&
        start+4*width*height<=b.length,'Expected a top-down NTCON BGRA surface');
    return {width,height,ink(x,y){return b[start+(x+y*width)*4+1]>100?'#':'.';}};
}

// Match the CP437 rule in both frames. A bright menu strip also spans
// many columns, but lacks the dark gap on each side of the stroke.
function dosRule(a,b,left,y,top,w) {
    const stroke=(frame,i,j)=>frame.ink(i,j)==='#'&&
        frame.ink(i,j-1)==='.'&&frame.ink(i,j+1)==='.';
    for(let j=y+1;j<top;j++){
        let run=0;
        for(let i=left;i<Math.min(left+30*w,b.width);i++){
            run=stroke(a,i,j)&&stroke(b,i,j)?run+1:0;
            if(run>=10*w)return true;
        }
    }
    return false;
}

// The 3.0 prompt uses 8x12 cells. Match the entire A.END [Y/N]?
// suffix of the sixth row, outside the pointer and blinking cursor.
export function confirmBatchReturn(file,{x,y}) {
    const frame=raster(file);
    return [
        '..##............#######.##...##.#####.............####..##..##..........##...##...####...####...',
        '.####............##...#.##...##..##.##............##....##..##........#.##...##.....##..##..##..',
        '##..##...........##.....###..##..##..##...........##....##..##.......##.###..##.....##......##..',
        '##..##...........##..#..####.##..##..##...........##....##..##......##..####.##.....##.....##...',
        '##..##...........#####..#######..##..##...........##.....####......##...#######.....##....##....',
        '######...........##..#..##.####..##..##...........##......##......##....##.####.....##....##....',
        '##..##...........##.....##..###..##..##...........##......##.....##.....##..###.....##..........',
        '##..##....###....##...#.##...##..##.##............##......##....##......##...##.....##....##....',
        '##..##....###...#######.##...##.#####.............####...####...#.......##...##...####....##....',
    ].every((row,j)=>[...row].every((pixel,i)=>frame.ink(x+12*8+i,y+6*12+1+j)===pixel));
}

// Win3.0 File draws a horizontal rule below the first document row.
export function fileMenuState({file,x,y}) {
    const frame=raster(file);
    if(!dosRule(frame,frame,x,y+12,Math.min(y+100,frame.height-1),8))return 'closed';
    for(let i=0;i<16;i++)if(frame.ink(x+i,y)==='.')return 'item';
    return 'heading';
}

// Match the editor's own font. Inserting three identical letters must move
// the five visible seed glyphs exactly three cells, including the doubled e.
export function verifyWindowedText(before,after,kind) {
    const a=raster(before.file), b=after?raster(after.file):a;
    const {x,y}=before;
    assert(x>0&&y>0&&(!after||(x===after.x&&y===after.y))&&a.width===b.width&&a.height===b.height,
        'Expected stable windowed client geometry: '+kind);
    const dos=kind==='dos';
    for(let w=5;w<=12;w++){
        // EDIT.EXE has a line number gutter. EDIT.COM has a one-cell border.
        for(let left=x+(dos?0:2)*w;left<=x+(dos?2:7)*w;left++){
            if(left+8*w>b.width)continue;
            for(let top=y+(dos?12:6);top<Math.min(y+(dos?48:26),b.height-6);top++){
                const glyph=(frame,c)=>{
                    let bits='';
                    for(let j=top;j<top+6;j++)
                        for(let i=0;i<w;i++)bits+=frame.ink(left+c*w+i,j);
                    return bits;
                };
                if(!after){
                    const cells=Array.from({length:8},(_,i)=>glyph(a,i));
                    if(cells[1]===cells[2]&&new Set(cells.slice(0,5)).size===4&&
                        cells.slice(0,5).every(g=>g.includes('#')&&g.includes('.'))&&
                        cells.slice(5).every(g=>!g.includes('#'))&&
                        (!dos||dosRule(a,a,left,y,top,w)))return true;
                    continue;
                }
                const first=glyph(b,0);
                if(!first.includes('#')||!first.includes('.')||first!==glyph(b,1)||first!==glyph(b,2))continue;
                const seed=Array.from({length:5},(_,i)=>glyph(a,i));
                if(seed[1]!==seed[2]||new Set([first,...seed]).size!==5||
                    !seed.every((g,i)=>g.includes('#')&&g.includes('.')&&g===glyph(b,i+3)))continue;
                if(dos)assert(dosRule(a,b,left,y,top,w),'Broken DOS editor top border');
                return {kind,left,top,cellWidth:w};
            }
        }
    }
    if(!after)return false;
    assert.fail('Missing three visible insertions and shifted seed in '+kind);
}
