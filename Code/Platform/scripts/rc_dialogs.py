#!/usr/bin/env python3
"""Turn the DIALOG resources of a Win32 .rc script into C++ data.

On Windows the resource compiler packs each dialog into a binary DLGTEMPLATE
and links it into the .exe; the game then reads it back with FindResource and
LoadResource (wwui/dialogparser.cpp). The port has no resource compiler, so
this script builds the same binary layout and writes a .cpp file that
registers every dialog with ww_register_resource() at start-up.

Usage: rc_dialogs.py <input.rc>[,<more.rc>...] <output.cpp> <header.h> [<header.h> ...]

Only what the game's menus use is supported: classic DIALOG blocks with
STYLE, EXSTYLE, CAPTION and FONT, and the LTEXT, RTEXT, CTEXT, PUSHBUTTON,
DEFPUSHBUTTON, EDITTEXT, COMBOBOX, LISTBOX, GROUPBOX and CONTROL statements.
"""

import re
import struct
import sys

# Win32 style values (the documented numbers from the Windows SDK).
STYLE_CONSTANTS = {
    # Window styles
    'WS_OVERLAPPED': 0x00000000, 'WS_POPUP': 0x80000000, 'WS_CHILD': 0x40000000,
    'WS_MINIMIZE': 0x20000000, 'WS_VISIBLE': 0x10000000, 'WS_DISABLED': 0x08000000,
    'WS_CLIPSIBLINGS': 0x04000000, 'WS_CLIPCHILDREN': 0x02000000,
    'WS_MAXIMIZE': 0x01000000, 'WS_CAPTION': 0x00C00000, 'WS_BORDER': 0x00800000,
    'WS_DLGFRAME': 0x00400000, 'WS_VSCROLL': 0x00200000, 'WS_HSCROLL': 0x00100000,
    'WS_SYSMENU': 0x00080000, 'WS_THICKFRAME': 0x00040000, 'WS_GROUP': 0x00020000,
    'WS_TABSTOP': 0x00010000, 'WS_MINIMIZEBOX': 0x00020000, 'WS_MAXIMIZEBOX': 0x00010000,
    'WS_EX_TRANSPARENT': 0x00000020, 'WS_EX_CLIENTEDGE': 0x00000200,
    'WS_EX_STATICEDGE': 0x00020000, 'WS_EX_TOOLWINDOW': 0x00000080,
    # Dialog styles
    'DS_ABSALIGN': 0x01, 'DS_SYSMODAL': 0x02, 'DS_LOCALEDIT': 0x20, 'DS_SETFONT': 0x40,
    'DS_MODALFRAME': 0x80, 'DS_NOIDLEMSG': 0x100, 'DS_SETFOREGROUND': 0x200,
    'DS_3DLOOK': 0x0004, 'DS_FIXEDSYS': 0x0008, 'DS_NOFAILCREATE': 0x0010,
    'DS_CONTROL': 0x0400, 'DS_CENTER': 0x0800, 'DS_CENTERMOUSE': 0x1000,
    # Buttons
    'BS_PUSHBUTTON': 0x0, 'BS_DEFPUSHBUTTON': 0x1, 'BS_CHECKBOX': 0x2,
    'BS_AUTOCHECKBOX': 0x3, 'BS_RADIOBUTTON': 0x4, 'BS_3STATE': 0x5,
    'BS_AUTO3STATE': 0x6, 'BS_GROUPBOX': 0x7, 'BS_USERBUTTON': 0x8,
    'BS_AUTORADIOBUTTON': 0x9, 'BS_OWNERDRAW': 0xB, 'BS_LEFTTEXT': 0x20,
    'BS_TEXT': 0x0, 'BS_ICON': 0x40, 'BS_BITMAP': 0x80, 'BS_LEFT': 0x100,
    'BS_RIGHT': 0x200, 'BS_CENTER': 0x300, 'BS_TOP': 0x400, 'BS_BOTTOM': 0x800,
    'BS_VCENTER': 0xC00, 'BS_PUSHLIKE': 0x1000, 'BS_MULTILINE': 0x2000,
    'BS_NOTIFY': 0x4000, 'BS_FLAT': 0x8000,
    # Static text
    'SS_LEFT': 0x0, 'SS_CENTER': 0x1, 'SS_RIGHT': 0x2, 'SS_ICON': 0x3,
    'SS_BLACKRECT': 0x4, 'SS_GRAYRECT': 0x5, 'SS_WHITERECT': 0x6,
    'SS_BLACKFRAME': 0x7, 'SS_GRAYFRAME': 0x8, 'SS_WHITEFRAME': 0x9,
    'SS_SIMPLE': 0xB, 'SS_LEFTNOWORDWRAP': 0xC, 'SS_BITMAP': 0xE,
    'SS_ETCHEDHORZ': 0x10, 'SS_ETCHEDVERT': 0x11, 'SS_ETCHEDFRAME': 0x12,
    'SS_NOPREFIX': 0x80, 'SS_NOTIFY': 0x100, 'SS_CENTERIMAGE': 0x200,
    'SS_RIGHTJUST': 0x400, 'SS_REALSIZEIMAGE': 0x800, 'SS_SUNKEN': 0x1000,
    # Edit boxes
    'ES_LEFT': 0x0, 'ES_CENTER': 0x1, 'ES_RIGHT': 0x2, 'ES_MULTILINE': 0x4,
    'ES_UPPERCASE': 0x8, 'ES_LOWERCASE': 0x10, 'ES_PASSWORD': 0x20,
    'ES_AUTOVSCROLL': 0x40, 'ES_AUTOHSCROLL': 0x80, 'ES_NOHIDESEL': 0x100,
    'ES_OEMCONVERT': 0x400, 'ES_READONLY': 0x800, 'ES_WANTRETURN': 0x1000,
    'ES_NUMBER': 0x2000,
    # Combo and list boxes
    'CBS_SIMPLE': 0x1, 'CBS_DROPDOWN': 0x2, 'CBS_DROPDOWNLIST': 0x3,
    'CBS_OWNERDRAWFIXED': 0x10, 'CBS_AUTOHSCROLL': 0x40, 'CBS_OEMCONVERT': 0x80,
    'CBS_SORT': 0x100, 'CBS_HASSTRINGS': 0x200,
    'LBS_NOTIFY': 0x1, 'LBS_SORT': 0x2, 'LBS_NOINTEGRALHEIGHT': 0x100,
    # Common controls
    'LVS_ICON': 0x0, 'LVS_REPORT': 0x1, 'LVS_SMALLICON': 0x2, 'LVS_LIST': 0x3,
    'LVS_SINGLESEL': 0x4, 'LVS_SHOWSELALWAYS': 0x8, 'LVS_SORTASCENDING': 0x10,
    'LVS_SORTDESCENDING': 0x20, 'LVS_AUTOARRANGE': 0x100,
    'LVS_NOCOLUMNHEADER': 0x4000, 'LVS_NOSORTHEADER': 0x8000,
    'TBS_AUTOTICKS': 0x1, 'TBS_VERT': 0x2, 'TBS_HORZ': 0x0, 'TBS_TOP': 0x4,
    'TBS_BOTH': 0x8, 'TBS_NOTICKS': 0x10,
    'PBS_SMOOTH': 0x1, 'PBS_VERTICAL': 0x4,
    'TCS_TABS': 0x0,
}

# Predefined control classes are stored as 0xFFFF + an atom.
CLASS_ATOMS = {'button': 0x80, 'edit': 0x81, 'static': 0x82, 'listbox': 0x83,
               'scrollbar': 0x84, 'combobox': 0x85}

WS_CHILD_VISIBLE = 0x40000000 | 0x10000000
WS_TABSTOP = 0x00010000
WS_GROUP = 0x00020000
WS_BORDER = 0x00800000


def read_defines(paths):
    values = {'IDC_STATIC': -1, 'IDOK': 1, 'IDCANCEL': 2, 'IDABORT': 3,
              'IDRETRY': 4, 'IDIGNORE': 5, 'IDYES': 6, 'IDNO': 7}
    for path in paths:
        for line in open(path, encoding='latin-1'):
            m = re.match(r'\s*#\s*define\s+(\w+)\s+(.+?)\s*(//.*)?$', line)
            if m:
                values[m.group(1)] = m.group(2).strip()
    return values


def evaluate(expr, defines, depth=0):
    """Evaluate a numeric expression made of numbers, names and | + - ( )."""
    expr = expr.strip()
    if depth > 1000:
        raise ValueError('define loop in ' + expr)

    def name_value(m):
        name = m.group(0)
        if name in STYLE_CONSTANTS:
            return str(STYLE_CONSTANTS[name])
        if name in defines:
            v = defines[name]
            if not isinstance(v, int):
                v = evaluate(v, defines, depth + 1)
                defines[name] = v   # remember: some ids are long chains of "previous + 1"
            return str(v)
        if re.match(r'^(0x[0-9a-fA-F]+|\d+)[lLuU]*$', name):
            return name.rstrip('lLuU')
        raise ValueError('unknown name ' + name)

    py = re.sub(r'\b[A-Za-z_]\w*\b', name_value, expr)
    py = re.sub(r'\b(0x[0-9a-fA-F]+|\d+)[lLuU]+\b', r'\1', py)
    return int(eval(py, {'__builtins__': {}}, {}))


def style_value(expr, defines, base=0):
    """Styles may use 'NOT FLAG' to clear a default bit."""
    value = base
    for term in [t.strip() for t in expr.split('|')]:
        if not term:
            continue
        if term.upper().startswith('NOT '):
            value &= ~evaluate(term[4:], defines)
        else:
            value |= evaluate(term, defines)
    return value & 0xFFFFFFFF


def tokenize_args(text):
    """Split a statement's arguments on commas, keeping quoted strings whole."""
    args, cur, i, in_str = [], '', 0, False
    while i < len(text):
        c = text[i]
        if in_str:
            if c == '"' and i + 1 < len(text) and text[i + 1] == '"':
                cur += '""'
                i += 1
            elif c == '"':
                in_str = False
                cur += c
            else:
                cur += c
        elif c == '"':
            in_str = True
            cur += c
        elif c == ',':
            args.append(cur.strip())
            cur = ''
        else:
            cur += c
        i += 1
    if cur.strip():
        args.append(cur.strip())
    return args


def unquote(s):
    s = s.strip()
    if not (s.startswith('"') and s.endswith('"')):
        return None
    body = s[1:-1].replace('""', '"')
    return (body.replace('\\t', '\t').replace('\\n', '\n')
                .replace('\\r', '\r').replace('\\\\', '\\'))


def utf16z(text):
    return text.encode('utf-16-le') + b'\0\0'


def align(buf, n):
    while len(buf) % n:
        buf += b'\0'
    return buf


def build_dialog(dlg, defines):
    style = dlg['style']
    if dlg['font'] is not None:
        style |= STYLE_CONSTANTS['DS_SETFONT']
    out = bytearray(struct.pack('<IIHhhhh', style, dlg['exstyle'], len(dlg['items']),
                                dlg['x'], dlg['y'], dlg['cx'], dlg['cy']))
    out += b'\0\0'          # no menu
    out += b'\0\0'          # default window class
    out += utf16z(dlg['caption'])
    if dlg['font'] is not None:
        size, face = dlg['font']
        out += struct.pack('<H', size) + utf16z(face)
    for item in dlg['items']:
        out = align(out, 4)
        out += struct.pack('<IIhhhhH', item['style'], item['exstyle'], item['x'], item['y'],
                           item['cx'], item['cy'], item['id'] & 0xFFFF)
        cls = item['class']
        atom = CLASS_ATOMS.get(cls.lower()) if isinstance(cls, str) else cls
        if atom is not None:
            out += struct.pack('<HH', 0xFFFF, atom)
        else:
            out += utf16z(cls)
        out += utf16z(item['text'])
        out += b'\0\0'      # no creation data
    return bytes(out)


def parse_statement(keyword, args, defines):
    kw = keyword.upper()
    def num(i):
        return evaluate(args[i], defines)
    def opt_style(i, base):
        return style_value(args[i], defines, base) if len(args) > i else base
    def opt_ex(i):
        return style_value(args[i], defines) if len(args) > i else 0

    if kw in ('LTEXT', 'RTEXT', 'CTEXT'):
        align_bits = {'LTEXT': 0x0, 'RTEXT': 0x2, 'CTEXT': 0x1}[kw]
        base = WS_CHILD_VISIBLE | WS_GROUP | align_bits
        return dict(text=unquote(args[0]) or '', id=num(1), x=num(2), y=num(3), cx=num(4),
                    cy=num(5), style=opt_style(6, base), exstyle=opt_ex(7), **{'class': 'Static'})
    if kw in ('PUSHBUTTON', 'DEFPUSHBUTTON', 'GROUPBOX'):
        bits = {'PUSHBUTTON': 0x0 | WS_TABSTOP, 'DEFPUSHBUTTON': 0x1 | WS_TABSTOP, 'GROUPBOX': 0x7}[kw]
        base = WS_CHILD_VISIBLE | bits
        return dict(text=unquote(args[0]) or '', id=num(1), x=num(2), y=num(3), cx=num(4),
                    cy=num(5), style=opt_style(6, base), exstyle=opt_ex(7), **{'class': 'Button'})
    if kw in ('EDITTEXT', 'COMBOBOX', 'LISTBOX'):
        cls, bits = {'EDITTEXT': ('Edit', WS_BORDER | WS_TABSTOP),
                     'COMBOBOX': ('ComboBox', 0x1 | WS_TABSTOP),
                     'LISTBOX': ('ListBox', 0x1 | WS_BORDER)}[kw]
        base = WS_CHILD_VISIBLE | bits
        return dict(text='', id=num(0), x=num(1), y=num(2), cx=num(3), cy=num(4),
                    style=opt_style(5, base), exstyle=opt_ex(6), **{'class': cls})
    if kw == 'CONTROL':
        text = unquote(args[0])
        if text is None:
            text = ''
        cls = unquote(args[2]) or args[2]
        return dict(text=text, id=num(1), style=style_value(args[3], defines, WS_CHILD_VISIBLE),
                    x=num(4), y=num(5), cx=num(6), cy=num(7), exstyle=opt_ex(8), **{'class': cls})
    raise ValueError('unsupported dialog statement ' + keyword)


def preprocess(lines):
    """Drop lines inside #if blocks that the resource compiler would skip.
    Only _WIN32 counts as defined (APSTUDIO_INVOKED, OBSOLETE and the AFX
    names are editor-only)."""
    known = {'_WIN32'}
    def truth(cond):
        cond = cond.split('//')[0]
        cond = re.sub(r'defined\s*\(\s*(\w+)\s*\)', lambda m: str(m.group(1) in known), cond)
        cond = cond.replace('||', ' or ').replace('&&', ' and ').replace('!', ' not ')
        return bool(eval(cond, {'__builtins__': {}}, {'True': True, 'False': False}))
    out, stack = [], []
    for line in lines:
        t = line.strip()
        active = all(stack)
        if t.startswith('#ifdef'):
            stack.append(t.split()[1] in known)
        elif t.startswith('#ifndef'):
            stack.append(t.split()[1] not in known)
        elif t.startswith('#if'):
            stack.append(truth(t[3:]))
        elif t.startswith('#else'):
            stack[-1] = not stack[-1]
        elif t.startswith('#endif'):
            stack.pop()
        elif active and not t.startswith('#'):
            out.append(line)
            continue
        out.append('')   # keep line numbers stable
    return out


def parse_rc(path, defines):
    lines = preprocess(open(path, encoding='latin-1').read().replace('\r\n', '\n').split('\n'))
    dialogs = []
    i = 0
    while i < len(lines):
        m = re.match(r'^(\w+)\s+DIALOG(?:EX)?\b[^,]*?(-?\w+)\s*,\s*(-?\w+)\s*,\s*(\w+)\s*,\s*(\w+)', lines[i])
        if not m:
            i += 1
            continue
        name = m.group(1)
        dlg = dict(name=name, id=evaluate(name, defines), x=evaluate(m.group(2), defines),
                   y=evaluate(m.group(3), defines), cx=evaluate(m.group(4), defines),
                   cy=evaluate(m.group(5), defines), style=0x80000000 | 0x00C00000 | 0x00080000,
                   exstyle=0, caption='', font=None, items=[])
        i += 1
        # Header lines up to BEGIN
        while i < len(lines) and lines[i].strip().upper() not in ('BEGIN', '{'):
            line = lines[i].strip()
            while line.endswith(('|', ',')) and i + 1 < len(lines):
                i += 1
                line += ' ' + lines[i].strip()
            word = line.split(None, 1)
            if word:
                key = word[0].upper()
                rest = word[1] if len(word) > 1 else ''
                if key == 'STYLE':
                    dlg['style'] = style_value(rest, defines)
                elif key == 'EXSTYLE':
                    dlg['exstyle'] = style_value(rest, defines)
                elif key == 'CAPTION':
                    dlg['caption'] = unquote(rest) or ''
                elif key == 'FONT':
                    a = tokenize_args(rest)
                    dlg['font'] = (evaluate(a[0], defines), unquote(a[1]) or '')
            i += 1
        i += 1  # BEGIN
        # Controls up to END; a statement can continue over several lines.
        stmt = ''
        while i < len(lines):
            raw = lines[i].strip()
            i += 1
            if raw.upper() in ('END', '}'):
                break
            if not raw or raw.startswith('//'):
                continue
            stmt = (stmt + ' ' + raw).strip()
            nxt = lines[i].strip() if i < len(lines) else 'END'
            first = nxt.split(None, 1)[0].upper() if nxt else ''
            continues = stmt.endswith((',', '|')) or not re.match(r'^[A-Z]+$', first) or first == 'NOT'
            if continues and nxt.upper() not in ('END', '}'):
                continue
            kw, _, rest = stmt.partition(' ')
            dlg['items'].append(parse_statement(kw, tokenize_args(rest), defines))
            stmt = ''
        dialogs.append(dlg)
    return dialogs


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    rc, out_path, headers = sys.argv[1], sys.argv[2], sys.argv[3:]
    defines = read_defines(headers)
    dialogs = []
    for path in rc.split(','):
        dialogs += parse_rc(path, defines)
    seen = set()
    out = ['/* Generated from %s by Platform/scripts/rc_dialogs.py. Do not edit. */' % ', '.join(r.replace('\\', '/').split('/')[-1] for r in rc.split(',')),
           '#include <windows.h>', '']
    for d in dialogs:
        if d['id'] in seen:
            continue
        seen.add(d['id'])
        data = build_dialog(d, defines)
        words = data + b'\0' * (-len(data) % 4)
        vals = struct.unpack('<%dI' % (len(words) // 4), words)
        body = ',\n'.join('\t' + ', '.join('0x%08x' % v for v in vals[k:k + 8]) for k in range(0, len(vals), 8))
        out.append('/* %s (%d controls) */' % (d['name'], len(d['items'])))
        out.append('static const unsigned int dlg_%d[] = {\n%s\n};' % (d['id'], body))
        d['size'] = len(data)
    out.append('')
    out.append('/* Makes every dialog findable with FindResource(..., RT_DIALOG). */')
    out.append('extern "C" int ww_register_dialog_resources(void)')
    out.append('{')
    for d in dialogs:
        if 'size' in d:
            out.append('\tww_register_resource(RT_DIALOG, MAKEINTRESOURCE(%d), dlg_%d, %d);' % (d['id'], d['id'], d['size']))
    out.append('\treturn %d;' % len(seen))
    out.append('}')
    out.append('')
    open(out_path, 'w').write('\n'.join(out))
    print('rc_dialogs: %d dialogs from %s' % (len(seen), rc))


if __name__ == '__main__':
    main()
