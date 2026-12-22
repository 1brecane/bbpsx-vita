#!/usr/bin/env python3
"""Makes looks.bin: the second head, the other hair styles and the untinted face / hair textures of the original character creator.

    python3 convert_looks.py CONTENT_FOLDER looks.bin

CONTENT_FOLDER holds the PC game's cooked files, extracted from its pak as they are (.uasset + .uexp):
    Char/Hunter/Mesh/SkM_HunterFace1, SkM_HunterHair1, SkM_HunterHair2 and their _Hat versions
    Char/Hunter/Mat/Tex/BbPSX_Head128v3, BbPSX_Head128v3Old, t_hair, T_HunterHead
Needs numpy and texture2ddecoder.

Format ("BBL1"): u32 nTex nSec nV nI; textures {u8 len, name, u16 w, u16 h, RGBA}; sections {u32 start, u32 count, u16 tex, u16 part};
vertices as in hunter.bin {x y z u v, bone0 bone1 w0 0}; indices u16. In T_HunterHead the skin (the ears) has alpha 254, so the game can recolour it."""
import os, struct, sys
import numpy as np
import texture2ddecoder

BONES = ['spine_1', 'spine_2', 'shoulder_l', 'upperarm_l', 'lowerarm_l', 'hand_l', 'shoulder_r', 'upperarm_r', 'lowerarm_r', 'hand_r', 'neck', 'head']      # hunter.bin's order
TEXTURES = ['BbPSX_Head128v3', 'BbPSX_Head128v3Old', 't_hair', 'T_HunterHead']
PARTS = [('SkM_HunterFace1', 1, 0), ('SkM_HunterHair1', 12, 2), ('SkM_HunterHair1_Hat', 13, 2), ('SkM_HunterHair2', 14, 2), ('SkM_HunterHair2_Hat', 15, 2)]      # mesh, part id (see hunter_look.c), texture


class Reader:
    def __init__(self, data, pos=0): self.data = data; self.pos = pos
    def get(self, fmt):
        r = struct.unpack_from('<' + fmt, self.data, self.pos); self.pos += struct.calcsize('<' + fmt)
        return r if len(r) > 1 else r[0]
    def skip(self, n): self.pos += n
    def take(self, n): b = self.data[self.pos:self.pos + n]; self.pos += n; return b
    def array(self, size): n = self.get('i'); return self.take(n * size)
    def bulk(self): size, n = self.get('ii'); return size, self.take(size * n)


class Asset:
    """A cooked UE 4.25 package: names, imports and exports."""
    def __init__(self, path):
        head = open(path + '.uasset', 'rb').read(); self.body = open(path + '.uexp', 'rb').read()
        r = Reader(head, 20); r.array(20); r.get('i'); r.array(1); r.get('I')
        n_names, o_names, _, _, n_exp, o_exp, n_imp, o_imp = r.get('8i')
        self.names = []; r.pos = o_names
        for _ in range(n_names):
            n = r.get('i'); self.names.append(r.take(n)[:-1].decode('latin1') if n >= 0 else r.take(-2 * n)[:-2].decode('utf-16le')); r.skip(4)
        self.imports = [self.name(*struct.unpack_from('<ii', head, o_imp + i * 28 + 20)) for i in range(n_imp)]
        self.exports = []
        for i in range(n_exp):
            cls = struct.unpack_from('<i', head, o_exp + i * 104)[0]; off = struct.unpack_from('<q', head, o_exp + i * 104 + 36)[0]
            self.exports.append((self.imports[-cls - 1] if cls < 0 else '', off - len(head)))
    def name(self, i, n=0): return self.names[i] + ('_%d' % (n - 1) if n else '')
    def after_properties(self, pos):
        r = Reader(self.body, pos)
        while True:
            if self.name(*r.get('ii')) == 'None': return r.pos
            kind = self.name(*r.get('ii')); size, _ = r.get('ii')
            r.skip({'BoolProperty': 1, 'ByteProperty': 8, 'EnumProperty': 8, 'ArrayProperty': 8, 'SetProperty': 8, 'StructProperty': 24, 'MapProperty': 16}.get(kind, 0))
            if r.get('B'): r.skip(16)
            r.skip(size)


def load_mesh(path):
    a = Asset(path); r = Reader(a.body, a.after_properties([off for cls, off in a.exports if cls == 'SkeletalMesh'][0]))
    if r.get('i'): r.skip(16)
    r.skip(2 + 28)
    for _ in range(r.get('i')): r.skip(4 + 8 + 4 + 8 + 16)                   # materials
    bones = [a.name(*r.get('iii')[:2]) for _ in range(r.get('i'))]
    r.array(40); r.array(12); r.skip(8 + 2 + 8); r.array(2)
    sections = []
    for _ in range(r.get('i')):
        r.skip(2); r.get('HIIiiI'); base = struct.unpack_from('<I', r.data, r.pos - 4)[0]
        r.array(64); bone_map = np.frombuffer(r.array(2), '<u2'); count = r.get('iih')[0]; r.skip(20); r.array(4); r.array(8); r.get('i')
        sections.append((base, count, bone_map))
    r.array(2); r.skip(4 + 2 + 1); size, b = r.bulk(); idx = np.frombuffer(b, '<u%d' % size).astype(int)
    r.skip(8); pos = np.frombuffer(r.bulk()[1], '<f4').reshape(-1, 3); n = len(pos)
    r.skip(2); n_uv, _, full, _ = r.get('IIii'); r.bulk(); uv = np.frombuffer(r.bulk()[1], '<f4' if full else '<f2').reshape(n, n_uv, 2)[:, 0].astype('<f4')
    for _ in range(80):                                                      # the skin weights: 4 bones and 4 weights per vertex
        if struct.unpack_from('<ii', r.data, r.pos) == (1, n * 8): break
        r.skip(1)
    else: sys.exit(path + ': skin weights not found')
    w = np.frombuffer(r.bulk()[1], 'u1').reshape(n, 8)
    if (w[:, 4] != 255).any(): sys.exit(path + ': a vertex hangs on more than one bone')
    bone = np.zeros(n, int)
    for base, count, bone_map in sections: bone[base:base + count] = [BONES.index(bones[bone_map[k]]) for k in w[base:base + count, 0]]
    return pos, uv, bone, idx


def load_texture(path):
    a = Asset(path); at = a.body.index(b"PF_"); w, h = struct.unpack_from("<ii", a.body, at - 16)
    r = Reader(a.body, at); fmt = r.take(a.body.index(b'\0', at) - at).decode(); r.skip(1 + 8 + 4); _, _, size, _ = r.get('iiiq'); d = r.take(size)
    if fmt == 'PF_BC7': d = texture2ddecoder.decode_bc7(d, w, h)
    elif fmt != 'PF_B8G8R8A8': sys.exit(f'{path}: {fmt} is not supported')
    return np.frombuffer(d, 'u1')[:w * h * 4].reshape(h, w, 4)[:, :, [2, 1, 0, 3]].copy()


def mark_skin(px):
    """alpha 254 on the skin (reddish brown, neither dark nor metal)"""
    c = px[:, :, :3].astype(float); r, g, b = c[..., 0], c[..., 1], c[..., 2]
    px[(px[..., 3] > 128) & (r > 60) & (r > 1.2 * g) & (r < 1.75 * g) & (g > b * 0.98) & (g < 1.3 * b), 3] = 254


def main():
    if len(sys.argv) != 3: sys.exit(__doc__)
    root, out = sys.argv[1] + '/Char/Hunter/', sys.argv[2]
    textures = [(n, load_texture(root + 'Mat/Tex/' + n)) for n in TEXTURES]; mark_skin(textures[3][1])
    verts, indices, sections = [], [], []; n_v = 0
    for name, part, tex in PARTS:
        pos, uv, bone, idx = load_mesh(root + 'Mesh/' + name)
        v = np.zeros(len(pos), [('p', '<3f4'), ('uv', '<2f4'), ('b', 'u1', 4)])
        v['p'] = np.stack([pos[:, 1], -pos[:, 0], pos[:, 2]], 1) / 100; v['uv'] = uv; v['b'][:, 0] = v['b'][:, 1] = bone; v['b'][:, 2] = 255
        sections.append((sum(map(len, indices)), len(idx), tex, part)); verts.append(v); indices.append(idx + n_v); n_v += len(v)
        print(f'{name}: {len(v)} vertices, {len(idx) // 3} triangles')
    idx = np.concatenate(indices).astype('<u2')
    with open(out, 'wb') as f:
        f.write(b'BBL1' + struct.pack('<4I', len(textures), len(sections), n_v, len(idx)))
        for name, px in textures: f.write(bytes([len(name)]) + name.encode() + struct.pack('<HH', px.shape[1], px.shape[0]) + px.tobytes())
        for s in sections: f.write(struct.pack('<IIHH', *s))
        for v in verts: f.write(v.tobytes())
        f.write(idx.tobytes())
    print(f'wrote {out}: {os.path.getsize(out) // 1024} KB')


if __name__ == '__main__': main()
