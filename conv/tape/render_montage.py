#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""render_montage.py — 四档 LOD 同框拼贴：降级可指认的像素证据。

把 tape_render 的四档投影（FULL/REDUCED/SKELETAL/STALE）各取一帧
拼成 2×2 棋盘图，每格标注档名 + 实测成本 + 等价锚点数。STALE 格
故意与 FULL 格内容相同（陈帧复用的字面演示）。输出
render_montage.png（报告/README 引用的交付物）。
"""

from PIL import Image, ImageDraw, ImageFont

import tape_render as R
from tape_kernel import LOD

CELL_W, CELL_H = R.W, R.H
PAD = 6
LABEL_H = 22


def main():
    truth = R.coupled_arm()
    anchors = R.anchor_supply(truth, 30.0)

    full, c_full = R.render_frame(anchors, LOD.FULL)
    red, c_red = R.render_frame(anchors, LOD.REDUCED)
    skel, c_skel = R.render_frame(anchors, LOD.SKELETAL)
    stale, _ = R.render_frame(anchors, LOD.STALE, prev_img=full)

    cells = [
        (full, "FULL — catmull 双遍，全锚点", f"{c_full:.1f} ms"),
        (red, "REDUCED — lerp 折线，全锚点", f"{c_red:.1f} ms"),
        (skel, "SKELETAL — lerp，1/2 锚点抽稀", f"{c_skel:.1f} ms"),
        (stale, "STALE — 前帧像素原样复投", "0.0 ms（不重画）"),
    ]

    out = Image.new("L",
                    (CELL_W * 2 + PAD * 3, (CELL_H + LABEL_H) * 2 + PAD * 3),
                    128)
    font = ImageFont.load_default()
    d = ImageDraw.Draw(out)
    for idx, (img, label, cost) in enumerate(cells):
        row, col = divmod(idx, 2)
        x = PAD + col * (CELL_W + PAD)
        y = PAD + row * (CELL_H + LABEL_H + PAD)
        out.paste(img, (x, y))
        d.rectangle([x, y, x + CELL_W - 1, y + CELL_H - 1],
                    outline=0, width=1)
        d.text((x + 2, y + CELL_H + 2),
               f"{label}  [{cost}]", fill=0, font=font)

    out.save("render_montage.png")
    print(f"saved render_montage.png {out.size}"
          f"（四档同框：FULL/REDUCED/SKELETAL/STALE）")


if __name__ == "__main__":
    main()
