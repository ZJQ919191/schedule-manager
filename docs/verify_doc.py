# -*- coding: utf-8 -*-
"""校验生成的 DOCX：章节、表格、段落数、关键内容。"""
import sys
from docx import Document

path = r"C:\Users\24683\Documents\deepseek-harness\default-workspace\schedule-manager\docs\作品说明文档.docx"
doc = Document(path)

print("段落总数:", len(doc.paragraphs))
print("表格总数:", len(doc.tables))
print()

heads = []
for p in doc.paragraphs:
    t = p.text.strip()
    if not t:
        continue
    # 依据字号判断标题
    for r in p.runs:
        if r.font.size and r.font.size.pt >= 12.5 and r.font.bold:
            heads.append((round(r.font.size.pt, 1), t))
            break

print("=== 标题结构 ===")
for size, t in heads:
    print(f"  [{size:>4}] {t}")

print()
print("=== 表格概览 ===")
for i, tb in enumerate(doc.tables, 1):
    hdr = " | ".join(c.text.strip() for c in tb.rows[0].cells)
    print(f"  表{i}: {len(tb.rows)-1} 行数据  表头: {hdr}")

print()
full = "\n".join(p.text for p in doc.paragraphs)
for tb in doc.tables:
    for row in tb.rows:
        for c in row.cells:
            full += "\n" + c.text

checks = [
    ("遗忘曲线", "核心概念"),
    ("daysFromCivil", "历法算法"),
    ("overlaps", "冲突检测代码"),
    ("third_party", "离线依赖"),
    ("OpenGL", "图形后端"),
    ("番茄钟", "功能点"),
    ("统计面板", "功能点"),
    ("-mwindows", "GUI 子系统"),
]
print("=== 关键内容检查 ===")
for kw, desc in checks:
    print(f"  {'OK ' if kw in full else 'MISS'} {kw:<16} ({desc})")

# 检查字体设置
print()
print("=== 字体抽样 ===")
cnt = 0
for p in doc.paragraphs:
    for r in p.runs:
        if r.text.strip() and r.font.name:
            rf = r._element.rPr.rFonts
            ea = rf.get("{http://schemas.openxmlformats.org/wordprocessingml/2006/main}eastAsia") if rf is not None else None
            print(f"  '{r.text[:18]}' -> ascii={r.font.name} eastAsia={ea}")
            cnt += 1
            break
    if cnt >= 6:
        break

import os
print()
print("文件大小: %.1f KB" % (os.path.getsize(path) / 1024))
