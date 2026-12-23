#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The ORIGINAL look's parts, modelled and rendered with Blender Cycles (pip install bpy; no graphics card needed).
One lamp, top left, for every part; a part's shadow is in its picture's alpha and ends inside the picture.
    render_original.py OUT knobs|buttons|chassis|all [samples]
1 Blender unit = 100 panel units; y points up (the panel's down)."""
import math, os, random, sys
import bpy

OUT = sys.argv[1]; WHAT = sys.argv[2]; SPP = int(sys.argv[3]) if len(sys.argv) > 3 else 96
os.makedirs(OUT, exist_ok=True)
U = 0.01
C = bpy.context

def reset(w, h, px, transparent=True):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.engine = 'CYCLES'; s.cycles.device = 'CPU'; s.cycles.samples = SPP
    s.cycles.use_denoising = True; s.cycles.max_bounces = 6
    s.render.resolution_x = int(round(w * px)); s.render.resolution_y = int(round(h * px)); s.render.resolution_percentage = 100
    s.render.film_transparent = transparent
    s.view_settings.view_transform = 'Standard'; s.view_settings.look = 'None'
    s.render.image_settings.file_format = 'PNG'
    s.render.image_settings.color_mode = 'RGBA' if transparent else 'RGB'
    cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = max(w, h) * U
    co = bpy.data.objects.new('c', cam); co.location = (0, 0, 20); s.collection.objects.link(co); s.camera = co
    # the lamp: a studio softbox at the top left, and a dim room
    sun = bpy.data.lights.new('sun', 'SUN'); sun.energy = 2.6; sun.angle = math.radians(24); sun.color = (1.0, 0.96, 0.9)
    so = bpy.data.objects.new('sun', sun); so.rotation_euler = (math.radians(-36), math.radians(-34), 0); s.collection.objects.link(so)
    wd = bpy.data.worlds.new('w'); s.world = wd; wd.use_nodes = True
    n, l = wd.node_tree.nodes, wd.node_tree.links
    n.clear()
    out = n.new('ShaderNodeOutputWorld'); bg = n.new('ShaderNodeBackground'); l.new(bg.outputs[0], out.inputs[0])
    tc = n.new('ShaderNodeTexCoord'); dot = n.new('ShaderNodeVectorMath'); dot.operation = 'DOT_PRODUCT'
    v = (-0.55, 0.62, 0.56); k = math.sqrt(sum(a * a for a in v)); dot.inputs[1].default_value = [a / k for a in v]
    l.new(tc.outputs['Generated'], dot.inputs[0])
    r = n.new('ShaderNodeValToRGB'); l.new(dot.outputs['Value'], r.inputs[0]); l.new(r.outputs[0], bg.inputs[0])
    e = r.color_ramp.elements
    e[0].position = 0.0; e[0].color = (0.05, 0.055, 0.065, 1); e[1].position = 1.0; e[1].color = (2.6, 2.5, 2.35, 1)
    m = r.color_ramp.elements.new(0.55); m.color = (0.16, 0.17, 0.19, 1)
    m = r.color_ramp.elements.new(0.86); m.color = (0.62, 0.61, 0.60, 1)
    return s

def add(s, o): s.collection.objects.link(o); return o

def mat(name, base, rough, metal=0.0, spec=0.5):
    m = bpy.data.materials.new(name); m.use_nodes = True
    p = m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = (*base, 1); p.inputs['Roughness'].default_value = rough
    p.inputs['Metallic'].default_value = metal; p.inputs['Specular IOR Level'].default_value = spec
    return m, p, m.node_tree.nodes, m.node_tree.links

def noise(n, l, scale, stretch=(1, 1, 1), detail=4, seed=0.0, coord='Object'):
    tc = n.new('ShaderNodeTexCoord'); mp = n.new('ShaderNodeMapping'); t = n.new('ShaderNodeTexNoise')
    mp.inputs['Scale'].default_value = stretch; mp.inputs['Location'].default_value = (seed, seed * 1.7, seed * 0.3)
    t.inputs['Scale'].default_value = scale; t.inputs['Detail'].default_value = detail
    l.new(tc.outputs[coord], mp.inputs[0]); l.new(mp.outputs[0], t.inputs['Vector'])
    return t.outputs[0]

def ramp(n, l, src, a, b, lo, hi):
    r = n.new('ShaderNodeMapRange'); l.new(src, r.inputs[0])
    r.inputs[1].default_value, r.inputs[2].default_value, r.inputs[3].default_value, r.inputs[4].default_value = a, b, lo, hi
    return r.outputs[0]

def bump(n, l, p, h, strength, dist):
    b = n.new('ShaderNodeBump'); b.inputs['Strength'].default_value = strength; b.inputs['Distance'].default_value = dist
    l.new(h, b.inputs['Height']); l.new(b.outputs[0], p.inputs['Normal']); return b

def catcher(s, size=12):
    me = bpy.data.meshes.new('g'); h = size / 2
    me.from_pydata([(-h, -h, 0), (h, -h, 0), (h, h, 0), (-h, h, 0)], [], [(0, 1, 2, 3)])
    o = add(s, bpy.data.objects.new('g', me)); o.is_shadow_catcher = True
    return o

def lathe(s, name, prof, m, seg=256, rib=None, smooth=True):
    """a turned part: prof = [(radius, z)], rib(i, angle) -> how far the profile's ring i moves out there"""
    vs, fs = [], []
    for i, (r, z) in enumerate(prof):
        for k in range(seg):
            a = 2 * math.pi * k / seg; q = r + (rib(i, a) if rib else 0)
            vs.append((q * math.cos(a), q * math.sin(a), z))
    for i in range(len(prof) - 1):
        for k in range(seg):
            j = (k + 1) % seg; fs.append((i * seg + k, i * seg + j, (i + 1) * seg + j, (i + 1) * seg + k))
    fs.append(tuple((len(prof) - 1) * seg + k for k in range(seg)))
    me = bpy.data.meshes.new(name); me.from_pydata(vs, [], fs); me.update()
    if smooth:
        for p in me.polygons: p.use_smooth = True
        me.polygons[-1].use_smooth = False
    me.materials.append(m)
    return add(s, bpy.data.objects.new(name, me))

def save(s, name):
    s.render.filepath = os.path.join(OUT, name); bpy.ops.render.render(write_still=True)
    if name.endswith('.png'):                    # (the shadow runs out before the picture's edge: no boxes)
        import numpy as np
        from PIL import Image
        a = np.asarray(Image.open(s.render.filepath)).astype(float); h, w = a.shape[:2]
        e = np.minimum(np.minimum(np.arange(w), np.arange(w)[::-1])[None, :], np.minimum(np.arange(h), np.arange(h)[::-1])[:, None])
        t = np.clip(e / 22.0, 0, 1); a[..., 3] = np.maximum(0, a[..., 3] - 3) * (255 / 252) * t * t * (3 - 2 * t)
        if name.startswith('knob'):              # (a short shadow: the print under the knob stays readable)
            y, x = np.mgrid[0:h, 0:w]; q = np.hypot(x - w / 2 + 0.5, y - h / 2 + 0.5) / (w / 3.1)
            f = np.clip((q - 1.03) / 0.36, 0, 1); a[..., 3] *= 1 - 0.94 * f * f * (3 - 2 * f)
        Image.fromarray(a.round().astype('uint8')).save(s.render.filepath)
    print('done', name, flush=True)

# ------------------------------------------------------------------------------------------------ the knob --
def knob(v):
    """a spun aluminium cap in a black, ribbed skirt; radius 1; the picture 3.1 wide. No pointer (it is turned in code)"""
    rnd = random.Random(40 + v)
    s = reset(310, 310, 496 / 310)
    catcher(s)
    ribs = 40
    m, p, n, l = mat('skirt', (0.017, 0.017, 0.019), 0.42, spec=0.45)
    l.new(ramp(n, l, noise(n, l, 3.0, seed=v * 3.1), 0.35, 0.7, 0.34, 0.58), p.inputs['Roughness'])
    bump(n, l, p, noise(n, l, 90, seed=v), 0.12, 0.004)
    # dust and grease down in the ribs
    ao = n.new('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = 0.05
    mx = n.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.inputs[6].default_value = (0.022, 0.021, 0.019, 1); mx.inputs[7].default_value = (0.0085, 0.0085, 0.0095, 1)
    l.new(ramp(n, l, ao.outputs['AO'], 0.45, 0.9, 0, 1), mx.inputs[0]); l.new(mx.outputs[2], p.inputs['Base Color'])
    depth = [0.026, 0.026, 0.030, 0.032, 0.030, 0.0, 0.0, 0.0, 0.0]
    def rib(i, a):
        w = 0.5 + 0.5 * math.cos(ribs * a)
        return -depth[i] * (w ** 7)                  # (flat lands, narrow grooves)
    lathe(s, 'skirt', [(1.0, 0.0), (1.0, 0.035), (0.985, 0.055), (0.925, 0.30), (0.895, 0.425), (0.852, 0.455), (0.835, 0.465), (0.80, 0.465), (0.79, 0.40)], m, 960, rib)
    # the cap
    tone = 0.60 + 0.05 * rnd.random()
    m, p, n, l = mat('cap', (tone, tone, tone * 1.005), 0.27, 1.0)
    p.inputs['Anisotropic'].default_value = 0.82
    tg = n.new('ShaderNodeTangent'); tg.direction_type = 'RADIAL'; tg.axis = 'Z'; l.new(tg.outputs[0], p.inputs['Tangent'])
    # the lathe's rings (noise over the radius), the thumb's gloss, fine scratches
    tc = n.new('ShaderNodeTexCoord'); ln = n.new('ShaderNodeVectorMath'); ln.operation = 'LENGTH'
    flat = n.new('ShaderNodeVectorMath'); flat.operation = 'MULTIPLY'; flat.inputs[1].default_value = (1, 1, 0)
    l.new(tc.outputs['Object'], flat.inputs[0]); l.new(flat.outputs[0], ln.inputs[0])
    cx = n.new('ShaderNodeCombineXYZ'); l.new(ln.outputs['Value'], cx.inputs[0]); cx.inputs[1].default_value = v * 7.7
    rg = n.new('ShaderNodeTexNoise'); rg.inputs['Scale'].default_value = 62; rg.inputs['Detail'].default_value = 5; l.new(cx.outputs[0], rg.inputs['Vector'])
    bump(n, l, p, rg.outputs[0], 0.16, 0.006)
    worn = noise(n, l, 2.1, seed=v * 5.3 + 1)
    sc = noise(n, l, 9, (1, 14 + 6 * rnd.random(), 1), 6, v * 2.2)
    a = ramp(n, l, worn, 0.35, 0.7, 0.21, 0.36); b = ramp(n, l, sc, 0.62, 0.72, 0.0, 0.10)
    ad = n.new('ShaderNodeMath'); l.new(a, ad.inputs[0]); l.new(b, ad.inputs[1]); l.new(ad.outputs[0], p.inputs['Roughness'])
    # finger marks: a little darker, in patches
    mx = n.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.inputs[6].default_value = (tone * 0.80, tone * 0.79, tone * 0.76, 1); mx.inputs[7].default_value = (tone, tone, tone, 1)
    l.new(ramp(n, l, noise(n, l, 1.7, seed=v * 9.1 + 4), 0.34, 0.56, 0, 1), mx.inputs[0]); l.new(mx.outputs[2], p.inputs['Base Color'])
    cap = lathe(s, 'cap', [(0.775, 0.40), (0.775, 0.535), (0.768, 0.560), (0.750, 0.578), (0.725, 0.586), (0.70, 0.588), (0.35, 0.589), (0.02, 0.590)], m, 256)
    cap.rotation_euler[2] = rnd.random() * 6.28
    save(s, f'knob{v}.png')

# --------------------------------------------------------------------------------------------- the buttons --
def rrect(w, h, r, seg=10):
    pts = []
    for cx, cy, a0 in ((w / 2 - r, h / 2 - r, 0), (-w / 2 + r, h / 2 - r, 90), (-w / 2 + r, -h / 2 + r, 180), (w / 2 - r, -h / 2 + r, 270)):
        for i in range(seg + 1):
            a = math.radians(a0 + 90 * i / seg); pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts

def slab(s, name, w, h, prof, r, m, dish=0.0):
    """a cap with rounded corners: prof = [(inset, z)] bottom to top; its top a shallow dish"""
    vs, fs = [], []; N = 44
    for ins, z in prof:
        q = rrect(w - 2 * ins, h - 2 * ins, max(0.5, r - ins * 0.7)); vs += [(x * U, y * U, z * U) for x, y in q]
    for i in range(len(prof) - 1):
        for k in range(N):
            j = (k + 1) % N; fs.append((i * N + k, i * N + j, (i + 1) * N + j, (i + 1) * N + k))
    base = (len(prof) - 1) * N; ins, z = prof[-1]
    for t in (0.75, 0.45):                       # (the dish: rings toward the middle, a little lower)
        q = rrect((w - 2 * ins) * t + (1 - t) * max(0, w - h), (h - 2 * ins) * t, max(0.4, (r - ins * 0.7) * t))
        i0 = len(vs); vs += [(x * U, y * U, (z - dish * (1 - t * t)) * U) for x, y in q]
        for k in range(N):
            j = (k + 1) % N; fs.append((base + k, base + j, i0 + j, i0 + k))
        base = i0
    fs.append(tuple(base + k for k in range(N)))
    me = bpy.data.meshes.new(name); me.from_pydata(vs, [], fs); me.update()
    for p in me.polygons: p.use_smooth = True
    me.materials.append(m)
    return add(s, bpy.data.objects.new(name, me))

BUTTONS = [(82, 32), (60, 24), (64, 32), (48, 20), (94, 32), (200, 40), (200, 32), (60, 26), (46, 30), (46, 38), (46, 34), (46, 40), (72, 44), (88, 48)]
MARGIN = 14
def button(w, h, v):
    rnd = random.Random(w * 31 + h * 7 + v)
    s = reset(w + 2 * MARGIN, h + 2 * MARGIN, 3)
    catcher(s)
    m, p, n, l = mat('slot', (0.003, 0.003, 0.003), 0.9)
    slab(s, 'slot', w, h, [(0, 0.0), (0, 0.12)], 5.0, m)
    m, p, n, l = mat('rubber', (0.020, 0.020, 0.022), 0.55, spec=0.42)
    # moulded rubber: a fine stipple; rubbed smooth where fingers go; dirt along the bottom edge
    sm = noise(n, l, 1.6, seed=v * 4.1 + w * 0.13 + h * 0.07)
    l.new(ramp(n, l, sm, 0.36, 0.68, 0.40, 0.66), p.inputs['Roughness'])
    st = noise(n, l, 210, seed=v * 2.0 + w * 0.01, detail=1)
    bump(n, l, p, st, 0.16, 0.005)
    mx = n.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.inputs[6].default_value = (0.017, 0.017, 0.019, 1); mx.inputs[7].default_value = (0.034, 0.033, 0.031, 1)
    l.new(ramp(n, l, noise(n, l, 5, seed=v * 7.0 + h), 0.55, 0.8, 0, 1), mx.inputs[0]); l.new(mx.outputs[2], p.inputs['Base Color'])
    o = slab(s, 'cap', w - 2.6, h - 2.6, [(0, 0.0), (0, 4.6), (0.35, 5.6), (1.0, 6.3), (1.9, 6.7), (2.8, 6.8)], 4.2, m, 0.55)
    o.rotation_euler[2] = math.radians(rnd.uniform(-0.35, 0.35) * (40 / max(40, w)))
    o.location = (rnd.uniform(-0.25, 0.25) * U, rnd.uniform(-0.25, 0.25) * U, 0)
    save(s, f'btn{w}x{h}_{v}.png')

# --------------------------------------------------------------------------------------------- the chassis --
W, H, EX = 1714, 1060, 190
# (x, y, w, h) where the panel is built; the second row's MODULE SELECT is EX wider than the first HYDRATE's
WELLS = [(262, 14, 240, 592), (514, 14, 506, 592), (1032, 14, 478 + EX, 592), (14, 620, 486, 426), (512, 620, 998 + EX, 426), (22, 336, 226, 270)]
SCREENS = [(278, 200, 208, 120), (1040, 206, 412 + EX, 166)]
def chassis():
    s = reset(W, H, 1.5, False)
    def P(x, y): return ((x - W / 2) * U, (H / 2 - y) * U)
    def loop(cu, x, y, w, h, r, rev=False):
        q = [((x + w / 2 - W / 2 + a) * U, (H / 2 - y - h / 2 + b) * U) for a, b in rrect(w, h, r, 8)]
        if rev: q.reverse()
        sp = cu.splines.new('POLY'); sp.points.add(len(q) - 1); sp.use_cyclic_u = True
        for i, (a, b) in enumerate(q): sp.points[i].co = (a, b, 0, 1)
    def plate(name, z, thick, bev, m, outer, holes):
        cu = bpy.data.curves.new(name, 'CURVE'); cu.dimensions = '2D'; cu.fill_mode = 'BOTH'
        cu.extrude = max(0.0, thick / 2 - bev) * U; cu.bevel_depth = bev * U; cu.bevel_resolution = 4; cu.offset = -bev * U
        for q in outer: loop(cu, *q)
        for q in holes: loop(cu, *q, True)
        cu.materials.append(m); o = add(s, bpy.data.objects.new(name, cu)); o.location.z = (z - thick / 2) * U
        return o
    def steel(name, base, rough, seed, streak):
        """dark graphite steel, brushed along x: long and short strokes, polished here and there, greasy patches"""
        m, p, n, l = mat(name, base, rough, 0.92)
        a = noise(n, l, 1.0, (0.45, 120, 1), 5, seed); b = noise(n, l, 1.0, (2.6, 300, 1), 3, seed + 5)
        ad = n.new('ShaderNodeMath'); ad.operation = 'ADD'; l.new(a, ad.inputs[0]); l.new(b, ad.inputs[1])
        bump(n, l, p, ad.outputs[0], streak, 0.012)
        l.new(ramp(n, l, noise(n, l, 0.42, seed=seed + 2), 0.3, 0.75, rough - 0.09, rough + 0.10), p.inputs['Roughness'])
        mx = n.new('ShaderNodeMix'); mx.data_type = 'RGBA'
        mx.inputs[6].default_value = (*[c * 0.62 for c in base], 1); mx.inputs[7].default_value = (*[c * 1.38 for c in base], 1)
        l.new(ramp(n, l, ad.outputs[0], 0.72, 1.28, 0, 1), mx.inputs[0]); l.new(mx.outputs[2], p.inputs['Base Color'])
        return m
    top = steel('top', (0.088, 0.091, 0.099), 0.38, 1.0, 0.22)
    inlay = steel('inlay', (0.031, 0.032, 0.035), 0.46, 11.0, 0.18)
    band = steel('band', (0.015, 0.015, 0.016), 0.50, 23.0, 0.12)
    glass, p, n, l = mat('glass', (0.0015, 0.0015, 0.002), 0.10, spec=0.35)
    plate('top', 0, 10, 1.3, top, [(-20, -20, W + 40, H + 40, 2)], [(*q, 9) for q in WELLS])
    bands = [(x + 9, y + 6, w - 18, 21, 4) for x, y, w, h in WELLS]
    plate('inlay', -4.2, 8, 0.7, inlay, [(x - 6, y - 6, w + 12, h + 12, 9) for x, y, w, h in WELLS], bands + [(*q, 7) for q in SCREENS])
    plate('band', -5.6, 6, 0.0, band, [(x - 4, y - 4, w + 8, h + 8, 4) for x, y, w, h, r in bands], [])
    plate('glass', -6.6, 6, 0.0, glass, [(x - 4, y - 4, w + 8, h + 8, 7) for x, y, w, h in SCREENS], [])
    s.render.image_settings.file_format = 'JPEG'; s.render.image_settings.quality = 93
    save(s, 'chassis.jpg')

if WHAT in ('knobs', 'all'):
    for v in range(4): knob(v)
if WHAT in ('knob1',): knob(0)
if WHAT in ('button1',): button(88, 48, 0); button(82, 32, 0)
if WHAT in ('buttons', 'all'):
    for w, h in BUTTONS:
        for v in range(3 if (w, h) == (88, 48) else 2): button(w, h, v)
if WHAT in ('chassis', 'all'): chassis()
