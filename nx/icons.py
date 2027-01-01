"""Draw original 64-pixel hbmenu emblems. Only regeneration needs Pillow."""
from pathlib import Path
from PIL import Image, ImageDraw


def emblem(expanded):
    sky = (['151439','393277','295ba1','179ac0','40e4e6','cefff0'] if expanded else
           ['320f32','711c38','be3432','f56821','ffb331','fff58e'])
    ink, shadow, stone, edge = '0b0c1e','202039','393955','62607b'
    im = Image.new('RGB',(64,64),'#'+ink)
    draw = ImageDraw.Draw(im)

    def rect(x,y,r,b,c):
        draw.rectangle((x,y,r,b),'#'+c)

    def poly(points,c):
        draw.polygon(points,'#'+c)

    # Masonry, with a stepped vault and a bright inner rim.
    for row in range(10):
        for i in range(-1,6):
            x,y = i*13 + row%2*6,row*7
            rect(x,y,x+11,y+5,shadow)
            rect(x,y,x+10,y,stone)
    for y in range(59):
        x = [28,24,21,19,17,15,14,13,12,11,11,10,10,10,9][min(y//2,14)]
        rect(x-3,y,66-x,y,ink)
        rect(x,y,63-x,y,stone if y%7 else shadow)
        if y>=7:
            w = [3,7,10,12,13,15,16,16,17][min((y-7)//2,8)]
            rect(31-w,y,32+w,y,sky[3])
            rect(32-w,y,31+w,y,sky[min(5,(y-7)//9)])
    for x in (8,44):
        for y in (23,51):
            rect(x,y,x+11,y+4,ink)
            rect(x,y,x+11,y,edge)
            rect(x+1,y+1,x+10,y+2,stone)
    for y in range(55,64):
        rect(0,y,63,y,ink if y%3 else shadow)
        if y%3 == 1:
            rect(y-28,y,94-y,y,sky[3])
    for x,y in [(19,28),(25,17),(39,41),(46,33),(28,48),(21,39)]:
        rect(x,y,x+1,y+1,sky[5])

    # Broad sword, local coordinates along and across the blade.
    def sword(points,c):
        poly([(18+t+d,45-t+d) for t,d in points],c)

    sword([(-10,-3),(1,-3),(28,-5),(37,0),(28,5),(1,3),(-10,3)],ink)
    sword([(1,-2),(28,-4),(35,0),(28,4),(1,2)],'faffff')
    sword([(1,0),(35,0),(28,4),(1,2)],'85b4da')
    sword([(1,2),(28,3),(35,0),(28,4),(1,2)],'46638d')
    sword([(3,0),(28,0),(3,1)],'45638a')
    sword([(-10,-1),(0,-1),(0,1),(-10,1)],'ab4626')
    for t in (-8,-5):
        sword([(t,-1),(t+1,-1),(t,1),(t-1,1)],'ffae3c')
    for sign in (-1,1):
        sword([(t,d*sign) for t,d in [(-3,0),(-2,9),(3,12),(3,7),(2,0)]],ink)
        sword([(t,d*sign) for t,d in [(-2,0),(-1,9),(2,10),(1,7),(1,0)]],'cd5720')
        sword([(t,d*sign) for t,d in [(0,0),(0,8),(2,10),(1,7),(1,0)]],'ffdb58')
    for x,y,r in [(18,45,5),(8,55,4)]:
        for c in [ink,'ffb32d','fff09a',sky[1],sky[4]]:
            if r>0:
                poly([(x-r,y),(x,y-r),(x+r,y),(x,y+r)],c)
                r-=1
    for x,y in ([(41,14),(49,10)] if expanded else [(46,13)]):
        rect(x-3,y,x+3,y,'fffce3')
        rect(x,y-3,x,y+3,'fffce3')
    return im.resize((256,256),Image.Resampling.NEAREST)


if __name__ == '__main__':
    for app in ('drod','drod-expanded'):
        emblem(app=='drod-expanded').save(Path(__file__).with_name(app+'.jpg'),
                                         quality=97,subsampling=0,progressive=False)
