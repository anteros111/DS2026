# -*- coding: utf-8 -*-
"""按教师模板生成四份实验报告（docx），随后由 LibreOffice 转 PDF。"""
import os
import sys

import docx
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml.ns import qn
from docx.shared import Pt

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# 报告模板默认取仓库上级目录的「人工智能系-实验报告模板.docx」，可用环境变量覆盖
TEMPLATE = os.environ.get(
    "REPORT_TEMPLATE",
    os.path.join(ROOT, os.pardir, "人工智能系-实验报告模板.docx"),
)

HEAD_KEYS = [
    "实验目的",
    "二、实验内容",
    "三、实验环境",
    "四、实验数据记录",
    "五、实验数据分析及结论",
    "六、实验中的问题及心得体会",
    "实验成绩",
]


def set_run_font(run, size=12, bold=False, name="宋体"):
    run.font.name = name
    run.font.size = Pt(size)
    run.bold = bold
    rpr = run._element.get_or_add_rPr()
    rfonts = rpr.find(qn("w:rFonts"))
    if rfonts is None:
        rfonts = rpr.makeelement(qn("w:rFonts"), {})
        rpr.append(rfonts)
    for attr in ("w:eastAsia", "w:ascii", "w:hAnsi"):
        rfonts.set(qn(attr), name)


def set_para_text(para, text, size=12, bold=False):
    for r in list(para.runs):
        r._element.getparent().remove(r._element)
    run = para.add_run(text)
    set_run_font(run, size, bold)


def heading_elements(doc):
    """按文档中出现的先后顺序返回 [(段落标题, XML 元素)]。

    注意模板里「实验成绩」一行夹在「三、实验环境」和「四、实验数据记录」之间，
    因此锚点必须按文档实际顺序推断，不能按 HEAD_KEYS 的字面顺序。
    """
    found = []
    for p in doc.paragraphs:
        t = p.text.strip()
        for k in HEAD_KEYS:
            if t.startswith(k):
                found.append((k, p._p))
                break
    return found


def new_paragraph_before(doc, anchor_el, text, size=12, bold=False, indent=True):
    p = doc.add_paragraph()
    anchor_el.addprevious(p._p)
    p.paragraph_format.space_after = Pt(3)
    if indent:
        p.paragraph_format.first_line_indent = Pt(24)
    set_para_text(p, text, size, bold)
    return p


def make_table(doc, rows, anchor_el, header=True, font_size=9):
    ncols = len(rows[0])
    table = doc.add_table(rows=len(rows), cols=ncols)
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    try:
        table.style = "Table Grid"
    except Exception:
        pass
    tbl_pr = table._tbl.tblPr
    borders = tbl_pr.makeelement(qn("w:tblBorders"), {})
    for edge in ("top", "left", "bottom", "right", "insideH", "insideV"):
        e = borders.makeelement(qn("w:" + edge), {})
        e.set(qn("w:val"), "single")
        e.set(qn("w:sz"), "4")
        e.set(qn("w:color"), "000000")
        borders.append(e)
    tbl_pr.append(borders)

    for ri, row in enumerate(rows):
        for ci, val in enumerate(row):
            cell = table.cell(ri, ci)
            cell.text = ""
            p = cell.paragraphs[0]
            p.alignment = WD_ALIGN_PARAGRAPH.CENTER
            run = p.add_run(str(val))
            set_run_font(run, font_size, bold=(header and ri == 0))
    anchor_el.addprevious(table._tbl)

    spacer = doc.add_paragraph()
    anchor_el.addprevious(spacer._p)
    spacer.paragraph_format.space_after = Pt(2)


def fill_section(doc, heads, key, blocks):
    # heads 为按文档顺序排列的 [(标题, 元素)]
    keys = [k for k, _ in heads]
    i = keys.index(key)
    hp = heads[i][1]
    anchor_el = heads[i + 1][1] if i + 1 < len(heads) else None

    if anchor_el is None:
        for kind, payload in blocks:
            if kind == "t":
                # 末尾无锚点：直接把表格追加到文档末尾
                table = doc.add_table(rows=len(payload), cols=len(payload[0]))
                try:
                    table.style = "Table Grid"
                except Exception:
                    pass
                for ri, row in enumerate(payload):
                    for ci, val in enumerate(row):
                        cell = table.cell(ri, ci)
                        cell.text = ""
                        run = cell.paragraphs[0].add_run(str(val))
                        set_run_font(run, 9, bold=(ri == 0))
            else:
                p = doc.add_paragraph()
                p.paragraph_format.space_after = Pt(3)
                p.paragraph_format.first_line_indent = Pt(24) if kind == "p" else None
                set_para_text(p, payload, 12, bold=(kind == "sub"))
        return

    # 删除标题与下一个标题之间的空段落
    cur = hp.getnext()
    while cur is not None and cur is not anchor_el:
        nxt = cur.getnext()
        if cur.tag == qn("w:p") and not "".join(cur.itertext()).strip():
            cur.getparent().remove(cur)
        cur = nxt

    for kind, payload in blocks:
        if kind == "p":
            new_paragraph_before(doc, anchor_el, payload, 12, False, True)
        elif kind == "sub":
            new_paragraph_before(doc, anchor_el, payload, 12, True, False)
        elif kind == "t":
            make_table(doc, payload, anchor_el)
        else:
            raise ValueError(kind)


def build_report(exp_name, out_path, sections, name="________", sid="________",
                 klass="________", date="________"):
    doc = docx.Document(TEMPLATE)
    ps = doc.paragraphs
    set_para_text(ps[3], "实验课程：算法与数据结构\t\t   实验名称：" + exp_name, size=12)
    set_para_text(ps[4], "班    级：" + klass + "\t\t   学    号：" + sid, size=12)
    set_para_text(ps[5], "姓    名：" + name + "\t\t   实验日期：" + date, size=12)

    heads = heading_elements(doc)
    head_keys = [k for k, _ in heads]
    for key, blocks in sections:
        if key not in head_keys:
            raise RuntimeError("找不到分段：" + key)
        fill_section(doc, heads, key, blocks)

    doc.save(out_path)
    return out_path


def main():
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import reports_content as C

    # 报告表头的学生信息
    identity = dict(klass="智能3班", sid="2500305311", name="徐浩淇", date="2026-11-26")

    for exp_name, rel, sections in C.REPORTS:
        out = os.path.join(ROOT, rel)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        build_report(exp_name, out, sections, **identity)
        print("生成:", out)


if __name__ == "__main__":
    main()
