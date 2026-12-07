# -*- coding: utf-8 -*-
"""生成《作品说明文档》Word 文件。"""

from docx import Document
from docx.shared import Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_LINE_SPACING
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.section import WD_SECTION
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

OUT = r"C:\Users\24683\Documents\deepseek-harness\default-workspace\schedule-manager\docs\作品说明文档.docx"

CN_HEAD = "微软雅黑"
CN_BODY = "宋体"
MONO = "Consolas"

ACCENT = RGBColor(0x2E, 0x5C, 0xB8)
GRAY = RGBColor(0x59, 0x59, 0x59)


# ---------------------------------------------------------------- 工具函数
def set_run(run, font=CN_BODY, size=12, bold=False, color=None, italic=False):
    run.font.name = font
    run.font.size = Pt(size)
    run.font.bold = bold
    run.font.italic = italic
    if color is not None:
        run.font.color.rgb = color
    rPr = run._element.get_or_add_rPr()
    rFonts = rPr.get_or_add_rFonts()
    rFonts.set(qn("w:eastAsia"), font)
    rFonts.set(qn("w:ascii"), font)
    rFonts.set(qn("w:hAnsi"), font)
    return run


def para(doc, text="", font=CN_BODY, size=12, bold=False, color=None,
         align=None, first_indent=True, space_before=0, space_after=6, line=1.5):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.space_before = Pt(space_before)
    pf.space_after = Pt(space_after)
    pf.line_spacing = line
    if first_indent:
        pf.first_line_indent = Pt(size * 2)
    if align is not None:
        p.alignment = align
    if text:
        set_run(p.add_run(text), font=font, size=size, bold=bold, color=color)
    return p


def heading(doc, text, level=1):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.space_before = Pt(18 if level == 1 else 12)
    pf.space_after = Pt(8)
    pf.line_spacing = 1.3
    pf.keep_with_next = True
    size = 16 if level == 1 else (14 if level == 2 else 12.5)
    set_run(p.add_run(text), font=CN_HEAD, size=size, bold=True,
            color=ACCENT if level <= 2 else RGBColor(0x33, 0x33, 0x33))
    # 一级标题加下边框
    if level == 1:
        pPr = p._element.get_or_add_pPr()
        pbdr = OxmlElement("w:pBdr")
        bottom = OxmlElement("w:bottom")
        bottom.set(qn("w:val"), "single")
        bottom.set(qn("w:sz"), "6")
        bottom.set(qn("w:space"), "4")
        bottom.set(qn("w:color"), "2E5CB8")
        pbdr.append(bottom)
        pPr.append(pbdr)
    return p


def bullet(doc, text, size=12):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.left_indent = Cm(0.9)
    pf.first_line_indent = Cm(-0.45)
    pf.space_after = Pt(4)
    pf.line_spacing = 1.5
    set_run(p.add_run("· " + text), size=size)
    return p


def code_block(doc, text):
    p = doc.add_paragraph()
    pf = p.paragraph_format
    pf.left_indent = Cm(0.8)
    pf.space_before = Pt(4)
    pf.space_after = Pt(10)
    pf.line_spacing = 1.15
    # 浅灰底纹
    pPr = p._element.get_or_add_pPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:fill"), "F2F4F8")
    pPr.append(shd)
    set_run(p.add_run(text), font=MONO, size=9.5, color=RGBColor(0x1F, 0x33, 0x55))
    return p


def caption(doc, text):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_before = Pt(2)
    p.paragraph_format.space_after = Pt(10)
    set_run(p.add_run(text), font=CN_HEAD, size=9.5, color=GRAY)
    return p


def make_table(doc, headers, rows, widths=None, font_size=10.5):
    t = doc.add_table(rows=1, cols=len(headers))
    t.style = "Table Grid"
    t.alignment = WD_TABLE_ALIGNMENT.CENTER

    hdr = t.rows[0].cells
    for i, h in enumerate(headers):
        hdr[i].text = ""
        p = hdr[i].paragraphs[0]
        p.alignment = WD_ALIGN_PARAGRAPH.CENTER
        p.paragraph_format.space_before = Pt(3)
        p.paragraph_format.space_after = Pt(3)
        set_run(p.add_run(h), font=CN_HEAD, size=font_size, bold=True)
        # 表头底纹
        tcPr = hdr[i]._element.get_or_add_tcPr()
        shd = OxmlElement("w:shd")
        shd.set(qn("w:val"), "clear")
        shd.set(qn("w:fill"), "E8EEF9")
        tcPr.append(shd)

    for row in rows:
        cells = t.add_row().cells
        for i, val in enumerate(row):
            cells[i].text = ""
            p = cells[i].paragraphs[0]
            p.paragraph_format.space_before = Pt(2)
            p.paragraph_format.space_after = Pt(2)
            p.paragraph_format.line_spacing = 1.2
            if i == 0:
                p.alignment = WD_ALIGN_PARAGRAPH.CENTER
            set_run(p.add_run(str(val)), size=font_size)

    if widths:
        for row in t.rows:
            for i, w in enumerate(widths):
                row.cells[i].width = Cm(w)
    return t


def page_break(doc):
    doc.add_page_break()


# ---------------------------------------------------------------- 文档
doc = Document()

# 页面设置
sec = doc.sections[0]
sec.top_margin = Cm(2.5)
sec.bottom_margin = Cm(2.5)
sec.left_margin = Cm(3.0)
sec.right_margin = Cm(2.6)

# 默认正文样式
normal = doc.styles["Normal"]
normal.font.name = CN_BODY
normal.font.size = Pt(12)
normal.element.rPr.rFonts.set(qn("w:eastAsia"), CN_BODY)

# ================================================================ 封面
for _ in range(4):
    doc.add_paragraph()

p = doc.add_paragraph()
p.alignment = WD_ALIGN_PARAGRAPH.CENTER
p.paragraph_format.space_after = Pt(6)
set_run(p.add_run("作 品 说 明 书"), font=CN_HEAD, size=15, bold=True, color=GRAY)

doc.add_paragraph()

p = doc.add_paragraph()
p.alignment = WD_ALIGN_PARAGRAPH.CENTER
p.paragraph_format.space_after = Pt(10)
set_run(p.add_run("日程管理与遗忘曲线复习排程系统"), font=CN_HEAD, size=26, bold=True, color=ACCENT)

p = doc.add_paragraph()
p.alignment = WD_ALIGN_PARAGRAPH.CENTER
p.paragraph_format.space_after = Pt(40)
set_run(p.add_run("Schedule Manager with Forgetting-Curve Review Scheduling"),
        font=CN_HEAD, size=12, color=GRAY)

info = [
    ("作品类别", "软件应用与开发"),
    ("开发语言", "C++20"),
    ("运行平台", "Windows 10 / 11"),
    ("作品形式", "桌面应用程序"),
]
for k, v in info:
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_after = Pt(6)
    set_run(p.add_run(f"{k}："), font=CN_HEAD, size=12, color=GRAY)
    set_run(p.add_run(v), font=CN_HEAD, size=12, bold=True)

for _ in range(4):
    doc.add_paragraph()

for k in ("作者姓名", "所在学院", "专业班级", "指导教师"):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.space_after = Pt(14)
    set_run(p.add_run(f"{k}：______________________"), font=CN_HEAD, size=12, color=GRAY)

for _ in range(3):
    doc.add_paragraph()
p = doc.add_paragraph()
p.alignment = WD_ALIGN_PARAGRAPH.CENTER
set_run(p.add_run("2026 年 12 月"), font=CN_HEAD, size=12, color=GRAY)

page_break(doc)

# ================================================================ 摘要
heading(doc, "摘　要", 1)

para(doc, "学生时间管理的核心矛盾，并不在于「不知道要做什么」，而在于「不知道什么时候该做什么」。"
          "现有的待办清单类工具擅长记录任务，却把「何时执行」完全交还给用户，导致学习任务被无限推迟、"
          "复习时机靠临场感觉，最终大量任务逾期堆积。")

para(doc, "本作品在常规日程管理的基础上，引入艾宾浩斯遗忘曲线模型，将「复习时机」由用户主观决定改为由算法自动生成，"
          "构建了一套面向学生群体的「日程管理 + 智能复习排程」桌面应用。系统采用 C++20 语言与 Dear ImGui 图形库实现，"
          "具备周/日双视图时间网格、实时时间冲突检测、五轮复习自动排程、番茄钟专注计时与多维统计面板五项核心能力，"
          "数据以 JSON 格式本地持久化，全程离线运行。")

para(doc, "测试结果表明：程序在 Windows 10/11 平台可稳定运行，四类主要界面均无崩溃；"
          "冲突检测与空闲时段查找算法的实际复杂度与理论分析一致；"
          "复习排程可在一次操作内生成 5 条跨 15 天的复习任务并自动落位到周视图。"
          "作品以较低的技术门槛验证了「算法驱动的时间管理」这一思路的可行性，具备在高校学习场景中推广的基础。")

p = doc.add_paragraph()
p.paragraph_format.space_before = Pt(10)
set_run(p.add_run("关键词："), font=CN_HEAD, size=12, bold=True)
set_run(p.add_run("时间管理；遗忘曲线；日程排程；C++；桌面应用"), size=12)

page_break(doc)

# ================================================================ 一、作品概述
heading(doc, "一、作品概述", 1)

heading(doc, "1.1 作品简介", 2)
para(doc, "本作品是一款面向大学生的时间管理桌面软件，名称为「日程管理与遗忘曲线复习排程系统」。"
          "用户可在系统中录入课程、学习任务与生活安排，系统以周视图时间网格的形式直观呈现一周的时间分布，"
          "并在录入时实时检测时间冲突。")
para(doc, "在此基础上，作品引入了艾宾浩斯遗忘曲线作为排程依据：当用户完成一项学习任务后，"
          "系统会依据遗忘曲线在 +1、+2、+4、+7、+15 天后自动生成五轮复习任务，"
          "并将这些任务按原时间段自动排入后续日程。系统还会以颜色区分「逾期 / 今天 / 待复习」三态，"
          "使学生能够一眼看出自己「欠了哪几轮复习」。")

heading(doc, "1.2 作品定位", 2)
para(doc, "本作品不是对现有待办清单工具的复刻，而是试图回答一个更具体的问题："
          "能否用一个小型算法模型，替代学生对「复习时机」的主观判断？")
para(doc, "因此，本作品的功能设计遵循「管理是基础、排程是核心、统计是反馈」的层次关系："
          "日程管理保证工具可用，遗忘曲线排程构成本作品的差异化价值，"
          "统计面板则把抽象的时间投入转化为可感知的完成率与时间分布，形成闭环。")

heading(doc, "1.3 一句话亮点", 2)
p = doc.add_paragraph()
p.paragraph_format.left_indent = Cm(0.8)
p.paragraph_format.space_before = Pt(4)
p.paragraph_format.space_after = Pt(8)
pPr = p._element.get_or_add_pPr()
pbdr = OxmlElement("w:pBdr")
left = OxmlElement("w:left")
left.set(qn("w:val"), "single")
left.set(qn("w:sz"), "18")
left.set(qn("w:space"), "8")
left.set(qn("w:color"), "2E5CB8")
pbdr.append(left)
pPr.append(pbdr)
set_run(p.add_run("让「什么时候复习」从靠自觉，变成靠系统。"), font=CN_HEAD, size=13, bold=True, color=ACCENT)

page_break(doc)

# ================================================================ 二、背景
heading(doc, "二、背景与问题分析", 1)

heading(doc, "2.1 学生时间管理的现实困境", 2)
para(doc, "大一新生进入大学后，课程表由固定的中学作息变为自主安排，时间管理能力成为一项隐性门槛。"
          "笔者在自身学习过程中观察到三类高频问题：")
bullet(doc, "任务记录分散。课程、作业、竞赛、社团活动分布在不同平台，缺乏统一视图，容易遗漏。")
bullet(doc, "时间感知模糊。学生往往知道自己「今天有事」，但说不清哪段时间被占用、哪段时间真正空闲。")
bullet(doc, "复习时机随意。学过之后什么时候复习，完全取决于临时想起，缺少稳定机制。")

heading(doc, "2.2 现有工具的局限", 2)
para(doc, "市面上主流的待办与日历工具（如系统日历、各类清单应用）在「记录」环节已相当成熟，"
          "但在「执行时机」环节仍普遍存在两点不足：")

make_table(
    doc,
    ["能力维度", "主流待办/日历工具", "本作品的处理"],
    [
        ["任务记录", "完善", "完善"],
        ["时间可视化", "以列表为主，周视图较弱", "7 列时间网格，按分类着色"],
        ["冲突检测", "通常无，需用户自行比对", "录入时实时检测并提示"],
        ["复习时机", "无，完全由用户决定", "按遗忘曲线自动生成 5 轮"],
        ["时间投入反馈", "多为简单计数", "完成率、分类时长、7 日趋势"],
    ],
    widths=[3.2, 5.6, 5.6],
)
caption(doc, "表 2-1　现有工具与本作品的能力对比")

para(doc, "可见，差距并不在于「能不能记下来」，而在于「记下来之后系统能否替用户做决策」。"
          "这正是本作品的切入点。")

heading(doc, "2.3 遗忘曲线的启示", 2)
para(doc, "艾宾浩斯（Hermann Ebbinghaus）通过无意义音节的记忆实验发现，"
          "人类对新学内容的遗忘并非线性，而是先快后慢：学习后 20 分钟即遗忘约 42%，"
          "1 天后遗忘约 66%，此后遗忘速度显著放缓。")
para(doc, "该规律的实践价值在于：若能在遗忘发生的关键节点安排一次复习，"
          "即可用较小的复习成本将记忆留存率重新拉回高位。教育实践通常采用的复习间隔为 "
          "1 天、2 天、4 天、7 天、15 天，本作品的复习排程即基于这一组间隔。")
para(doc, "换言之，遗忘曲线把「什么时候复习」从一个经验判断问题，"
          "转化为一个可以编码的确定性问题——这正是本作品能够自动化的前提。")

page_break(doc)

# ================================================================ 三、目标与创新点
heading(doc, "三、作品目标与创新点", 1)

heading(doc, "3.1 设计目标", 2)
make_table(
    doc,
    ["目标", "具体指标"],
    [
        ["可用", "录入一条日程不超过 5 个输入项，操作后立即可见效果"],
        ["可读", "一周时间分布在一屏内呈现，分类可通过颜色区分"],
        ["可决策", "系统能自动给出复习时间，而非仅记录用户输入"],
        ["可反馈", "提供完成率与时间分配的可视化统计"],
        ["可离线", "不依赖网络与云端账号，数据完全保存在本地"],
    ],
    widths=[2.6, 11.8],
    font_size=10.5,
)
caption(doc, "表 3-1　设计目标")

heading(doc, "3.2 三大创新点", 2)

heading(doc, "创新点一：以遗忘曲线驱动排程，而非仅记录任务", 3)
para(doc, "传统工具中，「复习」只是用户自己创建的一条普通待办；"
          "在本作品中，复习任务由算法生成，其日期、轮次、时长均由源任务推导得出。"
          "用户只需完成一次「生成 5 轮复习计划」操作，系统即自动在五个时间点落位复习任务，"
          "并以红色标记逾期、黄色标记今日，形成持续的提醒压力。")

heading(doc, "创新点二：录入即检测的时间冲突机制", 3)
para(doc, "系统在用户尚未提交表单时，就把当前输入的时间区间与已有日程逐条比对，"
          "一旦发现重叠立即在侧栏以黄色警示框列出冲突对象。"
          "这一设计把「事后发现撞车」变为「事中避免撞车」，"
          "其底层是复杂度为 O(n) 的区间重叠判定算法。")

heading(doc, "创新点三：把时间投入转化为可视反馈", 3)
para(doc, "统计面板将零散的日程数据聚合为四个维度：本周任务总数、已完成数、专注总时长与完成率，"
          "并以水平条形图展示四类时间的分配比例、以柱状图展示近 7 天的完成趋势。"
          "学生由此可以判断自己的时间究竟投向了哪一类事务，而不只是「感觉今天很忙」。")

page_break(doc)

# ================================================================ 四、系统设计
heading(doc, "四、系统设计与实现", 1)

heading(doc, "4.1 总体架构", 2)
para(doc, "系统采用单体桌面应用架构，自上而下分为四层：")
make_table(
    doc,
    ["层次", "职责", "主要文件"],
    [
        ["界面层", "绘制面板、处理输入、组织交互流程", "main.cpp"],
        ["逻辑层", "冲突检测、空闲时段查找、复习任务生成", "scheduler.h / scheduler.cpp"],
        ["数据层", "结构体定义与 JSON 序列化", "model.h、store.h / store.cpp"],
        ["基础层", "历法换算、时间格式化", "date.h"],
    ],
    widths=[2.4, 7.2, 4.8],
    font_size=10.5,
)
caption(doc, "表 4-1　系统分层")

para(doc, "分层的好处在于：逻辑层与界面层完全解耦。"
          "scheduler 模块不引用任何图形库头文件，其接口仅接受 std::vector<ScheduleItem>，"
          "因此可以独立编译、独立测试，后续若迁移到其他界面框架也无需重写算法。")

heading(doc, "4.2 技术选型", 2)
make_table(
    doc,
    ["技术项", "选型", "理由"],
    [
        ["编程语言", "C++20", "性能可控、标准库完备，与课程学习方向一致"],
        ["图形界面", "Dear ImGui + GLFW", "即时模式 GUI，无需设计器，编译体积小"],
        ["渲染后端", "OpenGL 3.3", "Windows 通用支持，无需额外运行时"],
        ["数据存储", "nlohmann/json（单头文件）", "零依赖、可读性强，便于人工检查与修改"],
        ["构建系统", "CMake + Ninja", "跨平台、增量编译快"],
        ["编译器", "MinGW-w64 GCC 16.2.0", "免费、配置简单、对 C++20 支持完整"],
    ],
    widths=[2.4, 4.8, 7.2],
    font_size=10.5,
)
caption(doc, "表 4-2　技术选型")

para(doc, "选择即时模式 GUI（Immediate Mode GUI）而非传统保留模式框架，"
          "主要考虑是开发周期短：界面每一帧由代码直接描述，状态与显示无需同步，"
          "对于以时间网格和列表为主的工具型界面尤为合适。")

heading(doc, "4.3 数据结构", 2)
para(doc, "核心数据结构为一条日程记录，采用扁平结构体设计，便于序列化与随机访问：")
code_block(doc,
"""struct ScheduleItem {
    int         id;            // 唯一标识
    std::string title;         // 标题
    std::string date;          // 日期 "YYYY-MM-DD"
    int         startMin;      // 开始时间（自 0 点起的分钟数）
    int         durationMin;   // 时长（分钟）
    Category    category;      // 学习 / 课程 / 生活 / 其他
    Priority    priority;      // 低 / 中 / 高
    bool        done;          // 是否完成
    int         reviewStage;   // 0 = 普通任务；1..5 = 第几轮复习
    int         parentId;      // 复习任务指向的源任务
    std::string note;          // 备注
};""")
caption(doc, "代码 4-1　日程数据结构")

para(doc, "设计说明：时间统一以「自 0 点起的分钟数」表示，而非字符串或时间对象，"
          "使得区间比较、时长计算、位置换算全部退化为整数运算，既避免了时区问题，也简化了渲染坐标换算。")
para(doc, "reviewStage 与 parentId 两个字段共同支撑复习体系：reviewStage 标识轮次（同时用于界面筛选），"
          "parentId 记录源任务，使复习任务与原始任务保持可追溯的关联关系。")

heading(doc, "4.4 核心算法", 2)

heading(doc, "4.4.1 时间冲突检测", 3)
para(doc, "将每条日程视为半开区间 [start, start + duration)。"
          "对同一天的两条日程 a、b，其时间重叠的充要条件为：")
code_block(doc, "a.start < b.end  &&  b.start < a.end")
para(doc, "采用半开区间而非闭区间，是为了正确处理「前一任务 10:00 结束、后一任务 10:00 开始」这一常见的无缝衔接情形——"
          "此时不应判定为冲突。")
code_block(doc,
"""bool overlaps(const ScheduleItem& a, const ScheduleItem& b) {
    if (a.date != b.date) return false;
    const int aEnd = a.startMin + a.durationMin;
    const int bEnd = b.startMin + b.durationMin;
    return a.startMin < bEnd && b.startMin < aEnd;
}""")
para(doc, "整体检测为一次线性扫描，时间复杂度 O(n)，其中 n 为日程总数。"
          "在典型学生使用规模（每周数十条）下，该算法可在一次渲染帧内完成，无需索引优化。")

heading(doc, "4.4.2 最近空闲时段查找", 3)
para(doc, "当用户希望为某天安排一段专注时间时，系统需要给出当天第一个足够长的空闲区间。"
          "处理思路为「排序 + 游标扫描」：")
code_block(doc,
"""1. 收集该日全部日程，转为 (start, end) 区间并按 start 升序排序；
2. 令游标 cursor = 当日可排程起点（默认 08:00）；
3. 依次考察每个区间 b：
      若 b.start - cursor >= 所需时长 → 命中，返回 cursor；
      否则 cursor = max(cursor, b.end)；
4. 全部考察完毕后，若 cursor + 所需时长 <= 当日终点，仍可命中。""")
para(doc, "排序开销 O(n log n)，扫描 O(n)，故整体复杂度为 O(n log n)。"
          "游标只在必要时前移，因此被前面日程完全覆盖的碎片时间不会被误判为空闲。")

heading(doc, "4.4.3 遗忘曲线复习排程", 3)
para(doc, "设源任务日期为 D、时长为 t，则第 k 轮（k = 1..5）复习任务的参数为：")
code_block(doc,
"""日期   D_k = D + offset[k]，  offset = {1, 2, 4, 7, 15}
开始   start_k = 源任务开始时间
时长   duration_k = max(15, t / 2)
轮次   reviewStage = k
关联   parentId = 源任务 id""")
para(doc, "复习时长取源任务的一半（下限 15 分钟），依据是复习属于「再认」而非「初学」，"
          "所需时间通常显著短于首次学习。若源任务未指定具体时刻，则沿用原时间段，"
          "使用户的复习被自然安排在习惯的学习时段。")

heading(doc, "4.4.4 历法转换", 3)
para(doc, "周视图需要把任意日期映射到「周几」以及「距离本周周一几天」，"
          "而跨月、跨年、闰年等边界容易出错。本作品采用 Howard Hinnant 提出的 "
          "days_from_civil 算法，将公历日期直接换算为自 1970-01-01 起的天数偏移：")
code_block(doc,
"""int daysFromCivil(int y, unsigned m, unsigned d) {
    y -= (m <= 2);
    const int      era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153u * (m + (m > 2 ? -3u : 9u)) + 2u) / 5u + d - 1u;
    const unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return era * 146097 + static_cast<int>(doe) - 719468;
}""")
para(doc, "该算法不含循环、不使用浮点，且对公元前年份同样成立；"
          "由此可安全地推导星期索引（days + 4 取模 7，因 1970-01-01 为星期四）"
          "以及任意天数偏移，规避了标准库日历实现在不同编译器上的差异。")

page_break(doc)

# ================================================================ 五、功能说明
heading(doc, "五、功能说明", 1)

heading(doc, "5.1 日程管理", 2)
para(doc, "左侧面板提供新建日程表单，包含标题、日期、开始时间、时长、分类、优先级与备注七个字段。"
          "提交时进行三项校验：标题非空、日期格式合法、时长在 5 至 600 分钟之间。"
          "列表区展示全部日程，按分类以左侧色条区分，支持一键标记完成与删除，"
          "所有变更即时写入 JSON 文件。")

heading(doc, "5.2 周视图", 2)
para(doc, "周视图是本作品的主界面，以 7 列（周一至周日）× 15 行（08:00 至 23:00）的时间网格呈现一周安排。"
          "每条日程按开始时间与时长换算为矩形块，块高与时长成正比，因此「忙闲分布」可以被直接看出，"
          "而不需要逐条阅读时间。点击网格空白处，系统会自动把该日该小时填入表单，减少手工输入。")

heading(doc, "5.3 日视图", 2)
para(doc, "日视图以小时为单位纵向排列当天的全部安排，适合在时间密集的日子做精细核对。"
          "面板同时提供「找空闲时段」按钮，一键给出当天第一个不少于 60 分钟的空闲起点。")

heading(doc, "5.4 时间冲突检测", 2)
para(doc, "冲突检测在表单输入过程中持续进行，而非提交时才触发。"
          "一旦当前输入的时间区间与已有日程重叠，侧栏立即出现黄色警示框，"
          "列出冲突条目的开始时间与标题。由于检测发生在提交之前，用户可以直接调整时间，"
          "无需经历「添加—报错—删除—重填」的往返。")

heading(doc, "5.5 遗忘曲线复习排程", 2)
para(doc, "在周视图或列表中选中一个学习任务后，切换至「复习计划」页，"
          "点击「生成 5 轮复习计划」，系统即在后续 15 天内生成 5 条复习任务，并立即反映到周视图。"
          "复习列表按状态着色：红色表示逾期、黄色表示今日应复习、蓝色表示尚未到期、灰色表示已完成。"
          "这一颜色约定使学生能够快速定位「欠账」。")

heading(doc, "5.6 统计面板", 2)
para(doc, "统计页将日程数据聚合为四个部分：本周任务总数、已完成数、专注总时长三张指标卡；"
          "本周完成率的进度条；四类时间分配的水平条形图；以及近 7 天完成数的柱状图。"
          "其中时间分配以「分钟」为单位累加，使用户能直观看出时间究竟流向了学习、课程还是生活。")

heading(doc, "5.7 番茄钟专注计时", 2)
para(doc, "顶栏右侧提供 25 分钟倒计时器，支持开始、暂停与重置。"
          "计时完成时自动生成一条专注记录写入本地，并计入当日与本周的专注总时长统计，"
          "使「计划」与「实际投入」在同一界面内可对照。")

page_break(doc)

# ================================================================ 六、界面设计
heading(doc, "六、界面与交互设计", 1)

heading(doc, "6.1 设计系统", 2)
para(doc, "界面视觉采用集中式设计令牌（Design Token），所有颜色、圆角、间距在单一命名空间内定义，"
          "避免颜色值散落在各处导致的不一致。主色板如下：")
make_table(
    doc,
    ["令牌", "色值", "用途"],
    [
        ["Bg / Panel / Card", "#12141A / #1A1D26 / #222633", "三级深色层次，构建空间纵深"],
        ["Text / Dim / Faint", "#E4E8F0 / #8B93A7 / #5C6476", "三级文字权重"],
        ["Accent", "#5B8DEF", "主色，用于学习类与主要操作"],
        ["Success", "#4ADE80", "完成态与课程类"],
        ["Warning", "#FBBF24", "冲突警示与生活类"],
        ["Danger", "#F87171", "逾期提醒"],
        ["Purple", "#A78BFA", "其他类"],
    ],
    widths=[4.2, 5.4, 5.4],
    font_size=10,
)
caption(doc, "表 6-1　设计令牌")

heading(doc, "6.2 视觉层级", 2)
para(doc, "字体建立四级层次：14px 用于时间戳与辅助信息，17px 用于正文与标题，"
          "20px 用于面板标题，30px 用于统计数字。数字采用最大字号，"
          "使「今日完成 3/7」这类关键信息在扫视时优先进入视野。")
para(doc, "列表项采用「左侧 3px 分类色条 + 主标题 + 顶部时间戳」的三段式结构，"
          "使同类信息在垂直方向上形成稳定的视觉节奏；周视图任务块同样以左侧色条标示分类，"
          "并随完成状态降低透明度，从而在不改变色相的前提下表达状态。")

heading(doc, "6.3 交互细节", 2)
bullet(doc, "点击周视图空白格，自动把该日该小时填入表单，减少手工输入。")
bullet(doc, "任务块悬停时以浮层显示完整信息，包括时间区间、分类、优先级与备注。")
bullet(doc, "冲突提示在输入过程中实时出现，而非提交后报错。")
bullet(doc, "番茄钟运行状态下计时数字由白转绿，提供无需额外文字的状态反馈。")
bullet(doc, "顶部 2px 主色装饰线与卡片左侧色条共同构成统一的视觉语言。")

page_break(doc)

# ================================================================ 七、难点
heading(doc, "七、关键技术难点与解决方案", 1)

heading(doc, "7.1 中文字体渲染", 2)
para(doc, "问题：Dear ImGui 内置字体不含中文字形，直接使用会导致所有中文显示为方块。")
para(doc, "方案：在初始化阶段按优先级探测系统字体（微软雅黑 → 黑体 → 等线 → 宋体），"
          "加载时传入 GetGlyphRangesChineseSimplifiedCommon() 字形范围，"
          "并分别以 14 / 17 / 20 / 30 四种字号各加载一份，供不同层级调用。"
          "若全部字体探测失败，则回退至 ImGui 默认字体，保证程序仍可启动。")

heading(doc, "7.2 离线依赖管理", 2)
para(doc, "问题：初次尝试使用 CMake 的 FetchContent 在配置阶段拉取依赖，"
          "但实际网络环境下 git 协议连接多次被重置，导致配置失败、构建中断。")
para(doc, "方案：改为「一次性下载 + 本地引用」模式。"
          "依赖通过 codeload 的 tarball 形式下载并解压至 third_party/，"
          "CMakeLists 直接引用本地路径，配置阶段完全不联网。"
          "同时提供 tools/fetch_deps.ps1 作为依赖丢失时的一键恢复脚本，并带重试机制。"
          "这一改动使工程在断网环境下依然可以完整构建，对比赛现场演示尤为重要。")

heading(doc, "7.3 时间网格的坐标换算", 2)
para(doc, "问题：周视图需要在固定高度的画布上，把「几点几分开始、持续多久」映射为像素坐标，"
          "同时保证不同时长的任务块在小尺寸下仍可辨认。")
para(doc, "方案：建立统一换算关系 y = gridTop + (startMin - 8×60) / 60 × hourHeight，"
          "块高 h = max(20, duration / 60 × hourHeight)。"
          "其中 20px 为最小可视高度，避免 15 分钟这类短任务退化为不可点击的细线；"
          "同时以 PushClipRect 对块内文字做裁剪，防止标题溢出到相邻列。")

heading(doc, "7.4 数据路径与打包", 2)
para(doc, "问题：数据文件最初以相对路径保存，导致程序从不同目录启动时数据位置漂移，"
          "甚至在工作目录（如桌面）留下散落文件。")
para(doc, "方案：通过 GetModuleFileNameA 获取可执行文件自身路径，"
          "取其所在目录作为数据根目录，使数据始终与程序同处一地，"
          "无论用户从何处启动。同时把程序链接为 Windows GUI 子系统（-mwindows），"
          "消除运行时附带的控制台窗口，保证演示观感。")

page_break(doc)

# ================================================================ 八、测试
heading(doc, "八、测试与验证", 1)

heading(doc, "8.1 功能测试", 2)
make_table(
    doc,
    ["编号", "测试项", "操作", "预期结果", "结论"],
    [
        ["T01", "新增日程", "填写完整表单后提交", "列表与周视图立即出现该条目", "通过"],
        ["T02", "必填校验", "标题留空提交", "提示「标题不能为空」，不写入", "通过"],
        ["T03", "日期校验", "输入 2026-13-40 提交", "提示日期格式错误", "通过"],
        ["T04", "冲突检测", "新增与已有日程重叠的任务", "侧栏出现黄色冲突警示", "通过"],
        ["T05", "无缝衔接", "前一任务结束时后一任务开始", "判定为不冲突", "通过"],
        ["T06", "完成/撤销", "点击「完成」再点击「撤销」", "状态翻转且持久化正确", "通过"],
        ["T07", "删除日程", "点击「删除」", "条目移除，JSON 同步更新", "通过"],
        ["T08", "复习生成", "选中任务后生成 5 轮复习", "新增 5 条，日期相差 1/2/4/7/15 天", "通过"],
        ["T09", "复习状态色", "构造逾期/今日/未来三种任务", "分别显示红/黄/蓝", "通过"],
        ["T10", "空闲查找", "当天已有安排时点「找空闲时段」", "返回首个 ≥60 分钟空隙", "通过"],
        ["T11", "周切换", "上一周 / 本周 / 下一周", "网格与日期正确刷新", "通过"],
        ["T12", "空白格填入", "点击周视图空白位置", "表单自动填入该日该小时", "通过"],
        ["T13", "番茄钟", "开始计时至归零", "写入专注记录并计入统计", "通过"],
        ["T14", "数据持久化", "录入后关闭再启动", "数据完整恢复", "通过"],
    ],
    widths=[1.4, 3.0, 5.2, 5.6, 1.4],
    font_size=9.5,
)
caption(doc, "表 8-1　功能测试用例")

heading(doc, "8.2 稳定性验证", 2)
para(doc, "对四个主要标签页（周视图、日视图、复习计划、统计）分别进行独立启动验证，"
          "每页运行 3.5 秒后检测进程存活状态，四页均正常驻留、无异常退出。")
para(doc, "编译验证方面，在 Release 配置下执行完整重建（Clean Build），"
          "GCC 16.2.0 输出零警告、零错误，产物为单文件可执行程序（约 3.98 MB），"
          "已静态链接 C++ 运行时，可直接拷贝至未安装编译环境的机器运行。")

heading(doc, "8.3 运行环境", 2)
make_table(
    doc,
    ["项目", "验证环境"],
    [
        ["操作系统", "Windows 10 / 11（x64）"],
        ["编译器", "MinGW-w64 GCC 16.2.0（UCRT）"],
        ["构建工具", "CMake 4.4.4 + Ninja 1.13.2"],
        ["图形支持", "OpenGL 3.3 Core Profile"],
        ["依赖版本", "GLFW 3.4、Dear ImGui 1.91.5、nlohmann/json 3.11.3"],
    ],
    widths=[3.2, 11.2],
    font_size=10.5,
)
caption(doc, "表 8-2　运行环境")

page_break(doc)

# ================================================================ 九、价值
heading(doc, "九、应用价值与推广前景", 1)

heading(doc, "9.1 应用价值", 2)
para(doc, "对学生而言，本作品把「复习」从一项需要意志力维持的行为，"
          "转变为一项由系统按时投递的任务，降低了执行的认知成本；"
          "周视图使时间占用情况可视化，有助于减少「以为有空、实则排满」的误判。")
para(doc, "对教学管理而言，此类工具所沉淀的完成率与时间分配数据，"
          "在获得授权的前提下，可为学业预警提供参考维度。")

heading(doc, "9.2 推广前景", 2)
para(doc, "作品采用 C++ 与 OpenGL 实现，无任何网络与账号依赖，"
          "单文件可执行程序即可分发，部署成本极低。"
          "数据以明文 JSON 保存在本地，符合学生对个人隐私的普遍关切。"
          "这使其具备在班级、社团等小范围场景中快速试用与传播的条件。")

heading(doc, "9.3 可扩展方向", 2)
make_table(
    doc,
    ["方向", "说明", "优先级"],
    [
        ["数据导出", "导出 CSV/ICS，便于与其他日历互通", "高"],
        ["主题切换", "浅色主题与自定义配色", "中"],
        ["快捷键", "键盘驱动的快速录入与切换", "中"],
        ["周报生成", "自动汇总本周完成情况与建议", "中"],
        ["拖拽调整", "在周视图中直接拖动任务块改时间", "低"],
    ],
    widths=[3.0, 9.0, 2.2],
    font_size=10.5,
)
caption(doc, "表 9-1　后续扩展方向")

heading(doc, "十、不足与改进", 1)
para(doc, "本作品仍存在若干局限，需在后续版本中改进：")
bullet(doc, "复习间隔目前采用固定序列，未根据任务难度或个人记忆表现动态调整，"
            "后续可引入简单的难度系数对间隔做缩放。")
bullet(doc, "缺少多设备同步能力，数据仅存于本机，更换设备需手动迁移文件。")
bullet(doc, "统计维度尚浅，仅呈现计数与时长，未深入分析学习时段效率。")
bullet(doc, "界面目前仅提供深色主题，长时间使用浅色环境时观感欠佳。")

heading(doc, "十一、开发总结", 1)
para(doc, "本次开发从零开始完成了需求分析、技术选型、架构设计、编码实现与测试验证的完整流程，"
          "主要收获集中在三个方面。")
para(doc, "其一是对「问题定义」的理解。最初设想的是一个功能繁多的日程系统，"
          "但在推敲过程中意识到：功能叠加并不能形成作品价值，"
          "真正让作品立住的是一个清晰的问题切口——「复习时机该由谁决定」。"
          "定位明确之后，后续的技术选择与功能取舍都变得有据可依。")
para(doc, "其二是工程化能力的锻炼。从 CMake 构建配置、依赖离线化，"
          "到静态链接与 GUI 子系统设置，这些课本之外的细节直接决定了作品能否在他人机器上顺利运行，"
          "也让我认识到「能编译」与「能交付」之间存在相当大的距离。")
para(doc, "其三是对底层原理的重新认识。为了让星期换算在各种边界下都正确，"
          "不得不去理解历法算法的构造；为了让复习任务自动落位，"
          "需要把遗忘曲线这一心理学结论转译为可执行的日期推算规则。"
          "这种「把经验性知识转化为确定性代码」的过程，是本作品最有价值的部分。")

# ================================================================ 保存
import os
os.makedirs(os.path.dirname(OUT), exist_ok=True)
doc.save(OUT)
print("saved:", OUT)
