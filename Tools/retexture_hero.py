#!/usr/bin/env python3
"""Retexture the CC0 Quaternius hero into the CUMILLA CITY look, v2 realistic.

Black XENO hoodie (big white X + XENO on the back, hood, zipper, drawstrings,
kangaroo pocket, ribbed hem/cuffs, fabric weave + fold shading), black cargo
pants (side pockets with flaps + stitching, seams, knee folds), white sneakers
(toe cap, laces, sole stripe), hair, subtle face detail and skin variation.

Method: barycentric rasterisation in UV space; every texel colour is a
procedural function of its interpolated 3D position, so seams/folds follow
the body. Texture-only: mesh, rig and animations are unchanged.
Original model: Quaternius, CC0. This script + output are original XENO work.
"""
import json, struct, os
import numpy as np
from PIL import Image

ROOT = os.path.expanduser("~/workspace/cumilla-city-unreal")
GLB = os.path.join(ROOT, "Content/Models/CumillaHero_Quaternius_human_male_CC0.glb")
OUT = os.path.join(ROOT, "Content/Models/Textures/T_Hero_XenoHoodie_BaseColor.png")
PREVIEW = os.path.join(ROOT, "Content/Models/Textures/T_Hero_XenoHoodie_Preview.png")
TEX = 2048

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

# 3x5 bitmap font for the XENO back print
FONT = {
 'X': ["101","101","010","101","101"],
 'E': ["111","100","110","100","111"],
 'N': ["101","111","111","101","101"],
 'O': ["010","101","101","101","010"],
}
def xeno_text(x, y):
    """True where (x,y) is inside the XENO letters under the back X."""
    word = "XENO"; w, h, gap = 0.052, 0.062, 0.014
    total = len(word)*w + (len(word)-1)*gap
    lx, ly = -x + total/2, (y - 0.995) / h   # mirrored x: reads correctly from behind
    inside = (lx >= 0) & (lx < total) & (ly >= 0) & (ly < 1)
    col = np.floor(lx / (w+gap)).astype(int)
    fx = (lx - col*(w+gap)) / w
    row = np.floor((1-ly)*5).astype(int); cx = np.floor(fx*3).astype(int)
    out = np.zeros(np.shape(x), bool)
    for i, ch in enumerate(word):
        m = inside & (col == i) & (fx < 1)
        if m.any():
            grid = np.array([[c == '1' for c in r] for r in FONT[ch]])
            out |= m & grid[np.clip(row,0,4), np.clip(cx,0,2)]
    return out

def shade(base, f):
    return np.clip(np.asarray(base, float)[None, :] * f[:, None], 0, 255)

def colour_at(p):
    """p: (N,3) positions x right, y up, z front+. Returns (N,3) RGB 0-255."""
    x, y, z = p[:,0], p[:,1], p[:,2]
    ax = np.abs(x)
    col = np.zeros((len(p), 3))
    # deterministic fine noise for fabric/skin grain
    grain = 0.94 + 0.06*np.sin(x*613.0 + y*389.0) * np.sin(z*521.0 - y*271.0)
    weave = 0.96 + 0.04*np.sin((x+z)*900.0) * np.sin(y*900.0)

    # ---------- skin: head, neck, hands ----------
    skin = ((y > 1.60) & (ax < 0.115)) | ((y > 1.52) & (y <= 1.60) & (ax < 0.065)) | ((ax > 0.72) & (y > 1.24) & (y < 1.60))
    if skin.any():
        tone = 0.92 + 0.10*np.clip((y-1.5)*2, 0, 1) + 0.04*np.sin(x*140+y*90)
        col[skin] = shade((168, 116, 82), tone[skin]*(0.97+0.03*grain[skin]))
        # hair: top + back of head, strand streaks, neat hairline
        hair = skin & (((y > 1.724 + 0.35*ax**2) & (z > 0.02) & ~((ax > 0.080) & (y < 1.715))) | ((y > 1.665) & (z <= 0.02))
                       | ((y > 1.685) & (ax > 0.072) & (z > 0.02)))  # top/back/sideburns
        if hair.any():
            strands = 0.75 + 0.45*np.abs(np.sin(x[hair]*260 + y[hair]*60))
            col[hair] = shade((24, 18, 15), strands)
        # Face detail, aligned to the model's own Eyes/Eyebrows meshes:
        # eyes y 1.684-1.714 (centres x +-0.034), brows y 1.695-1.725,
        # nose tip z-max at y ~1.65, mouth ~1.608, chin ~1.565.
        face = skin & (z > 0.030) & (y > 1.545) & (y < 1.745) & (ax < 0.095)
        if face.any():
            fx, fy, fz = x[face], y[face], z[face]
            fax = np.abs(fx)
            c = col[face]
            def ellipse(cx, cy, rx, ry):
                return ((fax-cx)/rx)**2 + ((fy-cy)/ry)**2 < 1
            # cheek / temple / jaw shading for form
            c[ellipse(0.052, 1.645, 0.026, 0.030)] *= 0.94
            c[(fy < 1.585) & (fax > 0.030)] *= 0.92          # jaw shadow
            # eye sockets + eyelid crease (eyeball mesh sits on top)
            c[ellipse(0.034, 1.699, 0.021, 0.016)] *= 0.82
            lid = ellipse(0.034, 1.708, 0.018, 0.004)
            c[lid] *= 0.62
            under = ellipse(0.034, 1.686, 0.016, 0.004)
            c[under] *= 0.88
            # strong brows under the brow mesh, tapered
            brow = (np.abs(fy - (1.716 - 0.10*np.abs(fax-0.035))) < 0.0055) & \
                   (fax > 0.014) & (fax < 0.058)
            strands = 0.8 + 0.35*np.abs(np.sin(fx*700))
            c[brow] = shade((30, 21, 16), strands[brow])
            # nose: bridge highlight, side shadow, nostrils, tip
            bridge = (fax < 0.008) & (fy > 1.645) & (fy < 1.705)
            c[bridge] *= 1.10
            side = (fax > 0.011) & (fax < 0.020) & (fy > 1.630) & (fy < 1.690)
            c[side] *= 0.86
            nostril = ellipse(0.0100, 1.6455, 0.0032, 0.0019)
            c[nostril] *= 0.68
            c[ellipse(0.0, 1.652, 0.013, 0.010)] *= 1.06     # nose tip light
            # lips: upper darker, lower fuller, mouth line, corners
            upper = ellipse(0.0, 1.6125, 0.021, 0.0048)
            lower = ellipse(0.0, 1.6035, 0.018, 0.0052)
            c[upper] = (128, 72, 62); c[lower] = (152, 92, 78)
            mouth = (np.abs(fy-1.608) < 0.0011) & (fax < 0.019)
            c[mouth] *= 0.72
            # moustache + light beard/stubble on jaw and chin
            stubble_noise = np.abs(np.sin(fx*12731.7 + fy*9176.3)*43758.5) % 1 > 0.42
            moustache = (fy > 1.615) & (fy < 1.626) & (fax < 0.024) & stubble_noise
            beard = (((fy < 1.600) & (fy > 1.548) & (fax > 0.016)) |
                     ((fy < 1.582) & (fy > 1.548) & (fax <= 0.016))) & stubble_noise
            c[moustache | beard] *= 0.72
            # ears: rim light + inner shadow
            ear = (fax > 0.076) & (fy > 1.635) & (fy < 1.715) & (fz > -0.02)
            c[ear] *= 0.94
            inner = ear & (fax > 0.084) & (fy > 1.655) & (fy < 1.695)
            c[inner] *= 0.74
            col[face] = c

    # ---------- sneakers ----------
    shoe = (~skin) & (y < 0.13)
    if shoe.any():
        sx, sy, sz = x[shoe], y[shoe], z[shoe]
        c = shade((232, 232, 236), (0.88 + 0.18*np.clip(sz*4+0.5,0,1)) * grain[shoe])
        sole = sy < 0.032
        c[sole] = shade((38, 38, 44), grain[shoe][sole])
        stripe = (sy >= 0.032) & (sy < 0.045)
        c[stripe] = (150, 152, 160)                       # midsole stripe
        toe = (sz > 0.075) & (sy >= 0.045)
        c[toe] *= 0.90                                    # toe cap
        lace_zone = (sz > 0.01) & (sy > 0.055) & (sy < 0.125) & (np.abs(np.abs(sx)-0.085) < 0.045)
        laces = lace_zone & (np.sin(sy*420) > 0.25)
        c[laces] = (196, 198, 206)                        # lace bars
        heel = sz < -0.09
        c[heel] *= 0.86
        col[shoe] = c

    # ---------- cargo pants ----------
    cargo = (~skin) & (y >= 0.13) & (y < 0.985)
    if cargo.any():
        cx, cy, cz = x[cargo], y[cargo], z[cargo]; cax = np.abs(cx)
        folds = 0.90 + 0.10*np.sin(cx*95 + cy*14) + 0.05*np.sin(cy*160)
        knee = 1 - 0.16*np.exp(-((cy-0.52)**2)/0.0012)
        c = shade((30, 31, 38), folds*knee*weave[cargo])
        # side cargo pockets with flap
        pocket = (cy > 0.55) & (cy < 0.74) & (cax > 0.115) & (np.abs(cz) < 0.085)
        c[pocket] = shade((42, 44, 54), folds[pocket])
        flap = pocket & (cy > 0.685)
        c[flap] = shade((36, 38, 47), folds[flap])
        # stitching: dashed borders around pocket + outer seam + front pockets
        dash = np.sin(cy*520) > 0
        stitch = pocket & dash & ((np.abs(cy-0.565) < 0.006) | (np.abs(cy-0.685) < 0.006)
                                  | (np.abs(np.abs(cz)-0.078) < 0.006))
        front_pocket = (cz > 0.07) & (cy > 0.86) & (cy < 0.97) & \
                       (np.abs(cax - (0.05 + (0.97-cy)*0.55)) < 0.007) & dash
        fly = (cz > 0.09) & (np.abs(cx) < 0.006) & (cy > 0.80)
        cuff = cy < 0.175
        c[cuff] *= (0.82 + 0.18*np.abs(np.sin(cx[cuff]*420)))[:, None]  # ribbed ankle cuff
        c[stitch | front_pocket] = (118, 112, 96)
        c[fly] *= 0.6
        col[cargo] = c

    # ---------- hoodie: torso + sleeves ----------
    hood = (~skin) & (y >= 0.985)
    if hood.any():
        hx, hy, hz = x[hood], y[hood], z[hood]; hax = np.abs(hx)
        sleeve = hax > 0.20
        folds = np.where(sleeve,
                         0.90 + 0.10*np.sin(hx*70 + hy*22),      # sleeve creases
                         0.92 + 0.08*np.sin(hx*85 + hy*10))      # torso folds
        ao = 1 - 0.20*np.exp(-((hy-1.02)**2)/0.002) \
               - 0.14*np.exp(-((hax-0.21)**2)/0.001) * (hy > 1.3)  # waist/armpit AO
        c = shade((21, 21, 27), folds*ao*weave[hood])
        # ribbed hem + cuffs
        hem = (~sleeve) & (hy < 1.035)
        c[hem] = shade((17, 17, 22), (0.8 + 0.35*np.abs(np.sin(hx[hem]*430))) * folds[hem])
        cuff = sleeve & (hax > 0.665)
        c[cuff] = shade((17, 17, 22), (0.8 + 0.35*np.abs(np.sin(hy[cuff]*430))) * folds[cuff])
        # hood resting on the back of the neck/shoulders
        hood_lump = (hz < -0.045) & (hy > 1.40) & (hax < 0.17)
        c[hood_lump] = shade((27, 27, 34), folds[hood_lump])
        hood_edge = hood_lump & (np.abs(hy - 1.425) < 0.010)
        c[hood_edge] *= 0.55
        # front zipper with teeth + drawstrings
        zipper = (hz > 0.075) & (hax < 0.008) & (hy > 1.03) & (hy < 1.52)
        c[zipper] = np.where((np.sin(hy[zipper]*700) > 0)[:, None],
                             (105, 108, 118), (52, 54, 62))
        strings = (hz > 0.07) & (np.abs(hax-0.034) < 0.0035) & (hy > 1.30) & (hy < 1.47)
        c[strings] = (140, 142, 150)
        tips = strings & (hy < 1.325)
        c[tips] = (90, 92, 100)
        # kangaroo pocket: trapezoid seam + stitching on the front
        kp_y = (hy > 1.045) & (hy < 1.175)
        kp_half = 0.085 + (hy-1.045)*0.45
        kp = kp_y & (hz > 0.06) & (hax < kp_half)
        c[kp] = shade((25, 25, 32), folds[kp])
        kp_edge = kp & ((np.abs(hax-kp_half) < 0.007) | (np.abs(hy-1.055) < 0.007))
        c[kp_edge & (np.sin(hx*520 + hy*520) > 0)] = (110, 104, 90)
        # shoulder seams
        seam = sleeve & (np.abs(hax-0.235) < 0.007) & (hy > 1.34)
        c[seam] *= 0.55
        # big white X + XENO on the back, slight fabric grain so it sits in cloth
        back = hz < -0.05
        t = (hy - 1.075) / 0.42
        xprint = back & (hy > 1.075) & (hy < 1.495) & \
                 ((np.abs(hx - 0.185*(2*t-1)) < 0.040) |
                  (np.abs(hx + 0.185*(2*t-1)) < 0.040))
        c[xprint] = shade((240, 240, 244), (0.94 + 0.06*folds[xprint]) * grain[hood][xprint])
        txt = back & xeno_text(hx, hy)
        c[txt] = shade((240, 240, 244), grain[hood][txt])
        col[hood] = c
    return np.clip(col, 0, 255)

def colour_kind(p, kind):
    """Preview colours for the separate Eyes / Eyebrows meshes."""
    if kind == 'brows':
        s = 0.8 + 0.35*np.abs(np.sin(p[:,0]*700))
        return shade((30, 21, 16), s)
    if kind == 'eyes':
        x, y, z = p[:,0], p[:,1], p[:,2]
        c = shade((238, 236, 230), 0.92 + 0.08*np.clip(z*8, 0, 1))  # whites
        d = np.sqrt((np.abs(x)-0.034)**2 + (y-1.699)**2)
        iris = (d < 0.0075) & (z > 0.068)
        pupil = (d < 0.0035) & (z > 0.072)
        glint = (np.abs(np.abs(x)-0.0315) < 0.0016) & (np.abs(y-1.7025) < 0.0016) & (z > 0.072)
        c[iris] = (74, 44, 26)      # dark brown iris
        c[pupil] = (12, 9, 8)
        c[glint] = (255, 255, 255)
        return c
    return colour_at(p)

def rasterise(tris_pos, tris_uv, size, painter=None, kinds=None, view=None):
    """Fill an image by barycentric interpolation. painter=None -> UV texture;
    painter='front'/'back' -> shaded preview with depth buffer."""
    W, H = size
    img = np.zeros((H, W, 3), np.uint8) if painter is None else \
        np.tile(np.array([24, 28, 38], np.uint8), (H, W, 1))
    depth = np.full((H, W), -1e9)
    for ti, (pos, uv) in enumerate(zip(tris_pos, tris_uv)):
        kind = kinds[ti] if kinds else 'body'
        if painter is None:
            if kind != 'body':
                continue
            pts = np.stack([uv[:,0]*W, uv[:,1]*H], 1)
        elif view is not None:  # closeup: view=(x0,x1,y0,y1) in metres
            px = (pos[:,0]-view[0])/(view[1]-view[0])*W
            pts = np.stack([px, H-(pos[:,1]-view[2])/(view[3]-view[2])*H], 1)
        else:
            px = (pos[:,0]+0.95)/1.9*(W-60)+30
            if painter == 'back':
                px = W-px
            pts = np.stack([px, H-30-(pos[:,1]/1.85)*(H-60)], 1)
        lo = np.maximum(np.floor(pts.min(0)).astype(int), 0)
        hi = np.minimum(np.ceil(pts.max(0)).astype(int)+1, [W, H])
        if (hi <= lo).any():
            continue
        gx, gy = np.meshgrid(np.arange(lo[0], hi[0])+0.5, np.arange(lo[1], hi[1])+0.5)
        (x0,y0),(x1,y1),(x2,y2) = pts
        den = (y1-y2)*(x0-x2) + (x2-x1)*(y0-y2)
        if abs(den) < 1e-9:
            continue
        w0 = ((y1-y2)*(gx-x2) + (x2-x1)*(gy-y2)) / den
        w1 = ((y2-y0)*(gx-x2) + (x0-x2)*(gy-y2)) / den
        w2 = 1 - w0 - w1
        m = (w0 >= 0) & (w1 >= 0) & (w2 >= 0)
        if not m.any():
            continue
        w = np.stack([w0[m], w1[m], w2[m]], 1)
        p = w @ pos
        if painter is not None:
            d = p[:,2] if painter == 'front' else -p[:,2]
            sub = depth[lo[1]:hi[1], lo[0]:hi[0]]
            keep = d > sub[m]
            if not keep.any():
                continue
            idx = np.where(m)
            ys, xs = idx[0][keep]+lo[1], idx[1][keep]+lo[0]
            depth[ys, xs] = d[keep]
            n = np.cross(pos[1]-pos[0], pos[2]-pos[0])
            n = n / (np.linalg.norm(n) + 1e-9)
            light = 0.62 + 0.38*abs(n[2]) + 0.10*n[1]
            img[ys, xs] = np.clip(colour_kind(p[keep], kind) * light, 0, 255)
        else:
            idx = np.where(m)
            img[idx[0]+lo[1], idx[1]+lo[0]] = colour_at(p)
    return Image.fromarray(img)

def main():
    gltf, buf = load_glb(GLB)
    tris_pos, tris_uv, kinds = [], [], []
    kind_of = {'Face': 'brows', 'Face.001': 'eyes'}  # Eyebrows / Eyes nodes
    for mesh in gltf['meshes']:
        prim = mesh['primitives'][0]
        pos = acc(gltf, buf, prim['attributes']['POSITION'])
        uv = acc(gltf, buf, prim['attributes']['TEXCOORD_0'])
        idx = acc(gltf, buf, prim['indices']).flatten().astype(int)
        kind = kind_of.get(mesh.get('name', ''), 'body')
        for t in range(0, len(idx)-2, 3):
            tris_pos.append(pos[idx[t:t+3]]); tris_uv.append(uv[idx[t:t+3]])
            kinds.append(kind)
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    rasterise(tris_pos, tris_uv, (TEX, TEX), kinds=kinds).save(OUT)
    print(f"wrote {OUT} {TEX}px, {len(tris_pos)} tris")
    for name in ('front', 'back'):
        rasterise(tris_pos, tris_uv, (780, 1140), painter=name, kinds=kinds) \
            .save(PREVIEW.replace('Preview', f'Preview_{name}'))
    rasterise(tris_pos, tris_uv, (760, 920), painter='front', kinds=kinds,
              view=(-0.145, 0.145, 1.50, 1.85)) \
        .save(PREVIEW.replace('Preview', 'Preview_face'))
    print("previews written (front, back, face closeup)")

if __name__ == '__main__':
    main()
