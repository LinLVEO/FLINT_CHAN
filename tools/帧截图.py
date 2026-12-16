                      
                                                      
 
                                                  
                                                    
                                        
                                       
 
                                                                                
import sys, re, os
from PIL import Image, ImageDraw, ImageFont

                                      
PALETTE = [
    (12, 12, 12), (197, 15, 31), (19, 161, 14), (193, 156, 0),
    (0, 55, 218), (136, 23, 152), (58, 150, 221), (204, 204, 204),
    (118, 118, 118), (231, 72, 86), (22, 198, 12), (249, 241, 165),
    (59, 120, 255), (180, 0, 158), (97, 214, 214), (242, 242, 242),
]

def parse_ansi(data: bytes, cols: int, rows: int):
    """把 ANSI 字节流重放成网格：cells[y][x] = (char, fg, bg)；宽字符第二格 char=''"""
    cells = [[(' ', 7, 0) for _ in range(cols)] for _ in range(rows)]
    x = y = 0
    fg, bg = 7, 0
    i = 0
    n = len(data)
    while i < n:
        b = data[i]
        if b == 0x1B and i + 1 < n and data[i + 1] == 0x5B:             
            j = i + 2
            while j < n and not (0x40 <= data[j] <= 0x7E):
                j += 1
            if j >= n:
                break
            body = data[i + 2:j].decode('ascii', 'ignore')
            final = chr(data[j])
            i = j + 1
            if final == 'H' or final == 'f':
                parts = body.split(';') if body else []
                ry = int(parts[0]) if len(parts) > 0 and parts[0] else 1
                rx = int(parts[1]) if len(parts) > 1 and parts[1] else 1
                y, x = ry - 1, rx - 1
            elif final == 'm':
                if body == '' or body == '0':
                    fg, bg = 7, 0
                else:
                    for p in body.split(';'):
                        if not p:
                            continue
                        v = int(p)
                        if 30 <= v <= 37:
                            fg = v - 30
                        elif 90 <= v <= 97:
                            fg = v - 90 + 8
                        elif 40 <= v <= 47:
                            bg = v - 40
                        elif 100 <= v <= 107:
                            bg = v - 100 + 8
                        elif v == 39:
                            fg = 7
                        elif v == 49:
                            bg = 0
            elif final == 'J':
                cells = [[(' ', fg, bg) for _ in range(cols)] for _ in range(rows)]
            elif final == 'K':
                for xx in range(max(x, 0), cols):
                    if 0 <= y < rows:
                        cells[y][xx] = (' ', fg, bg)
            continue
        i += 1
                      
        if b < 0x80:
            ch = chr(b)
            w = 1 if ch != '\n' else 0
        elif b < 0xE0:
            if i < n:
                ch = bytes([b, data[i]]).decode('utf-8', 'replace'); i += 1
            else:
                ch = '?'
            w = 1
        elif b < 0xF0:
            ch = bytes(data[i-1:i+2]).decode('utf-8', 'replace'); i += 2
            w = 2
        else:
            ch = bytes(data[i-1:i+3]).decode('utf-8', 'replace'); i += 3
            w = 2
        if ch == '\n':
            y += 1; x = 0
            continue
        if ch == '\r':
            x = 0
            continue
        if 0 <= y < rows and 0 <= x < cols:
            cells[y][x] = (ch, fg, bg)
            if w == 2 and x + 1 < cols:
                cells[y][x + 1] = ('', fg, bg)
        x += w
    return cells


def render(cells, cols, rows, cw, ch_, font_ascii, font_cjk):
    W, H = cols * cw, rows * ch_
    img = Image.new('RGB', (W, H), PALETTE[0])
    d = ImageDraw.Draw(img)
                                                
                                                     
    for yy in range(rows):
        for xx in range(cols):
            c, fg, bg = cells[yy][xx]
            d.rectangle([xx*cw, yy*ch_, xx*cw+cw-1, yy*ch_+ch_-1], fill=PALETTE[bg])
              
    for yy in range(rows):
        for xx in range(cols):
            c, fg, bg = cells[yy][xx]
            if c == '' or not c.strip():
                continue
            f = font_cjk if ord(c) > 0x7F else font_ascii
            d.text((xx*cw, yy*ch_), c, font=f, fill=PALETTE[fg])
    return img


def main():
    args = [a for a in sys.argv[1:]]
    if len(args) < 2:
        print("用法: python 帧截图.py <frame.txt> <out.png> [--cols N] [--rows M] [--scale S]")
        return 2
    src, dst = args[0], args[1]
    cols, rows, scale = 100, 30, 2
    i = 2
    while i + 1 < len(args):
        if args[i] == '--cols': cols = int(args[i+1])
        elif args[i] == '--rows': rows = int(args[i+1])
        elif args[i] == '--scale': scale = int(args[i+1])
        i += 2

    with open(src, 'rb') as f:
        data = f.read()
    cells = parse_ansi(data, cols, rows)

    base = 10 * scale
    font_ascii = ImageFont.truetype("C:/Windows/Fonts/consola.ttf", base)
                                                        
    cw = max(1, int(round(font_ascii.getlength("M"))))
    ch_ = int(round(base * 1.25))
                                                     
    font_cjk = ImageFont.truetype("C:/Windows/Fonts/simsun.ttc", max(8, 2 * cw))

                                                        
                                  
    last_y = -1
    for yy in range(rows):
        if any(c[0].strip() for c in cells[yy]):
            last_y = yy
    last_x = -1
    for yy in range(rows):
        for xx in range(cols):
            if cells[yy][xx][0].strip():
                if xx > last_x:
                    last_x = xx
    if last_y < 0:
        last_y = rows - 1
    if last_x < 0:
        last_x = cols - 1
    cells = [row[:last_x + 1] for row in cells[:last_y + 1]]
    cols, rows = last_x + 1, last_y + 1
    img = render(cells, cols, rows, cw, ch_, font_ascii, font_cjk)
    img.save(dst)
    print(f"OK {dst}  {img.width}x{img.height}  非空格子 {sum(1 for r in cells for c in r if c[0].strip())}")
    return 0


if __name__ == '__main__':
    sys.exit(main())
