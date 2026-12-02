# Host model: EGA/VGA plane grouping, latch-copy scroll, XOR cursor.
# This models the register logic, not a hardware emulator or DOS execution.
import random
r=random.Random(5)
for fg in range(16):
    for bg in range(16):
        for b in range(256):
            masks=[(fg&bg,255),(15&~(fg|bg),0),(bg&~fg,b),(fg&~bg,b^255)]
            planes=[None]*4
            for mask,data in masks:
                for p in range(4):
                    if mask&(1<<p):
                        assert planes[p] is None
                        planes[p]=data
            for bit in range(8):
                assert sum(((planes[p]>>bit)&1)<<p for p in range(4)) == (bg if b&(1<<bit) else fg)
print('PASS all 65,536 foreground/background/bitmap combinations')
for height in (350,480):
    vrows=height//8-5
    for d in (1,2,vrows//2,vrows-1):
        for down in (False,True):
            planes=[bytearray(r.randbytes(height*80)) for p in range(4)]
            orig=[p[:] for p in planes]
            count=vrows-d
            for i in range(count):
                row=count-1-i if down else i
                src=3+row+(0 if down else d)
                dst=3+row+(d if down else 0)
                for j in range(8):
                    a=(src*8+j)*80; b=(dst*8+j)*80
                    for p in planes:p[b:b+79]=p[a:a+79]
            for p,o in zip(planes,orig):
                for y in range(height):
                    assert p[y*80+79]==o[y*80+79]
                    lo=(3+(d if down else 0))*8
                    hi=lo+count*8
                    sy=y+(-d if down else d)*8 if lo<=y<hi else y
                    assert p[y*80:y*80+79]==o[sy*80:sy*80+79]
    for _ in range(100):
        before=[r.randrange(256) for _ in range(4)]; mask=r.randrange(256)
        assert [((x^mask)^mask) for x in before]==before
print('PASS EGA/VGA four-plane scroll, both directions, fixed chrome/scrollbar and XOR restore')
