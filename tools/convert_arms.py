#!/usr/bin/env python3
"""Convert DJMaesen's "First Person arms" GLB (CC-BY-4.0) to the engine format.

Usage: python3 -I tools/convert_arms.py first_person_arms.glb
Needs numpy and Pillow (build-time only; nothing here ships in the APK).

- turns the model to face -Z and scales it to metres
- re-poses it (arm straight ahead, palm down, fingers straight) so every bind
  rotation is identity, which is what the animator expects
- moves part of the forearm weights to an added twist bone
- downsizes the three textures to 1024 px
Writes app/src/main/assets/models/arms.bin and cpp/animation/SkeletonData.h.
"""
import io
import json
import struct
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SCALE = 0.01
TEXTURE = 1024
BONES = 20
CLAVICLE, UPPER, FORE, TWIST, HAND, FIRST_FINGER = range(6)
FINGERS = ["thumb", "point", "middle", "ring", "pink"]
DOWN = np.array([0.0, -1.0, 0.0])
AHEAD = np.array([0.0, 0.0, -1.0])


def unit(v):
    return v / np.linalg.norm(v)


def align(a, b):
    """Smallest rotation taking direction a to direction b."""
    a, b = unit(a), unit(b)
    v, c = np.cross(a, b), float(a @ b)
    k = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]])
    return np.eye(3) + k + k @ k / (1.0 + c)


def frame(forward, normal):
    f = unit(forward)
    n = unit(normal - f * (normal @ f))
    return np.column_stack([f, n, np.cross(f, n)])


def main(path):
    data = Path(path).read_bytes()
    json_len = struct.unpack("<I", data[12:16])[0]
    gltf = json.loads(data[20:20 + json_len])
    blob = data[28 + json_len:]

    def accessor(index):
        a = gltf["accessors"][index]
        view = gltf["bufferViews"][a["bufferView"]]
        dtype = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}[a["componentType"]]
        n = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
        start = view.get("byteOffset", 0) + a.get("byteOffset", 0)
        stride = view.get("byteStride") or n * dtype().itemsize
        out = np.array([np.frombuffer(blob, dtype, n, start + k * stride) for k in range(a["count"])])
        if a.get("normalized"):
            out = out / np.iinfo(dtype).max
        return out

    primitive = gltf["meshes"][0]["primitives"][0]
    attrs = primitive["attributes"]
    turn = np.diag([-1.0, 1.0, -1.0])  # 180 degrees about Y
    position = accessor(attrs["POSITION"]).astype(float) @ turn * SCALE
    normal = accessor(attrs["NORMAL"]).astype(float) @ turn
    tangent = accessor(attrs["TANGENT"]).astype(float)
    tangent[:, :3] = tangent[:, :3] @ turn
    uv = accessor(attrs["TEXCOORD_0"]).astype(float)
    joints = accessor(attrs["JOINTS_0"]).astype(int)
    weights = accessor(attrs["WEIGHTS_0"]).astype(float)
    weights /= weights.sum(1, keepdims=True)
    indices = accessor(primitive["indices"]).reshape(-1).astype(np.uint16)

    skin = gltf["skins"][0]
    ibm = accessor(skin["inverseBindMatrices"]).reshape(-1, 4, 4).transpose(0, 2, 1)
    names = [gltf["nodes"][j]["name"].rsplit("_", 1)[0] for j in skin["joints"]]
    origin = {n: np.linalg.inv(ibm[i])[:3, 3] @ turn * SCALE for i, n in enumerate(names)}

    # glTF joint -> engine bone (per arm). The 4th finger joints are unweighted end markers.
    mapping = np.zeros(len(names), int)
    for i, name in enumerate(names):
        if name[:2] not in ("L_", "R_"):
            continue
        base = 0 if name[0] == "L" else BONES
        part = name[2:]
        bone = {"arm": UPPER, "elbow": FORE, "wrist": HAND, "palm": HAND}.get(part)
        if bone is None:
            finger, segment = FINGERS.index(part[:-1]), min(int(part[-1]), 3) - 1
            bone = FIRST_FINGER + finger * 3 + segment
        mapping[i] = base + bone

    vertex_bones = mapping[joints]
    dense = np.zeros((len(position), BONES * 2))
    for k in range(4):
        np.add.at(dense, (np.arange(len(position)), vertex_bones[:, k]), weights[:, k])

    # Per-bone re-pose transform: p' = R (p - joint) + posed_joint
    rotation = np.tile(np.eye(3), (BONES * 2, 1, 1))
    joint = np.zeros((BONES * 2, 3))
    posed = np.zeros((BONES * 2, 3))
    skeleton = []
    for arm, (prefix, side) in enumerate((("L_", -1.0), ("R_", 1.0))):
        o = arm * BONES
        at = lambda part: origin[prefix + part]
        shoulder, elbow, wrist = at("arm"), at("elbow"), at("wrist")
        forward = at("middle1") - wrist
        palm = unit(np.cross(forward, at("point1") - at("pink1")))
        if palm @ (at("middle3") - at("middle1")) < 0:  # fingers curl toward the palm
            palm = -palm
        r_hand = frame(AHEAD, DOWN) @ frame(forward, palm).T
        r_fore = align(r_hand @ (wrist - elbow), AHEAD) @ r_hand  # keeps the wrist untwisted
        r_upper = align(r_fore @ (elbow - shoulder), AHEAD) @ r_fore

        target = np.array([side * 0.205, -0.185, 0.02])

        def place(bone, origin_point, r, posed_point):
            joint[o + bone], rotation[o + bone], posed[o + bone] = origin_point, r, posed_point

        elbow_posed = target + r_upper @ (elbow - shoulder)
        wrist_posed = elbow_posed + r_fore @ (wrist - elbow)
        middle = (elbow + wrist) / 2
        middle_posed = (elbow_posed + wrist_posed) / 2
        clavicle = np.array([side * 0.06, -0.185, 0.06])
        place(CLAVICLE, clavicle, np.eye(3), clavicle)
        place(UPPER, shoulder, r_upper, target)
        place(FORE, elbow, r_fore, elbow_posed)
        place(TWIST, middle, r_fore, middle_posed)
        place(HAND, wrist, r_hand, wrist_posed)

        tips = {}
        for finger, name in enumerate(FINGERS):
            chain = [at(f"{name}{k}") for k in (1, 2, 3)]
            # The end joint has no usable bind matrix: measure the tip from the mesh.
            last = o + FIRST_FINGER + finger * 3 + 2
            direction = unit(chain[2] - chain[1])
            near = position[dense[:, last] > 0.5]
            tip = chain[2] + direction * float(((near - chain[2]) @ direction).max())
            points = chain + [tip]

            splay = r_hand @ (points[1] - points[0])
            straight = unit(np.array([splay[0], 0.0, splay[2]]))
            parent_posed = wrist_posed + r_hand @ (points[0] - wrist)
            for segment in range(3):
                bone = FIRST_FINGER + finger * 3 + segment
                current = points[segment + 1] - points[segment]
                r = r_hand if finger == 0 else align(r_hand @ current, straight) @ r_hand
                place(bone, points[segment], r, parent_posed)
                parent_posed = parent_posed + r @ current
            tips[finger] = parent_posed

        rows = [None] * BONES

        def row(bone, tip_point, flex=(0.0, 0.0, 0.0)):
            rows[bone] = (posed[o + bone].copy(), tip_point, np.array(flex))

        row(CLAVICLE, target)
        row(UPPER, elbow_posed)
        row(FORE, middle_posed)
        row(TWIST, wrist_posed)
        row(HAND, posed[o + FIRST_FINGER + 2 * 3].copy())
        for finger in range(5):
            for segment in range(3):
                bone = FIRST_FINGER + finger * 3 + segment
                tip_point = tips[finger] if segment == 2 else posed[o + bone + 1]
                d = unit(tip_point - posed[o + bone])
                curl_to = unit(np.array([side * 0.75, -0.66, 0.0])) if finger == 0 else DOWN
                row(bone, np.array(tip_point), unit(np.cross(d, curl_to)))
        skeleton.append(rows)

        # Forearm twist weights ramp in toward the wrist.
        axis = wrist - elbow
        t = np.clip((position - elbow) @ axis / (axis @ axis), 0, 1)
        s = np.clip((t - 0.25) / 0.75, 0, 1)
        moved = dense[:, o + FORE] * s * s * (3 - 2 * s)
        dense[:, o + FORE] -= moved
        dense[:, o + TWIST] += moved

    # CPU skinning into the new bind pose.
    out_pos = np.zeros_like(position)
    out_normal = np.zeros_like(normal)
    out_tangent = np.zeros_like(normal)
    for b in range(BONES * 2):
        w = dense[:, b:b + 1]
        if not w.any():
            continue
        r = rotation[b]
        out_pos += w * ((position - joint[b]) @ r.T + posed[b])
        out_normal += w * (normal @ r.T)
        out_tangent += w * (tangent[:, :3] @ r.T)
    out_normal /= np.linalg.norm(out_normal, axis=1, keepdims=True)
    out_tangent /= np.linalg.norm(out_tangent, axis=1, keepdims=True)

    vertices = bytearray()
    for v in range(len(position)):
        top = np.argsort(dense[v])[::-1][:4]
        w = dense[v, top] / dense[v, top].sum()
        q = np.round(w * 255).astype(int)
        q[0] += 255 - q.sum()
        vertices += struct.pack("<12f4B4B", *out_pos[v], *out_normal[v], *out_tangent[v],
                                tangent[v, 3], *uv[v], *top.tolist(), *q.tolist())

    material = gltf["materials"][0]
    textures = bytearray()
    for info in (material["pbrMetallicRoughness"]["baseColorTexture"], material["normalTexture"],
                 material["pbrMetallicRoughness"]["metallicRoughnessTexture"]):
        view = gltf["bufferViews"][gltf["images"][gltf["textures"][info["index"]]["source"]]["bufferView"]]
        start = view.get("byteOffset", 0)
        image = Image.open(io.BytesIO(blob[start:start + view["byteLength"]])).convert("RGB")
        textures += image.resize((TEXTURE, TEXTURE), Image.LANCZOS).tobytes()

    out = ROOT / "app/src/main/assets/models/arms.bin"
    out.write_bytes(b"ARM1" + struct.pack("<3I", len(position), len(indices), TEXTURE)
                    + vertices + indices.astype("<u2").tobytes() + textures)

    def vec(v):
        return "{%.6ff, %.6ff, %.6ff}" % tuple(v)

    lines = ["// Generated by tools/convert_arms.py. Do not edit.",
             "// Skeleton of \"First Person arms\" by DJMaesen, CC-BY-4.0 (modified).",
             "#pragma once", "", "namespace fps {", "",
             "struct BoneData {", "    float bind[3], tip[3], flex[3];", "};", "",
             "// [arm][bone]; arm 0 = left.",
             "constexpr BoneData kBoneData[2][%d] = {" % BONES]
    for rows in skeleton:
        lines.append("    {")
        lines += ["        {%s, %s, %s}," % tuple(vec(v) for v in r) for r in rows]
        lines.append("    },")
    lines += ["};", "", "}  // namespace fps", ""]
    (ROOT / "app/src/main/cpp/animation/SkeletonData.h").write_text("\n".join(lines))
    print(f"{len(position)} vertices, {len(indices) // 3} triangles, {out.stat().st_size} bytes")


if __name__ == "__main__":
    main(sys.argv[1])
