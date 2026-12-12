import sys, os, glob, math
from PIL import Image, ImageDraw, ImageFont
S = 2
cache = {}
def img(path):
    if path not in cache: cache[path] = Image.open(path).convert("RGBA")
    return cache[path]
def light(w, h):
    key=('light',w,h)
    if key in cache: return cache[key]
    im = Image.new("RGBA",(w,h))
    px = im.load(); r=w/2
    for y in range(h):
        for x in range(w):
            d=math.hypot((x+.5-r)/r,(y+.5-r)/r); a=min(1,max(0,(d-.25)/.75)); a=a*a*(3-2*a)
            px[x,y]=(4,2,12,int(a*255))
    cache[key]=im; return im
def render(trace, out):
    canvas = Image.new("RGBA", (480*S, 270*S), (0,0,0,255))
    for line in open(trace, encoding="utf-8"):
        p = line.rstrip("\n").split(" ")
        if p[0]=="clear":
            canvas.paste(tuple(map(int,p[1:4]))+(255,), (0,0,480*S,270*S))
        elif p[0] in ("fill","rect"):
            x,y,w,h,r,g,b,a = map(int,p[1:9])
            if w<=0 or h<=0: continue
            layer = Image.new("RGBA", canvas.size, (0,0,0,0)); d = ImageDraw.Draw(layer)
            box=[x*S,y*S,(x+w)*S-1,(y+h)*S-1]
            if p[0]=="fill": d.rectangle(box, fill=(r,g,b,a))
            else: d.rectangle(box, outline=(r,g,b,a), width=S)
            canvas.alpha_composite(layer)
        elif p[0]=="copy":
            sx,sy,sw,sh = map(int,p[1:5]); dx,dy,dw,dh = map(float,p[5:9]); ang=float(p[9]); flip=int(p[10])
            mr,mg,mb,ma = map(int,p[11:15]); tag=" ".join(p[15:])
            if dw<=0 or dh<=0: continue
            if tag.startswith("img:"):
                src = img(tag[4:]).crop((sx,sy,sx+sw,sy+sh))
                src = src.resize((max(1,round(dw*S)),max(1,round(dh*S))), Image.NEAREST)
            elif tag.startswith("text|"):
                _,font,size,col,text = tag.split("|",4)
                fnt = ImageFont.truetype(font, max(6,round(int(size)/3*S)))
                col=tuple(map(int,col.split(",")))
                src = Image.new("RGBA",(int(dw*S)+60,int(dh*S)+10),(0,0,0,0))
                ImageDraw.Draw(src).text((0,0),text,font=fnt,fill=col+(255,))
            elif tag.startswith("surface:"):
                w,h = map(int,tag[8:].split("x"))
                src = light(w,h).resize((round(dw*S),round(dh*S)))
            else:
                continue
            if flip&1: src = src.transpose(Image.FLIP_LEFT_RIGHT)
            if (mr,mg,mb,ma)!=(255,255,255,255):
                r,g,b,a = src.split()
                r=r.point(lambda v:v*mr//255); g=g.point(lambda v:v*mg//255); b=b.point(lambda v:v*mb//255); a=a.point(lambda v:v*ma//255)
                src=Image.merge("RGBA",(r,g,b,a))
            if ang:
                cx,cy = dx*S+src.width/2, dy*S+src.height/2
                src = src.rotate(-ang, expand=True, resample=Image.NEAREST)
                pos=(round(cx-src.width/2), round(cy-src.height/2))
            else:
                pos=(round(dx*S), round(dy*S))
            layer = Image.new("RGBA", canvas.size, (0,0,0,0)); layer.paste(src,pos)
            canvas.alpha_composite(layer)
    canvas.convert("RGB").save(out)
for t in sorted(glob.glob(sys.argv[1]+"/*.txt")):
    render(t, t.replace(".txt",".png")); print("render", t)
