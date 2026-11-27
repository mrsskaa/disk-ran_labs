import csv
import json
import re
import tempfile
from copy import deepcopy
from decimal import Decimal, ROUND_HALF_UP
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from docx import Document
from docx.shared import Cm, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from lxml import etree as E

ROOT=Path(__file__).resolve().parents[1]
RESULTS=ROOT/'results'
T=list(csv.DictReader((RESULTS/'timings_summary.csv').open()))
M=list(csv.DictReader((RESULTS/'memory_summary.csv').open()))
P=list(csv.DictReader((RESULTS/'profile_summary.csv').open()))
REF=ROOT/'assets/format_reference.docx'
W='http://schemas.openxmlformats.org/wordprocessingml/2006/main'

def number(x,d=3):
    return format(Decimal(str(x)).quantize(Decimal(1).scaleb(-d),rounding=ROUND_HALF_UP),f'.{d}f').replace('.',',')

def timing(n,op,length=16):
    return next(x for x in T if int(x['n'])==n and int(x['key_length'])==length and x['operation']==op)

def memory(n,mode):
    return next(x for x in M if int(x['n'])==n and int(x['key_length'])==16 and x['mode']==mode)

def font(run,size=12,bold=False,italic=False,name='Times New Roman'):
    run.font.name=name
    run.font.size=Pt(size)
    run.font.bold=bold
    run.font.italic=italic
    run.font.color.rgb=RGBColor(0,0,0)
    rf=run._element.get_or_add_rPr().rFonts
    for key in list(rf.attrib):
        if 'theme' in key.lower():del rf.attrib[key]
    for key in ['ascii','hAnsi','cs','eastAsia']:rf.set(qn('w:'+key),name)

def paragraph(doc,text,size=12,spacing=1.5,indent=True):
    p=doc.add_paragraph()
    p.alignment=WD_ALIGN_PARAGRAPH.JUSTIFY
    f=p.paragraph_format
    f.line_spacing=spacing
    f.space_before=Pt(0)
    f.space_after=Pt(6)
    f.first_line_indent=Cm(1.25 if indent else 0)
    f.widow_control=True
    font(p.add_run(text),size)
    return p

def heading(doc,text,new=False):
    p=doc.add_paragraph(style='Heading 1')
    p.alignment=WD_ALIGN_PARAGRAPH.CENTER
    p.paragraph_format.page_break_before=new
    p.paragraph_format.keep_with_next=True
    p.paragraph_format.space_before=Pt(6)
    p.paragraph_format.space_after=Pt(10)
    p.paragraph_format.line_spacing=1
    font(p.add_run(text),16,True)
    return p

def sub(doc,text):
    p=paragraph(doc,text,13,1,False)
    p.paragraph_format.space_before=Pt(6)
    p.paragraph_format.keep_with_next=True
    for r in p.runs:r.bold=True
    return p

def code(doc,text,size=9.5):
    p=paragraph(doc,text,size,1,False)
    p.alignment=WD_ALIGN_PARAGRAPH.LEFT
    p.paragraph_format.keep_together=True
    for r in p.runs:font(r,size,name='Courier New')
    return p

def table(doc,headers,rows,widths,size=10.5):
    t=doc.add_table(rows=1,cols=len(headers))
    t.autofit=False
    t.alignment=WD_TABLE_ALIGNMENT.CENTER
    borders=OxmlElement('w:tblBorders')
    for side in ['top','left','bottom','right','insideH','insideV']:
        e=OxmlElement('w:'+side)
        for a,v in [('val','single'),('sz','4'),('color','777777')]:e.set(qn('w:'+a),v)
        borders.append(e)
    t._tbl.tblPr.append(borders)
    for i,w in enumerate(widths):t.columns[i].width=Cm(w)
    for index,values in enumerate([headers]+rows):
        row=t.rows[0] if index==0 else t.add_row()
        trpr=row._tr.get_or_add_trPr()
        trpr.append(OxmlElement('w:cantSplit'))
        if index==0:trpr.append(OxmlElement('w:tblHeader'))
        for j,(c,value) in enumerate(zip(row.cells,values)):
            c.width=Cm(widths[j])
            c.vertical_alignment=WD_CELL_VERTICAL_ALIGNMENT.CENTER
            pr=c._tc.get_or_add_tcPr()
            margins=OxmlElement('w:tcMar')
            for side in ['top','bottom','left','right']:
                e=OxmlElement('w:'+side);e.set(qn('w:w'),'45');e.set(qn('w:type'),'dxa');margins.append(e)
            pr.append(margins)
            if index==0:
                e=OxmlElement('w:shd');e.set(qn('w:fill'),'E6E6E6');pr.append(e)
            c.text=str(value)
            p=c.paragraphs[0]
            p.alignment=WD_ALIGN_PARAGRAPH.LEFT if j==0 else WD_ALIGN_PARAGRAPH.CENTER
            p.paragraph_format.line_spacing=1
            p.paragraph_format.space_after=Pt(1)
            p.paragraph_format.space_before=Pt(1)
            p.paragraph_format.first_line_indent=Cm(0)
            for r in p.runs:font(r,size,index==0)
    gap=doc.add_paragraph()
    gap.paragraph_format.line_spacing=Pt(1)
    gap.paragraph_format.space_after=Pt(4)
    font(gap.add_run(''),1)
    return t

def cover():
    doc=Document(REF)
    replacements={
        'Лабораторная работа №2':'Лабораторная работа G',
        'по дисциплине «Операционные системы и архитектура компьютера»':'по дисциплине «Дискретный анализ»',
        'на тему: «Взаимодействие процессов через каналы»':'на тему: «Отчёт + качество программ»',
        'Вариант 10':'Исследование AVL-словаря',
        'Проверил: Ефимов Д. А.':'Проверил: Сахарин Н. А.',
        'Дата сдачи: __________________':'Дата сдачи: 20.11.2026'
    }
    ps=list(doc.paragraphs)+[p for t in doc.tables for row in t.rows for c in row.cells for p in c.paragraphs]
    for p in ps:
        if p.text in replacements:
            value=replacements[p.text]
            if p.runs:
                p.runs[0].text=value
                for r in p.runs[1:]:r.text=''
    return doc

def save(doc,path,reference=False):
    doc.core_properties.author='Бурцева Мария Артемовна'
    with tempfile.TemporaryDirectory() as td:
        tmp=Path(td)/'document.docx'
        doc.save(tmp)
        with ZipFile(tmp) as z:parts={n:z.read(n) for n in z.namelist()}
    if reference:
        allowed={'word/document.xml','word/_rels/document.xml.rels','docProps/core.xml','[Content_Types].xml','word/settings.xml'}
        with ZipFile(REF) as z:
            for n in z.namelist():
                if n not in allowed:parts[n]=z.read(n)
    settings=E.fromstring(parts['word/settings.xml'])
    e=settings.find('{'+W+'}updateFields')
    if e is None:e=E.SubElement(settings,'{'+W+'}updateFields')
    e.set('{'+W+'}val','true')
    parts['word/settings.xml']=E.tostring(settings,encoding='UTF-8',xml_declaration=True,standalone=True)
    with ZipFile(path,'w',ZIP_DEFLATED) as z:
        for n,data in parts.items():z.writestr(n,data)

r=cover()
r.core_properties.title='Лабораторная работа G Отчёт и качество программ'

def text(value):
    return paragraph(r,value,12,1.1)

def section(title,anchor,new=True):
    p=heading(r,title,new)
    start=OxmlElement('w:bookmarkStart')
    start.set(qn('w:id'),str(len(r.paragraphs)))
    start.set(qn('w:name'),anchor)
    end=OxmlElement('w:bookmarkEnd');end.set(qn('w:id'),start.get(qn('w:id')))
    p._p.insert(0,start);p._p.append(end)

def toc_line(title,page,anchor):
    p=paragraph(r,'',12,1.5,False)
    p.alignment=WD_ALIGN_PARAGRAPH.LEFT
    tabs=OxmlElement('w:tabs');tab=OxmlElement('w:tab')
    for key,value in [('val','right'),('leader','dot'),('pos','9354')]:tab.set(qn('w:'+key),value)
    tabs.append(tab);p._p.get_or_add_pPr().append(tabs)
    h=OxmlElement('w:hyperlink');h.set(qn('w:anchor'),anchor)
    run=OxmlElement('w:r');t=OxmlElement('w:t');t.text=title
    run.append(t);h.append(run);p._p.append(h)
    font(p.add_run('\t'+str(page)),12)
    pr=OxmlElement('w:rPr')
    size=OxmlElement('w:sz');size.set(qn('w:val'),'24');pr.append(size)
    color=OxmlElement('w:color');color.set(qn('w:val'),'000000');pr.append(color)
    fonts=OxmlElement('w:rFonts')
    fonts.set(qn('w:ascii'),'Times New Roman');fonts.set(qn('w:hAnsi'),'Times New Roman');pr.append(fonts)
    run.insert(0,pr)

heading(r,'Содержание',True)
for title,page,anchor in [
    ('1 Цель и дневник работы',3,'purpose'),
    ('2 Программа и проверка',4,'program'),
    ('3 Исправления',5,'changes'),
    ('4 Замеры времени',6,'timings'),
    ('5 Профилирование и память',7,'memory'),
    ('6 Вывод',8,'conclusion'),
    ('Источники',9,'sources')
]:toc_line(title,page,anchor)

section('1 Цель и дневник работы','purpose',True)
text('Цель - проверить скорость и память AVL-словаря, улучшить программу и сравнить две версии [1]. Словарь на C++17 добавляет, ищет и удаляет слова без учёта регистра, сохраняет их в файл и загружает обратно.')
table(r,['Дата','Этап работы'],[
    ['20.11.2026','Сохранена исходная версия, подготовлены тесты и замеры.'],
    ['20.11.2026','Проверены Load и Save, внесены исправления в отдельный файл.'],
    ['20.11.2026','Повторены проверки, измерены время и память, снят профиль функций.']
],[2.6,13.9],10.5)
section('2 Программа и проверка','program')
text('Меньшие ключи находятся слева, большие - справа. Повороты удерживают разницу высот не больше одного. Поиск, вставка и удаление имеют сложность O(log N) при фиксированной длине слов. Полный код приложен; здесь структура и функции по шаблону [2].')
source=(ROOT/'src/avl_after.cpp').read_text()
node=source[source.index('struct Node {'):source.index('};',source.index('struct Node {'))+2]
code(r,node,9)
table(r,['Функции','Назначение'],[
    ['getHeight, updateHeight; rotateRight, rotateLeft, balance','Высота, повороты и балансировка'],
    ['insert, erase, find','Вставка, удаление, поиск'],
    ['saveNodes, save; validKey, validKeys','Запись файла и проверка ключей'],
    ['load, buildBalanced, clearChain','Чтение файла, построение дерева и очистка цепочки'],
    ['clear, toLower, main','Очистка дерева, регистр букв, обработка команд']
],[8.5,8],10)
sub(r,'Пример запуска')
table(r,['Команда','Ответ'],[
    ['+ Apple 10','OK'],['apple','OK: 10'],['! Save build/demo.bin','OK'],
    ['- apple','OK'],['! Load build/demo.bin','OK'],['APPLE','OK: 10']
],[11,5.5],10.5)
text('Выполнены 50 000 случайных операций со сверкой по std::map, 50 циклов Save/Load, тесты обрезанных и неверных файлов. Проверены баланс, высоты, крайние длины слов и совместимость двух версий. Ошибок в этих проверках нет.')

section('3 Исправления','changes',True)
text('Load раньше вставлял каждое слово через insert за O(N log N). Слова в файле уже отсортированы, поэтому теперь из них собирается цепочка, а затем сбалансированное дерево за O(N). Пример: из a, b, c, d, e корнем становится c, по два узла уходят влево и вправо. При ошибке чтения новая цепочка удаляется, старое дерево остаётся.')
text('Save теперь проверяет длину 1..256 и буквы a-z до открытия файла. Без проверки ключ из 257 букв записывался с ответом OK, но файл не загружался. Это защита от неверного входа; на допустимых ключах проблема не проявлялась.')
section('4 Замеры времени','timings')
text('Среда: Apple M5, 16 GiB, macOS 26.5 ARM64, Apple clang 21, C++17, -O2 -g. Данные у версий одинаковые: ключи по 16 букв, случайный порядок. После прогрева выполнены семь запусков; в таблице медианы в мс. steady_clock измеряет N вставок, поисков или удалений, один Save или Load. Подготовка данных и печать исключены.')
ops=[('Вставка','insert'),('Поиск есть','find_hit'),('Поиск нет','find_miss'),('Удаление','erase'),('Save','save'),('Load пустой','load'),('Load замена','load_replace')]
rows=[]
for label,op in ops:
    row=[label]
    for n in [10000,100000,1000000]:
        x=timing(n,op)
        row.append(number(x['before_median_ms'])+' / '+number(x['after_median_ms']))
    rows.append(row)
table(r,['Операция','10 тыс. до / после','100 тыс. до / после','1 млн до / после'],rows,[3.9,4.2,4.2,4.2],10)
p=r.add_paragraph();p.alignment=WD_ALIGN_PARAGRAPH.CENTER
p.paragraph_format.space_after=Pt(0)
p.add_run().add_picture(str(ROOT/'figures/load_scaling.png'),width=Cm(9))
p=paragraph(r,'Load в пустой словарь; обе оси логарифмические',10,1,False)
p.alignment=WD_ALIGN_PARAGRAPH.CENTER
x=timing(1000000,'load');y=timing(1000000,'save')
text('На миллионе ключей Load ускорился в '+number(x['speedup'],2)+' раза: '+number(x['before_median_ms'])+' → '+number(x['after_median_ms'])+' мс. Save замедлился из-за проверки: '+number(y['before_median_ms'])+' → '+number(y['after_median_ms'])+' мс. Код вставки, поиска и удаления не менялся; удаление выполнялось после Load, поэтому могло зависеть от формы нового дерева.')
text('Дополнительно для 100 000 ключей по 256 букв Load: '+number(timing(100000,'load',256)['before_median_ms'])+' → '+number(timing(100000,'load',256)['after_median_ms'])+' мс. Кэш ОС не очищался, fsync не вызывался: измерена работа с файловым кэшем. Все повторы сохранены в CSV.')

section('5 Профилирование и память','memory',True)
bp=sum(float(p['percent']) for p in P if p['version']=='before' and (p['function'].startswith('insert(') or p['function'].startswith('balance(')))
ap=next(p for p in P if p['version']=='after' and p['function'].startswith('buildBalanced('))
text('На Mac использован sample - аналог gprof. Он наблюдал повторный Load 100 000 записей в течение 5 секунд с шагом 1 мс. Профиль подтвердил затраты на повторные вставки. Доли относятся к выборкам выполняемой функции, а не к числу вызовов.')
table(r,['Версия','Результат профилирования'],[
    ['До','insert и balance: '+number(bp,2)+'% выборок вместе'],
    ['После','buildBalanced: '+number(ap['percent'],2)+'%; insert и balance в сводке Load нет']
],[2.5,14],10.5)
text('Пик RSS - наибольшая память процесса в ОЗУ. Для каждого варианта сделаны три запуска, ниже медианы. Измерялась сама программа без генератора. MiB = 1 048 576 байт.')
rows=[]
for n in [10000,100000,1000000]:
    a=memory(n,'single');b=memory(n,'replace')
    rows.append([f'{n:,}'.replace(',',' '),number(a['before_median_mib'])+' / '+number(a['after_median_mib']),number(b['before_median_mib'])+' / '+number(b['after_median_mib'])])
table(r,['Число ключей','Один Load до / после, MiB','Замена до / после, MiB'],rows,[3,6.75,6.75],10.5)
text('Память почти не изменилась. При замене некоторое время живут два дерева, поэтому пик почти удваивается. AddressSanitizer и UBSan не выдали диагностик; leaks показал 0 утечек и 0 потерянных байт в обеих версиях. Проверки памяти выполнялись отдельно от замеров скорости. В этой сборке Apple утечки проверяет leaks, так как ASan их поиск не поддерживает [3, 4].')
section('6 Вывод','conclusion')
text('Использование готового порядка ключей ускорило Load примерно в 4,26 раза на миллионе коротких слов. Проверка Save защищает файл от неверных ключей, но требует времени. Ответы проверены по эталону; ошибок памяти на выполненных тестах не найдено.')
text('Ограничения сохранены: Load отсутствующего или нулевого файла очищает словарь; AVL1 может не заметить обрыв между записями. Формат зависит от порядка байтов компьютера, а Save не защищён от обрыва записи при ошибке диска.')
code(r,'Показ: sh scripts/demo.sh\nПовтор всех проверок и замеров: sh scripts/reproduce.sh',9)
paragraph(r,'Полный повтор на macOS заменяет results; перед запуском сохраните эту папку. Исходники, CSV и журналы приложены к отчёту.',10.5,1.1,False)
section('Источники','sources')
for value in [
    '1. Условие лабораторной G «Отчёт + качество программ», предоставленное 20.11.2026.',
    '2. Шаблон курса: https://github.com/toshunster/MAI-da/tree/master/report_pattern',
    '3. Документация LLVM: https://clang.llvm.org/docs/AddressSanitizer.html ; https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html',
    '4. Руководства macOS sample(1), leaks(1); копии сохранены в results. Электронные источники проверены 20.11.2026.'
]:paragraph(r,value,9.5,1,False)
save(r,ROOT/'report.docx',True)
print(ROOT/'report.docx')
