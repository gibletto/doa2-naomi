"""SHC's FMACs in the game's C, for a host to round them once as the SH-4 does.

SHC turns some float `c + a * b` into one FMAC (a single rounding). port/data/fmac.tsv lists which: module, routine, the
sum's place among the routine's sums with a product (n/total), the product's side, and how it was told (both: a product
on each side; merged: one FMAC for the same sum in two branches; hand). host_copy.py writes these sums as
FMAC( a, b, c ) through fused(), which stops when a routine's sums have changed.
"""
import re
import sys
from pathlib import Path

C_TEXT = dict(encoding="utf-8", errors="surrogateescape")
PUNCT = sorted("""-> ++ -- <<= >>= <= >= == != && || += -= *= /= %= &= |= ^= << >> ...
               + - * / % & | ^ ! ~ < > = ? : ; , . ( ) [ ] { }""".split(), key=len, reverse=True)
TOKEN = re.compile(r"\s*(?:(?P<num>(?:0[xX][0-9a-fA-F]+|\d+\.?\d*(?:[eE][-+]?\d+)?|\.\d+(?:[eE][-+]?\d+)?)[fFuUlL]*)"
                   r"|(?P<id>[A-Za-z_]\w*)|(?P<str>\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*')|(?P<p>"
                   + "|".join(re.escape(p) for p in PUNCT) + "))")
TYPE_WORDS = {"void", "char", "short", "int", "long", "float", "double", "signed", "unsigned", "const",
              "volatile", "struct", "union", "enum", "register", "static", "extern"}
STOP_WORDS = {"return", "case", "default", "else", "do", "goto", "if", "while", "for", "switch", "sizeof"}
CONTROL = {"if", "while", "for", "switch"}
ASSIGN = {"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}
BINARY = {"||": 4, "&&": 5, "|": 6, "^": 7, "&": 8, "==": 9, "!=": 9, "<": 10, ">": 10, "<=": 10, ">=": 10,
          "<<": 11, ">>": 11, "+": 12, "-": 12, "*": 13, "/": 13, "%": 13}


def arcade(text):
    """The text without the Dreamcast version's lines (TARGET_DC); each line keeps its number."""
    out, open_ = [], []              # for each #if that is open: 1 its lines are out, 0 they stay, None not of TARGET_DC
    for line in text.split("\n"):
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|else|elif|endif)\b\s*(\w*)", line)
        word, own = m[1] if m else "", False
        if word in ("ifdef", "ifndef", "if"):
            own = m[2] == "TARGET_DC" and word != "if"
            open_.append((1 if word == "ifdef" else 0) if own else None)
        elif word in ("else", "elif") and open_[-1] is not None:
            own = True
            open_[-1] = 1 - open_[-1]
        elif word == "endif":
            own = open_.pop() is not None
        out.append("" if own or 1 in open_ else line)
    return "\n".join(out)


def source(path):
    """A file of the decompilation, as the arcade has it."""
    return arcade(Path(path).read_text(**C_TEXT).replace("\r\n", "\n"))


def blank(text):
    """The text with comments, preprocessor lines, the bodies of inline_asm routines and the dead statements that only
    steer SHC (if( 0 ) ..;) as spaces, so offsets stay, and a sum's place in its routine doesn't move with them."""
    out = list(text)
    for fn in re.findall(r"^#pragma\s+inline_asm\s*\(\s*(\w+)", text, re.M):
        for m in re.finditer(r"^\w[^\n;#]*\b%s\([^;{]*\{(.*?)^\}" % fn, text, re.S | re.M):
            for i in range(m.start(1), m.end(1)):
                if out[i] != "\n":
                    out[i] = " "
    for m in re.finditer(r"/\*.*?\*/|//[^\n]*|^[ \t]*#(?:[^\n]*\\\n)*[^\n]*|\"(?:\\.|[^\"\\\n])*\"", text,
                         re.S | re.M):
        if m.group(0).lstrip(" \t")[0] in "/#":    # an indented directive too
            for i in range(m.start(), m.end()):
                if out[i] != "\n":
                    out[i] = " "
    for m in re.finditer(r"\b(?:if|while)\( 0 \) [^;{}\n]*;", "".join(out)):
        out[m.start():m.end()] = " " * (m.end() - m.start())
    return "".join(out)


def tokens(text):
    toks, pos = [], 0
    while True:
        m = TOKEN.match(text, pos)
        if not m or m.end() == pos:
            if text[pos:].strip():
                raise SyntaxError("cannot read at %d: %r" % (pos, text[pos:pos + 20]))
            return toks
        kind = m.lastgroup
        s = m.start(kind)
        toks.append((kind, m.group(kind), s, m.end()))
        pos = m.end()


class Node:
    def __init__(self, op, lo, hi, kids=(), tok=None):
        self.op, self.lo, self.hi, self.kids, self.tok = op, lo, hi, list(kids), tok


class Parser:
    def __init__(self, toks, lo, hi, types):
        self.t, self.i, self.end, self.types = toks, lo, hi, types

    def peek(self, k=0):
        j = self.i + k
        return self.t[j][1] if j < self.end else None

    def kind(self, k=0):
        j = self.i + k
        return self.t[j][0] if j < self.end else None

    def take(self, want=None):
        if self.i >= self.end or (want and self.t[self.i][1] != want):
            raise SyntaxError("expected %r" % want)
        self.i += 1
        return self.i - 1

    def is_type(self, k):
        v = self.peek(k)
        return v in TYPE_WORDS or v in self.types

    def expr(self, comma=True):
        n = self.assign()
        while comma and self.peek() == ",":
            op = self.take()
            r = self.assign()
            n = Node(",", n.lo, r.hi, [n, r], op)
        return n

    def assign(self):
        n = self.cond()
        if self.peek() in ASSIGN:
            op = self.take()
            r = self.assign()
            n = Node(self.t[op][1], n.lo, r.hi, [n, r], op)
        return n

    def cond(self):
        n = self.binary(4)
        if self.peek() == "?":
            q = self.take()
            a = self.expr()
            self.take(":")
            b = self.cond()
            n = Node("?", n.lo, b.hi, [n, a, b], q)
        return n

    def binary(self, level):
        n = self.unary()
        while self.peek() in BINARY and self.kind() == "p" and BINARY[self.peek()] >= level:
            p = BINARY[self.peek()]
            op = self.take()
            r = self.binary(p + 1)
            n = Node(self.t[op][1], n.lo, r.hi, [n, r], op)
        return n

    def unary(self):
        v = self.peek()
        if v in ("-", "+", "!", "~", "*", "&", "++", "--") and self.kind() == "p":
            op = self.take()
            n = self.unary()
            return Node("u" + v, op, n.hi, [n], op)
        if v == "sizeof":
            op = self.take()
            if self.peek() == "(" and self.is_type(1):
                self.take("(")
                depth = 1
                while depth:
                    depth += {"(": 1, ")": -1}.get(self.peek(), 0)
                    self.take()
                return Node("sizeof", op, self.i - 1)
            n = self.unary()
            return Node("sizeof", op, n.hi, [n])
        if v == "(" and self.is_type(1):
            lo = self.take()
            depth = 1
            while depth:
                depth += {"(": 1, ")": -1}.get(self.peek(), 0)
                self.take()
            n = self.unary()
            return Node("cast", lo, n.hi, [n])
        return self.postfix()

    def postfix(self):
        k, v = self.kind(), self.peek()
        if k in ("id", "num", "str"):
            n = Node(k, self.i, self.i)
            self.take()
            while k == "str" and self.kind() == "str":
                n.hi = self.take()
        elif v == "(":
            lo = self.take()
            e = self.expr()
            hi = self.take(")")
            n = Node("()", lo, hi, [e])
        else:
            raise SyntaxError("unexpected %r" % v)
        while True:
            v = self.peek()
            if v == "(":
                self.take()
                args = []
                while self.peek() != ")":
                    args.append(self.assign())
                    if self.peek() == ",":
                        self.take()
                hi = self.take(")")
                n = Node("call", n.lo, hi, [n] + args)
            elif v == "[":
                self.take()
                e = self.expr()
                hi = self.take("]")
                n = Node("[]", n.lo, hi, [n, e])
            elif v in (".", "->"):
                self.take()
                hi = self.take()
                n = Node(v, n.lo, hi, [n])
            elif v in ("++", "--"):
                hi = self.take()
                n = Node("p" + v, n.lo, hi, [n])
            else:
                return n


def first_arms(text):
    """The text with the #else and #elif arms of a conditional blanked where its arms' braces don't balance,
    so that they count as in one build; arms that balance (whole routines for each program) all stay."""
    out, stack = list(text), []
    clean = blank(text)
    for m in re.finditer(r"^[ \t]*#[ \t]*(if|ifdef|ifndef|elif|else|endif)\b[^\n]*", text, re.M):
        d = m.group(1)
        if d.startswith("if"):
            stack.append([m.end()])
        elif not stack:
            continue
        elif d in ("elif", "else"):
            stack[-1] += [m.start(), m.end()]
        else:
            arms = stack.pop() + [m.start()]
            spans = list(zip(arms[0::2], arms[1::2]))
            if len(spans) > 1 and any(clean[a:b].count("{") != clean[a:b].count("}") for a, b in spans):
                for a, b in spans[1:]:
                    for i in range(a, b):
                        if out[i] != "\n":
                            out[i] = " "
    return "".join(out)


def routines(text):
    """(name, start, end) of each routine body, as offsets in text."""
    toks = tokens(blank(first_arms(text)))
    out, depth, start, name = [], 0, None, None
    for i, (k, v, s, e) in enumerate(toks):
        if v == "{":
            if depth == 0 and i and toks[i - 1][1] == ")":
                j = matching(toks, i - 1, -1)
                start, name = s, toks[j - 1][1]
            depth += 1
        elif v == "}":
            depth -= 1
            if depth == 0 and start is not None:
                out.append((name, start, e))
                start = None
    return out


def routine_of(rts, at):
    for name, s, e in rts:
        if s <= at < e:
            return name
    return "-"


def key_text(key, side):
    return "%s\t%d/%d\t%s" % (key[0], key[1], key[2], side)


def matching(toks, i, step):
    """The index of the bracket matching toks[i]."""
    pairs = {"(": ")", "[": "]", "{": "}", ")": "(", "]": "[", "}": "{"}
    open_, close = toks[i][1], pairs[toks[i][1]]
    depth = 0
    while True:
        v = toks[i][1]
        depth += 1 if v == open_ else -1 if v == close else 0
        if depth == 0:
            return i
        i += step


def region(toks, i):
    """The token range of the expression statement or operand list around token i."""
    lo = i
    while lo > 0:
        v = toks[lo - 1][1]
        if v in (")", "]"):
            j = matching(toks, lo - 1, -1)
            if v == ")" and j > 0 and toks[j - 1][1] in CONTROL:
                break
            lo = j
            continue
        if v in (";", "{", "}", ",", "(", "[", ":") or v in STOP_WORDS:
            break
        lo -= 1
    hi, asks = i, 0
    while hi < len(toks):
        v = toks[hi][1]
        if v in ("(", "["):
            hi = matching(toks, hi, 1) + 1
            continue
        if v == ":" and asks:
            asks -= 1
        elif v in (";", "}", ",", ")", "]", ":", "{"):
            break
        asks += v == "?"
        hi += 1
    return lo, hi


def macros(texts):
    """Function-like macros: name -> (parameters, body); one defined twice (on each side of an #if) is
    left out, as which one holds is not known here."""
    out, twice = {}, set()
    for text in texts:
        for m in re.finditer(r"^[ \t]*#[ \t]*define[ \t]+(\w+)\(([^)]*)\)((?:[^\n]*\\\n)*[^\n]*)", text, re.M):
            body = re.sub(r"/\*.*?\*/", " ", m.group(3).replace("\\\n", " "))
            if m.group(1) in out and out[m.group(1)][1] != body.strip():
                twice.add(m.group(1))
            out[m.group(1)] = ([p.strip() for p in m.group(2).split(",")], body.strip())
    return {n: d for n, d in out.items() if n not in twice}


def typedefs(texts):
    """The names typedefs give, read up to each one's ; with its braces dropped."""
    names = set()
    for text in texts:
        text = blank(text)
        for m in re.finditer(r"\btypedef\b", text):
            i, depth, out = m.end(), 0, []
            while i < len(text) and (text[i] != ";" or depth):
                depth += {"{": 1, "}": -1}.get(text[i], 0)
                if depth == 0 and text[i] != "}":
                    out.append(text[i])
                i += 1
            decl = "".join(out)
            for name in re.findall(r"\(\s*\*\s*(\w+)\s*\)", decl):
                names.add(name)
            decl = re.sub(r"\([^()]*\)", "", decl)
            for part in decl.split(","):
                ids = re.findall(r"[A-Za-z_]\w*", re.sub(r"\[[^\]]*\]", "", part))
                if ids:
                    names.add(ids[-1])
    return names


def strip(n):
    while n.op == "()":
        n = n.kids[0]
    return n


def expand(text, macs):
    """The text with each use of a macro that adds a product written out, as the preprocessor would
    (a line for each line the use took, so the lines stay where they were)."""
    sums = {n for n, (params, body) in macs.items() if "#" not in body and "+" in body
            and ("*" in body or any(re.search(r"\b%s\b" % m, body) for m in macs if m != n))}
    for _ in range(8):      # and one that uses such a macro
        sums |= {n for n, (params, body) in macs.items() if "#" not in body and any(
            re.search(r"\b%s\b" % m, body) for m in sums)}
    for _ in range(8):
        toks = tokens(blank(text))
        uses = []
        for i, (k, v, s, e) in enumerate(toks):
            if k == "id" and v in sums and i + 1 < len(toks) and toks[i + 1][1] == "(":
                j = matching(toks, i + 1, 1)
                args, depth, start = [], 0, i + 2
                for t in range(i + 2, j + 1):
                    w = toks[t][1]
                    if w in "([{" and toks[t][0] == "p":
                        depth += 1
                    elif w in ")]}" and toks[t][0] == "p" and t < j:
                        depth -= 1
                    if (w == "," and depth == 0) or t == j:
                        args.append(text[toks[start][2]:toks[t - 1][3]] if t > start else "")
                        start = t + 1
                uses.append((s, toks[j][3], v, args))
        if not uses:
            return text
        top, end = [], -1
        for u in uses:
            if u[0] >= end:
                top.append(u)
                end = u[1]
        for s, e, name, args in reversed(top):
            params, body = macs[name]
            if params == [""]:
                params, args = [], []
            if len(args) != len(params):
                continue
            new = re.sub(r"\b(%s)\b" % "|".join(map(re.escape, params)), lambda m: args[params.index(m.group(1))],
                         body) if params else body
            text = text[:s] + new + "\n" * text.count("\n", s, e) + text[e:]
    return text


class Module:
    def __init__(self, path, types, macs, text=None):
        self.path = Path(path)
        self.text = expand(source(self.path) if text is None else text, macs)
        self.toks = tokens(blank(self.text))
        self.types, self.macs = types, macs
        self.routines = routines(self.text)

    def keys(self, cands):
        """{operator token: (routine, n, total)}: each site's + or += is the routine's nth of total that have
        a product on a side, so that the lists keep through edits elsewhere and a changed routine is seen."""
        ops = sorted({c[0] for c in cands if c[1]})
        names = {i: routine_of(self.routines, self.toks[i][2]) for i in ops}
        total = {}
        for name in names.values():
            total[name] = total.get(name, 0) + 1
        out, seen = {}, {}
        for i in ops:
            seen[names[i]] = seen.get(names[i], 0) + 1
            out[i] = (names[i], seen[names[i]], total[names[i]])
        return out

    def span(self, n):
        return self.toks[n.lo][2], self.toks[n.hi][3]

    def src(self, n):
        s, e = self.span(n)
        return self.text[s:e]

    def product(self, n):
        """(a, b) as text when n is a product, or a macro whose body is one."""
        n = strip(n)
        if n.op == "*":
            return self.src(n.kids[0]), self.src(n.kids[1])
        if n.op == "call" and self.toks[n.kids[0].lo][1] in self.macs and n.kids[0].lo == n.kids[0].hi:
            params, body = self.macs[self.toks[n.kids[0].lo][1]]
            args = [self.src(a) for a in n.kids[1:]]
            if len(args) != len(params):
                return None
            text = re.sub(r"\b(%s)\b" % "|".join(map(re.escape, params)),
                          lambda m: "( " + args[params.index(m.group(1))] + " )", body) if params != [""] else body
            try:
                sub = Module.__new__(Module)
                sub.text, sub.toks, sub.types, sub.macs = text, tokens(text), self.types, self.macs
                p = Parser(sub.toks, 0, len(sub.toks), self.types)
                return sub.product(p.expr())
            except SyntaxError:
                return None
        return None

    def candidates(self):
        """Each + or += with a product on one side: (op token, side, a, b, c, node)."""
        out = []
        for i, (k, v, s, e) in enumerate(self.toks):
            if k != "p" or v not in ("+", "+=", "-"):
                continue
            lo, hi = region(self.toks, i)
            # a declaration's initialiser
            j = lo
            while j < i and (self.toks[j][1] in TYPE_WORDS or self.toks[j][1] in self.types or self.toks[j][1] == "*"):
                j += 1
            if j > lo and j < i and self.toks[j][0] == "id" and self.toks[j + 1][1] == "=":
                lo = j + 2
            node = None
            try:
                p = Parser(self.toks, lo, hi, self.types)
                root = p.expr()
                if p.i == hi:
                    node = find(root, i)
            except SyntaxError:
                pass
            if node is None:
                out.append((i, None, None, None, None, None))
                continue
            if node.op in ("u+", "u-"):     # a sign, not a sum
                continue
            left, right = node.kids
            for side, prod, other in (("r", right, left), ("l", left, right)):
                if v == "+=" and side == "l" or v == "-" and side == "r":
                    continue        # (SHC fuses a * b - K as a * b + -K, and never c - a * b)
                ab = self.product(prod)
                if ab:
                    out.append((i, side, ab[0], ab[1], self.src(other), node))
        return out

    def line_col(self, i):
        s = self.toks[i][2]
        return self.text.count("\n", 0, s) + 1, s - self.text.rfind("\n", 0, s)

    def render(self, edits):
        """The text with nodes replaced: edits maps a node to a function of (render of a span) -> text."""
        spans = sorted(((self.span(n), k, f) for k, (n, f) in enumerate(edits)), key=lambda x: (x[0][0], -x[0][1]))

        def go(s, e, above=()):
            out, pos = [], s
            top = []
            for x in spans:
                if s <= x[0][0] and x[0][1] <= e and x[1] not in above and (not top or x[0][0] >= top[-1][0][1]):
                    top.append(x)
            for (a, b), k, f in top:
                out.append(self.text[pos:a])
                out.append(f(lambda s, e, k=k: go(s, e, above + (k,))))
                pos = b
            out.append(self.text[pos:e])
            return "".join(out)

        return go(0, len(self.text))


def find(n, i):
    if n.tok == i:
        return n
    for k in n.kids:
        if k.lo <= i <= k.hi:
            r = find(k, i)
            if r:
                return r
    return None


def fmac_edit(mod, site):
    """The edit that writes one site as FMAC( a, b, c )."""
    i, side, a, b, c, node = site
    left, right = node.kids
    prod, other = (right, left) if side == "r" else (left, right)

    def text(go):
        pn = strip(prod)
        if pn.op == "*":
            ta, tb = go(*mod.span(pn.kids[0])), go(*mod.span(pn.kids[1]))
        else:
            ta, tb = a, b
        tc = go(*mod.span(other))
        if node.op == "+=":
            return "%s = FMAC( %s, %s, %s )" % (tc, ta, tb, tc)
        return ("FMAC( %s, %s, -( %s ) )" if node.op == "-" else "FMAC( %s, %s, %s )") % (ta, tb, tc)

    return node, text


def read_sites(path):
    """The list as {module: {(routine, nth, total, side)}}."""
    want = {}
    for line in Path(path).read_text().splitlines():
        stem, name, nth, side = line.split("\t")[:4]
        n, total = map(int, nth.split("/"))
        want.setdefault(stem, set()).add((name, n, total, side))
    return want


def fused(path, text, mine, inc):
    """The module's text with its fused sums as FMAC( a, b, c ); mine is its part of the list, inc the headers' texts."""
    if not mine:
        return text
    mod = Module(path, typedefs([*inc, text]), {**macros(inc), **macros([text])}, text)
    cands = mod.candidates()
    keys = mod.keys(cands)
    found, seen = [], set()
    for site in cands:
        if site[1] and keys[site[0]] + (site[1],) in mine:
            found.append(fmac_edit(mod, site))
            seen.add(keys[site[0]] + (site[1],))
    if seen != mine:
        sys.exit("fmac: %s: these sums are not where SHC fused them (a changed routine: its rows of port/data/fmac.tsv are to be found anew): %s"
                 % (path, sorted(mine - seen)))
    return mod.render(found)
