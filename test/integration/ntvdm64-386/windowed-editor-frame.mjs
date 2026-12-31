import { raster as surface } from '../observation/surface.mjs';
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

function raster(frame) {
    const { width, height, pixels } = surface(frame);
    return { width, height, ink(x,y) { return pixels[(x+y*width)*4+1]>100?'#':'.'; } };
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

// A partially repainted dropdown can lose its rule before EDIT has
// returned to the document. Require the previously verified seed row.
function seedRow(frame,left,top,width) {
    let row='';
    for(let y=top;y<top+6;y++)
        for(let x=left;x<left+4*width;x++)row+=frame.ink(x,y);
    return row;
}

export function fileMenuState({file,x,y},document) {
    const frame=raster(file);
    if(!dosRule(frame,frame,x,y+12,Math.min(y+108,frame.height-1),8)){
        const {left,top,cellWidth,row}=document.match;
        // WINOLDAP can scroll horizontally when focus returns from B.
        const origin=left+x-document.x;
        for(let i=x;i<=Math.min(origin+8*cellWidth,frame.width-4*cellWidth);i++)
            if(seedRow(frame,i,top+y-document.y,cellWidth)===row)return 'closed';
        return 'repainting';
    }
    for(let i=0;i<16;i++)if(frame.ink(x+i,y)==='.')return 'item';
    return 'heading';
}

// The seed contains four distinct visible glyphs, with a doubled e.
// After insertion the same five cells must reappear three columns later.
function matchesCells(a,b,left,top,w) {
    function glyph(frame,column) {
        let bits='';
        for(let y=top;y<top+6;y++)
            for(let x=0;x<w;x++)bits+=frame.ink(left+column*w+x,y);
        return bits;
    }
    const visible=bits=>bits.includes('#')&&bits.includes('.');
    const first=glyph(b,0);
    if(!visible(first))return false;
    if(a!==b && (first!==glyph(b,1)||first!==glyph(b,2)))return false;
    const seed=Array.from({length:5},(_,i)=>glyph(a,i));
    if(seed[1]!==seed[2]||new Set(seed).size!==4||!seed.every(visible))return false;
    if(a===b)return [5,6,7].every(i=>!glyph(a,i).includes('#'));
    return !seed.includes(first)&&seed.every((g,i)=>g===glyph(b,i+3));
}

export function verifyWindowedText(before,after,kind) {
    const a=raster(before.file), b=after?raster(after.file):a;
    const {x,y}=before;
    assert(x>0&&y>0&&(!after||(x===after.x&&y===after.y))&&a.width===b.width&&a.height===b.height,
        'Expected stable windowed client geometry: '+kind);
    const dos=kind==='dos';
    // A compact 80-column DOS client can be 320 pixels wide.
    for(let w=dos?4:5;w<=12;w++){
        // EDIT.EXE has a line number gutter. EDIT.COM has a one-cell border.
        const right=Math.min(x+(dos?2:7)*w,b.width-8*w);
        for(let left=x+(dos?0:2)*w;left<=right;left++){
            for(let top=y+(dos?12:6);top<Math.min(y+(dos?48:26),b.height-6);top++){
                if(!matchesCells(a,b,left,top,w))continue;
                if(dos&&!dosRule(a,b,left,y,top,w)){
                    if(after)assert.fail('Broken DOS editor top border');
                    continue;
                }
                if(!after)return true;
                const match={kind,left,top,cellWidth:w};
                if(!dos)match.row=seedRow(b,left+4*w,top,w);
                return match;
            }
        }
    }
    if(!after)return false;
    assert.fail('Missing three visible insertions and shifted seed in '+kind);
}
