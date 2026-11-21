"""A small Papyrus subset parser for NFF's MCM page builders: turns a page function into a statement tree (json-able) that the NFF Bridge DLL interprets.

Supported: local declarations and assignments, if / elseif / else / endif, Add<Kind>Option(...) calls (assigned to an id array element or not), AddHeaderOption, expressions with
+ - * / == != < > <= >= && || !, parentheses, 'as int|float|bool|string', property chains (a.b.c), .GetValue(), array indexing and string / number / bool literals.
Everything else (other calls, loops) becomes 'unknown': the value is unknown at run time and the option falls back to "NFF computes this one".
"""
import re

TOKEN = re.compile(r'\s*(?:(\d+\.\d+|\d+)|("(?:[^"]*)")|([A-Za-z_][A-Za-z_0-9]*)|(\|\||&&|==|!=|<=|>=|[-+*/<>!()\[\].,=]))')


def tokenize(s):
    pos, out = 0, []
    while pos < len(s):
        if s[pos:].strip() == "":
            break
        m = TOKEN.match(s, pos)
        if not m:
            return None
        pos = m.end()
        if m.group(1):
            out.append(("num", float(m.group(1)) if "." in m.group(1) else int(m.group(1))))
        elif m.group(2):
            out.append(("str", m.group(2)[1:-1]))
        elif m.group(3):
            out.append(("id", m.group(3)))
        else:
            out.append(("op", m.group(4)))
    return out


class Parser:
    def __init__(self, toks):
        self.t = toks
        self.i = 0

    def peek(self):
        return self.t[self.i] if self.i < len(self.t) else (None, None)

    def eat(self, kind=None, val=None):
        k, v = self.peek()
        if (kind and k != kind) or (val is not None and v != val):
            raise ValueError("unexpected %r" % (v,))
        self.i += 1
        return v

    def expr(self):
        return self.p_or()

    def p_or(self):
        a = self.p_and()
        while self.peek() == ("op", "||"):
            self.i += 1
            a = ["bin", "||", a, self.p_and()]
        return a

    def p_and(self):
        a = self.p_cmp()
        while self.peek() == ("op", "&&"):
            self.i += 1
            a = ["bin", "&&", a, self.p_cmp()]
        return a

    def p_cmp(self):
        a = self.p_add()
        while self.peek()[0] == "op" and self.peek()[1] in ("==", "!=", "<", ">", "<=", ">="):
            op = self.eat()
            a = ["bin", op, a, self.p_add()]
        return a

    def p_add(self):
        a = self.p_mul()
        while self.peek()[0] == "op" and self.peek()[1] in ("+", "-"):
            op = self.eat()
            a = ["bin", op, a, self.p_mul()]
        return a

    def p_mul(self):
        a = self.p_un()
        while self.peek()[0] == "op" and self.peek()[1] in ("*", "/"):
            op = self.eat()
            a = ["bin", op, a, self.p_un()]
        return a

    def p_un(self):
        if self.peek() == ("op", "!"):
            self.i += 1
            return ["not", self.p_un()]
        if self.peek() == ("op", "-"):
            self.i += 1
            return ["neg", self.p_un()]
        return self.p_post()

    def p_post(self):
        a = self.p_prim()
        while True:
            k, v = self.peek()
            if (k, v) == ("op", "."):
                self.i += 1
                name = self.eat("id")
                if self.peek() == ("op", "("):
                    self.i += 1
                    args = []
                    if self.peek() != ("op", ")"):
                        args.append(self.expr())
                        while self.peek() == ("op", ","):
                            self.i += 1
                            args.append(self.expr())
                    self.eat("op", ")")
                    a = ["call", a, name, args]
                else:
                    a = ["prop", a, name]
            elif (k, v) == ("op", "["):
                self.i += 1
                idx = self.expr()
                self.eat("op", "]")
                a = ["idx", a, idx]
            elif (k, v) == ("id", "as"):
                self.i += 1
                a = ["as", a, self.eat("id").lower()]
            else:
                return a

    def p_prim(self):
        k, v = self.peek()
        if k == "num":
            self.i += 1
            return ["num", v]
        if k == "str":
            self.i += 1
            return ["str", v]
        if (k, v) == ("op", "("):
            self.i += 1
            e = self.expr()
            self.eat("op", ")")
            return e
        if k == "id":
            self.i += 1
            low = v.lower()
            if low in ("true", "false"):
                return ["num", 1 if low == "true" else 0]
            if low == "none":
                return ["none"]
            if self.peek() == ("op", "("):  # free function call: unsupported
                depth = 0
                while True:
                    kk, vv = self.peek()
                    if kk is None:
                        raise ValueError("eof in call")
                    self.i += 1
                    if (kk, vv) == ("op", "("):
                        depth += 1
                    elif (kk, vv) == ("op", ")"):
                        depth -= 1
                        if depth == 0:
                            break
                return ["unknown"]
            return ["var", v]
        raise ValueError("unexpected %r" % (v,))


def parse_expr(text):
    toks = tokenize(text)
    if toks is None or not toks:
        return ["unknown"]
    try:
        p = Parser(toks)
        e = p.expr()
        if p.i != len(toks):
            return ["unknown"]
        return e
    except (ValueError, IndexError):
        return ["unknown"]


def split_args(s):
    out, depth, cur, q = [], 0, "", False
    for ch in s:
        if ch == '"':
            q = not q
        if not q:
            if ch in "([":
                depth += 1
            elif ch in ")]":
                depth -= 1
            elif ch == "," and depth == 0:
                out.append(cur.strip())
                cur = ""
                continue
        cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


def strip_comment(line):
    q = False
    for i, ch in enumerate(line):
        if ch == '"':
            q = not q
        elif ch == ";" and not q:
            return line[:i]
    return line


OPT = re.compile(r"^(?:(\w+)\[(\d+)\]\s*=\s*)?Add(Toggle|Slider|Menu|Text|KeyMap|Input|Header|Empty)Option\((.*)\)\s*$", re.I)
DECL = re.compile(r"^(int|float|bool|string)\s+(\w+)\s*(?:=\s*(.*))?$", re.I)
ASSIGN = re.compile(r"^(\w+)\s*=\s*(.*)$")


def parse_function(body_lines):
    """returns a statement list"""
    pos = [0]
    lines = [strip_comment(l).strip() for l in body_lines]

    def block(stop):
        stmts = []
        while pos[0] < len(lines):
            line = lines[pos[0]]
            low = line.lower()
            if not line:
                pos[0] += 1
                continue
            if any(low == s or low.startswith(s + " ") for s in stop):
                return stmts
            pos[0] += 1
            if low.startswith("if ") or low == "if":
                cond = parse_expr(line[2:].strip())
                branches = [{"cond": cond, "body": block(("elseif", "else", "endif"))}]
                other = []
                while pos[0] < len(lines):
                    nl = lines[pos[0]].lower()
                    if nl.startswith("elseif"):
                        c = parse_expr(lines[pos[0]][6:].strip())
                        pos[0] += 1
                        branches.append({"cond": c, "body": block(("elseif", "else", "endif"))})
                    elif nl == "else":
                        pos[0] += 1
                        other = block(("endif",))
                    elif nl.startswith("endif"):
                        pos[0] += 1
                        break
                    else:
                        break
                stmts.append({"t": "if", "branches": branches, "else": other})
                continue
            if low.startswith("while "):
                depth = 1
                while pos[0] < len(lines) and depth:
                    nl = lines[pos[0]].lower()
                    depth += nl.startswith("while ")
                    depth -= nl.startswith("endwhile")
                    pos[0] += 1
                stmts.append({"t": "unk-block"})
                continue
            mo = OPT.match(line)
            if mo:
                arr, idx, kind, args = mo.group(1), mo.group(2), mo.group(3).lower(), split_args(mo.group(4))
                stmts.append({"t": "opt", "kind": kind, "id": ("%s[%s]" % (arr, idx)) if arr else None, "args": [parse_expr(a) if i != 2 or kind != "slider" else ["str", a.strip('"')] for i, a in enumerate(args)]})
                continue
            md = DECL.match(line)
            if md:
                stmts.append({"t": "set", "name": md.group(2), "expr": parse_expr(md.group(3)) if md.group(3) else ["num", 0]})
                continue
            ma = ASSIGN.match(line)
            if ma and "[" not in ma.group(1):
                stmts.append({"t": "set", "name": ma.group(1), "expr": parse_expr(ma.group(2))})
                continue
            # anything else (Set*Option, function calls, array element assignments) is ignored
        return stmts

    return block(())
