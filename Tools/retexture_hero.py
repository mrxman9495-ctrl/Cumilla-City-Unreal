#!/usr/bin/env python3
"""Retexture the CC0 Quaternius hero GLB body texture into the CUMILLA CITY
look: black XENO hoodie (white X + XENO on the back), black cargo pants,
white sneakers, warmer Bangladeshi skin tone on head/hands.

Method: parse the GLB, take the body base-colour image, then repaint each
body triangle in UV space with a colour chosen from its 3D position
(height / front-back / left-right). Head and hands keep the original
painting, tinted warmer. Output is a 1024px PNG for Mali phones; import it
in Unreal as the body material base colour (normal/roughness unchanged).
Original model: Quaternius, CC0. This script + output are original XENO work.
"""
import json, struct, os, sys
import numpy as np
from PIL import Image, ImageDraw

ROOT = os.path.expanduser("~/workspace/cumilla-city-unreal")
GLB = os.path.join(ROOT, "Content/Models/CumillaHero_Quaternius_human_male_CC0.glb")
OUT = os.path.join(ROOT, "Content/Models/Textures/T_Hero_XenoHoodie_BaseColor.png")
PREVIEW = os.path.join(ROOT, "Content/Models/Textures/T_Hero_XenoHoodie_Preview.png")

def load_glb(path):
    d = open(path, 'rb').read()
    assert d[:4] == b'glTF'
    ln = struct.unpack('<I', d[12:16])[0]
    gltf = json.loads(d[20:20+ln]); off = 20+ln
    bln = struct.unpack('<I', d[off:off+4])[0]
    return gltf, d[off+8:off+8+bln]

def acc(gltf, buf, i):
    a = gltf['accessors'][i]; bv = gltf['bufferViews'][a['bufferView']]
    comp = {5126:('f',4),5123:('H',2),5125:('I',4),5121:('B',1)}[a['componentType']]
    n = {'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]
    start = bv.get('byteOffset',0)+a.get('byteOffset',0)
    stride = bv.get('byteStride', comp[1]*n)
    return np.array([struct.unpack_from('<'+comp[0]*n, buf, start+r*stride)
                     for r in range(a['count'])], dtype=float)

HOODIE=(17,17,21); HOODIE_HI=(23,23,29); CARGO=(26,27,32); CARGO_POCKET=(40,42,50)
WHITE=(238,238,240); SOLE=(40,40,44); SKIN_TINT=(0.82,0.62,0.48)

def region_color(c):
    """c = triangle centroid (x right, y up, z front+). None = keep original."""
    x,y,z = c
    ax = abs(x)
    if y > 1.52:                      # head / neck: keep, tinted later
        return None
    if ax > 0.74 and 1.28 < y < 1.58: # hands: keep skin
        return None
    if y < 0.035:
        return SOLE                   # sneaker sole
    if y < 0.13:
        return WHITE                  # white sneakers
    if y < 0.98:                      # cargo pants
        if 0.52 < y < 0.72 and ax > 0.13 and abs(z) < 0.09:
            return CARGO_POCKET       # side cargo pockets
        return CARGO
    # torso + sleeves = hoodie; white X on the back (z<0)
    if z < -0.055 and ax < 0.24 and 1.06 < y < 1.50:
        # X strokes: two diagonals in (x,y)
        t = (y-1.06)/0.44            # 0 bottom .. 1 top
        for target in (0.20*(t-0.5)*2, -0.20*(t-0.5)*2):
            if abs(x-target) < 0.038:
                return WHITE
        if 1.00 < y < 1.06 and ax < 0.16:
            return WHITE              # XENO band under the X
    # subtle vertical shading so cloth is not flat
    return HOODIE_HI if (int(y*40) % 2 == 0) else HOODIE

def main():
    gltf, buf = load_glb(GLB)
    # body material base colour image (material MI_Superhero_Male)
    img_idx = None
    for m in gltf['materials']:
        if m.get('name') == 'MI_Superhero_Male':
            tex = m['pbrMetallicRoughness']['baseColorTexture']['index']
            img_idx = gltf['textures'][tex]['source']
    im = gltf['images'][img_idx]; bv = gltf['bufferViews'][im['bufferView']]
    raw = buf[bv.get('byteOffset',0):bv.get('byteOffset',0)+bv['byteLength']]
    open('/tmp/_hero_body.png','wb').write(raw)
    base = Image.open('/tmp/_hero_body.png').convert('RGB')
    W,H = base.size
    # warm skin tint over whole original first (head/hands show through)
    tint = Image.new('RGB',(W,H),tuple(int(255*v) for v in SKIN_TINT))
    img = Image.blend(base, Image.blend(base,tint,0.55), 0.45)
    dr = ImageDraw.Draw(img)
    body = [m for m in gltf['meshes'] if m.get('name','').startswith('Sphere')][0]
    prim = body['primitives'][0]
    pos = acc(gltf,buf,prim['attributes']['POSITION'])
    uv  = acc(gltf,buf,prim['attributes']['TEXCOORD_0'])
    idx = acc(gltf,buf,prim['indices']).flatten().astype(int)
    painted = kept = 0
    tris = []
    for t in range(0,len(idx)-2,3):
        ids = idx[t:t+3]; c = pos[ids].mean(0)
        col = region_color(c)
        tris.append((c,pos[ids],col))
        if col is None:
            kept += 1; continue
        pts = [(uv[i][0]*W, uv[i][1]*H) for i in ids]
        dr.polygon(pts, fill=col)
        painted += 1
    img.resize((1024,1024), Image.LANCZOS).save(OUT)
    print(f"painted {painted} tris, kept skin {kept}, wrote {OUT}")
    # front/back preview from region colours (painter, flat)
    for name,front in (('front',True),('back',False)):
        W2,H2 = 520,760
        pv = Image.new('RGB',(W2,H2),(24,28,38)); pd = ImageDraw.Draw(pv)
        def proj(p):
            px = (p[0]+0.95)/1.9*(W2-40)+20
            if not front: px = W2-px
            return (px, H2-20-(p[1]/1.85)*(H2-40))
        for c,p,col in sorted(tris,key=lambda r:r[0][2] if front else -r[0][2]):
            fill = col if col else (176,124,92)
            pd.polygon([proj(q) for q in p],fill=fill)
        pv.save(PREVIEW.replace('Preview',f'Preview_{name}'))
    print("previews written")

if __name__ == '__main__':
    main()
