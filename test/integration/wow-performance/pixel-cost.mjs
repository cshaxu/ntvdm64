import assert from 'node:assert/strict';

// pixel-cost.h has a 24-byte header and fixed-size x86 rows. QPC stamps 5/6
// sit inside 0/1. All times are raw observed intervals, including clock cost.
export function pixelCosts(buffer, log) {
    const u = offset => buffer.readUInt32LE(offset);
    const q = offset => Number(buffer.readBigInt64LE(offset));
    const [,start,hz,thread,main] = /phase=dialog_command qpc=(\d+) hz=(\d+).*? tid=(\d+) hwnd=([a-f\d]+)/i.exec(log);
    const visible = Number(/phase=dialog_visible qpc=(\d+)/.exec(log)[1]);
    const settled = Number(/phase=main_settled qpc=(\d+)/.exec(log)?.[1]);
    const count = u(4);
    assert.equal(u(0), Number(thread));
    assert.equal(u(8), 0, 'Pixel trace overflow, reentry or unexpected thread');
    assert.equal(u(12), Number(hz));
    assert(count && 24 + count * 96 <= buffer.length);
    const operations = ['get','set'].map(name => ({name, calls:0, beforeCommand:0, beforeVisible:0,
        afterSettled:Number.isFinite(settled) ? 0 : null, failed:0, totalMs:0, argumentsMs:0, aliasMs:0, gdiMs:0}));
    const reads = new Map(), writes = new Map(), dcSamples = new Set();
    let switches=0, previous, repeated=0, changed=0, stale=0, firstMismatch;
    for (let i=0; i<count; ++i) {
        const p = 24 + i*96;
        const [a,b,c,d,e,f,g] = Array.from({length:7}, (_,j) => q(p+j*8));
        assert(a<=f && f<=g && g<=b && b<=c && c<=d && d<=e);
        const op = operations[u(p+56)], dc=u(p+60), x=u(p+64), y=u(p+68), result=u(p+76);
        dcSamples.add([dc,u(p+80),u(p+84)===parseInt(main,16),u(p+88),u(p+92)].join('/'));
        if (previous && op!==previous) switches++;
        previous=op;
        op.calls++;
        if (e<=start) op.beforeCommand++;
        if (e<=visible) op.beforeVisible++;
        if (a>=settled) op.afterSettled++;
        op.totalMs+=(e-a)*1000/hz;
        op.argumentsMs+=(b-a)*1000/hz;
        op.aliasMs+=(g-f)*1000/hz;
        op.gdiMs+=(d-c)*1000/hz;
        const key=[dc,x,y].join('/');
        if (result===0xffffffff) op.failed++;
        else if (op.name==='set') writes.set(key,result);
        else {
            if (reads.has(key)) {
                repeated++;
                if (reads.get(key)!==result) changed++;
            }
            if (writes.has(key) && writes.get(key)!==result) {
                stale++;
                firstMismatch ??= {x,y,lastSet:writes.get(key),actual:result};
            }
            reads.set(key,result);
        }
    }
    return {count,clockNs:q(16)*1e5/hz,dcSamples:[...dcSamples],switches,repeated,changed,stale,firstMismatch,operations};
}
