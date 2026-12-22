"""Regenerate the optional packed font resource with Pillow and the three OFL fonts.
Pass the paths of Inter Bold, Barlow Condensed Bold and Noto Sans CJK Bold (TTC).
The atlas is shipped so running or building the game doesn't need these tools.
"""
import struct
import sys
import zlib
from PIL import Image, ImageFont, ImageDraw

latin = ''.join(chr(i) for i in range(32, 127))
jp = ''.join(dict.fromkeys('風走屋桜港湾高速道路峠東京駅前西北南東山夜光海岸空花見富士温泉旅館横丁坂寿司車修理店中央区急行茶日本町食堂電気市場青葉紅朝日出入出口新都ラーメンカゼドライブホテルガレージスピードタイヤストアモータレースレンタルコーヒーゲームセンタースカイラインエアロパーツ酒大漁祭焼肉雷神特急交番橋公園水海浜商会銀行鮮魚太陽百貨赤松白雪黒金銀緑'))
size = 1536
atlas = Image.new("L", (size,size))
draw = ImageDraw.Draw(atlas)
entries = []
x, y, row = 10, 10, 0
for i, (path,px,chars) in enumerate(zip(sys.argv[1:], [34, 96, 52], [latin,latin,jp])):
    font = ImageFont.truetype(path, px)
    cap = -font.getbbox('H' if i<2 else '日',anchor='ls')[1]
    for ch in chars:
        l,t,r,b = font.getbbox(ch, anchor='ls')
        w,h = r-l, b-t
        if x+w+6 > size:
            x, y, row = 10,y+row+8,0
        assert y+h+6 < size
        draw.text((x-l,y-t),ch,255,font=font,anchor='ls')
        entries.append(struct.pack('<I9h', ord(ch)+65536*i, x,y,w,h,l,t+cap,round(font.getlength(ch)*16),cap,0))
        x += w+8
        row = max(row,h)
assert len(sys.argv)==4
atlas.paste(255,(0,0,8,8))
with open('assets/type.bin','wb') as f:
    f.write(struct.pack('<I', len(entries)))
    f.write(b''.join(entries))
    f.write(zlib.compress(atlas.tobytes(),9))
