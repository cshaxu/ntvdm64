export function* x87Cases(pages) {
    for (let number = 0; number < (pages ? 144 : 8); ++number) {
        if (pages && ((number & 32 && number & 4) || (number & 64 && number & 36))) continue;
        const expected = pages ? 'case=' + number + ' ' : (number & 4 ? 'vector=13 error=0 ip=8002' : 'vector=-1 error=0');
        yield { number, expected };
    }
}
