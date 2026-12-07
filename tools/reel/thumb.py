from PIL import Image, ImageDraw, ImageFont, ImageFilter
TG="/usr/share/texmf/fonts/opentype/public/tex-gyre/"
def F(s,b=True): return ImageFont.truetype(TG+("texgyreheros-bold.otf" if b else "texgyreheros-regular.otf"), s)
OR,BL,TXT,DIM=(255,138,61),(90,169,255),(240,242,246),(150,156,168)
full=Image.open('out2/frames/0100.jpg').convert('RGB')     # ALL
zoom=Image.open('out2/frames/0400.jpg').convert('RGB')     # OSC gezoomt
# OSC-Bereich in der Gesamtansicht (Design 40,178,782,304; Leiste 30 px oben)
osc=(40,178+30,40+782,178+30+304)
def bgimg(w,h):
    im=Image.new('RGB',(w,h)); d=ImageDraw.Draw(im)
    for y in range(h):
        c=int(12+14*(1-y/h)); d.line([(0,y),(w,y)],fill=(c,c+1,c+5))
    return im
def shadow(im,box,r=18):
    x0,y0,x1,y1=box; s=Image.new('RGBA',im.size,(0,0,0,0)); ImageDraw.Draw(s).rounded_rectangle([x0,y0+14,x1,y1+14],r,fill=(0,0,0,210))
    im.paste(s.filter(ImageFilter.GaussianBlur(24)),(0,0),s.filter(ImageFilter.GaussianBlur(24)))
def paste_round(im,src,xy,r=14):
    m=Image.new('L',src.size,0); ImageDraw.Draw(m).rounded_rectangle([0,0,src.width-1,src.height-1],r,fill=255); im.paste(src,xy,m)
def ctext(d,W,y,t,f,fill):
    w=d.textlength(t,font=f); d.text(((W-w)/2,y),t,font=f,fill=fill)

def make(W,H,fw,fy,zw,zy,title_y,big_y,landscape=False):
    im=bgimg(W,H)
    sc=fw/full.width; fh=int(full.height*sc); fx=(W-fw)//2
    f=full.resize((fw,fh),Image.LANCZOS)
    # Zoom-Ausschnitt aus dem gezoomten Bild (Bereich unter der Leiste, ohne Tastatur)
    zc=zoom.crop((100,30,2100,800)); zh=int(zc.height*zw/zc.width); zx=(W-zw)//2 if not landscape else W-zw-50
    if landscape: fx=50
    z=zc.resize((zw,zh),Image.LANCZOS)
    shadow(im,(fx,fy,fx+fw,fy+fh)); paste_round(im,f,(fx,fy))
    d=ImageDraw.Draw(im,'RGBA')
    bx=[fx+osc[0]*sc,fy+osc[1]*sc,fx+osc[2]*sc,fy+osc[3]*sc]
    # Verbindungslinien Lupe
    poly=[(bx[0],bx[3]),(bx[2],bx[3]),(zx+zw,zy),(zx,zy)] if not landscape else [(bx[2],bx[1]),(bx[2],bx[3]),(zx,zy+zh),(zx,zy)]
    d.polygon(poly,fill=BL+(45,))
    shadow(im,(zx,zy,zx+zw,zy+zh)); d=ImageDraw.Draw(im,'RGBA')
    paste_round(im,z,(zx,zy)); d=ImageDraw.Draw(im,'RGBA')
    d.rounded_rectangle([zx-3,zy-3,zx+zw+3,zy+zh+3],16,outline=BL,width=6)
    d.rounded_rectangle(bx,6,outline=BL,width=5)
    return im,d

# Hochformat (Shorts / Reels)
W,H=1080,1920
im,d=make(W,H,1000,520,1020,1000,0,0)
ctext(d,W,150,"THE ONE",F(170),OR); ctext(d,W,340,"v2.6  ·  free synth plugin",F(50,False),TXT)
ctext(d,W,1440,"ZOOM IN",F(190),TXT); ctext(d,W,1660,"made for small screens",F(62,False),BL)
im.save('The-One-2.6-Thumbnail-Portrait.jpg',quality=93)
# Querformat (YouTube 16:9)
W,H=1280,720
im,d=make(W,H,560,300,620,250,0,0,landscape=True)
d.text((50,48),"THE ONE",font=F(120),fill=OR); d.text((56,178),"v2.6",font=F(56),fill=TXT)
d.text((690,60),"ZOOM IN",font=F(110),fill=TXT); d.text((694,180),"made for small screens",font=F(40,False),fill=BL)
im.save('The-One-2.6-Thumbnail-16x9.jpg',quality=93)
