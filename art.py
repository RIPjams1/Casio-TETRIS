from PIL import Image, ImageDraw, ImageFont
with open("build/font.h","w") as out:
    print("static const unsigned char glyph[3][95][14]={",file=out)
    for style in ("-Bold","","-BoldOblique"):
        font=ImageFont.truetype("DejaVuSansMono"+style+".ttf",13)
        print("{",file=out)
        for c in range(32,127):
            im=Image.new("L",(8,14))
            ImageDraw.Draw(im).text((0,-1),chr(c),font=font,fill=255)
            print("{"+",".join(str(sum((im.getpixel((x,y))>84)<<x for x in range(8))) for y in range(14))+"},",file=out)
        print("},",file=out)
    print("};",file=out)
for focus in (False,True):
    im=Image.new("RGB",(92,64),"#50efd5" if focus else "white")
    d=ImageDraw.Draw(im)
    d.rounded_rectangle((3,2,88,61),10,"#101c38")
    for x,y,k in [(1,0,0),(2,0,0),(2,1,0),(3,1,0),(0,1,1),(0,2,1),(1,2,1),(2,2,2),(3,2,2),(4,2,2)]:
        a,b=19+11*x,6+11*y
        d.rectangle((a,b,a+9,b+9),["#50efd5","#ffa261","#9189ff"][k])
        d.line((a+1,b+1,a+8,b+1),"white")
    d.text((46,50),"Casio Tetris",font=ImageFont.truetype("DejaVuSans-Bold.ttf",11),anchor="mm",fill="white")
    im.save("build/focus.bmp" if focus else "build/icon.bmp")
