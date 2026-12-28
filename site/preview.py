"""Web rendering of the 1.5.2 menu. The vendor logo is omitted."""
from math import pi,cos,sin,exp
def wave():
    # Same wave geometry as art.py. Reduce the point count for small displays.
    lines=[]
    for j in range(0,35,2):
        v=j/34
        coords=[]
        for x in range(0,751,6):
            u=x/750
            def peak(c,w):return exp(-((u-c)/w)**2)
            h=((110+24*cos(10*u+v*3))*peak(.62-.22*v,.16)+82*peak(.30+.22*v,.12)
               +42*peak(.82,.08)+9*sin(31*u+v*5))*(1-v*v)
            y=793+v*100-sin(pi*u)**.85*h
            coords.append(f'{139+x},{round(y)}')
        lines.append(f'<polyline points="{" ".join(coords)}" stroke-opacity="{1-.9*v:.2f}"/>')
    return '<g fill="none" stroke="#ff1939" stroke-width="3">'+''.join(lines)+'</g>'

def preview():
    out=['''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1920 1080" fill="#fafafa" font-family="Segoe UI,Arial,Microsoft YaHei,Meiryo,sans-serif" font-size="30">
<rect width="1920" height="1080" fill="#070707"/>
<text x="136" y="113" letter-spacing="10" font-weight="600">ZEPHYRUS</text>
<g fill="#a1a1a6" font-family="Consolas,monospace" font-size="28">
<text x="530" y="113">GX502GW   /   BIOS 308</text>
<text x="1180" y="113">GXBOOT / 1.5.2</text>
<text x="1480" y="113" fill="#ff3046">L</text>
</g>
<g style="cursor:pointer" font-size="27"><text data-previewlang="en" x="1530" y="113">EN</text><text data-previewlang="zh" x="1610" y="113">中文</text><text data-previewlang="ja" x="1700" y="113">日本語</text></g>
<path d="M136 174H1784M136 946H1784" stroke="#343438" stroke-width="3"/>
<g font-weight="600" font-size="36"><text x="140" y="285" data-k="offset"></text><text x="995" y="285" data-k="profile"></text></g>
<text x="1780" y="285" font-size="25" text-anchor="end" fill="#aaaab0">WINDOWS 11   /   NVMe</text>
<text x="140" y="360" fill="#ff3046" font-size="27" data-k="domains"></text>
<text id="voltage" x="132" y="521" font-weight="300" font-size="146" letter-spacing="-6">−49.80</text>
<text x="607" y="518" font-size="49" fill="#ff3046">mV</text>
<text x="140" y="588" fill="#a1a1a6">Intel® Core™ i7-9750H</text>''',wave()]
    for i,mv in enumerate(['0.00','−30.27','−49.80','−59.57']):
        out.append(f'''<g transform="translate(993 {334+116*i})" data-slot="{i}" style="cursor:pointer">
<rect width="793" height="98" rx="14" stroke="#27272b" stroke-width="3" fill="#111112"/>
<circle cx="52" cy="49" r="19" fill="none" stroke="#a1a1a6" stroke-width="3"/>
<g id="active{i}" opacity="{int(i==2)}">
<rect width="793" height="98" rx="14" stroke="#ff3046" stroke-width="3" fill="#210a0e"/>
<circle cx="52" cy="49" r="19" fill="none" stroke="#ff3046" stroke-width="3"/>
<circle cx="52" cy="49" r="10" fill="#ff3046"/></g>
<text x="98" y="60" fill="#b1b1b8" font-family="Consolas,monospace" font-size="26">0{i}</text>
<text id="slot{i}" x="175" y="60" font-size="32"></text>
<text x="745" y="60" text-anchor="end" fill="{'#ff996a' if i==3 else '#fafafa'}" font-weight="600" font-size="34">{mv} mV</text></g>''')
    out.append('''<text x="997" y="873" data-k="paused" font-size="28"></text>
<text x="1780" y="873" data-k="manager" text-anchor="end" fill="#a1a1a6" font-size="26"></text>
<path d="M998 904H1780" stroke="#333338" stroke-width="6"/>
<text id="hint" x="137" y="1015" fill="#c1c1c9" font-size="27"></text>
</svg>''')
    return ''.join(out)
