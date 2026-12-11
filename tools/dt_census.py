#!/usr/bin/env python3
"""The delta-time census: every place the game's code steps, counts or draws per pass, as a ledger
(docs/plans/delta-time.md, section 1 and V0).

    tools/dt_census.py [--build out/linux-clang] [--ledger docs/plans/delta-time-ledger.tsv] [--jobs N] [--summary]

Reads the game's C as the build compiles it (the patched copy in BUILD/decomp_src, with BUILD's
compile_commands.json) and finds sites two ways:

- by the compiler: clang's syntax tree of each file (-ast-dump=json). In every function, on memory that outlives
  the function (globals, statics, anything through a pointer), it finds
    step        ++, --, +=, -=        (a counter, a timer, a movement)
    scale       *=, /=                 (a decay)
    self        x = <expression using x> (an approach, a hand-written step)
    compare     a value compared with a number, where the value is a timer by its name or is stepped somewhere
    rand        a call of rand()
    clock       a use of frame_counter
  and the call graph: which functions GameLoop_Run reaches (`call`: by calls; `pointer`: through a function's
  address taken in reached code; `table`: through a table of handlers, the creatures' and effects'), which run
  outside the play loop (`outside-loop`: from the game's main, from Holyland's own C in game/ and port/, or by an
  address taken anywhere, as the sound thread's), and which nothing reaches (`no`);
- by the rough patterns of the plan's first census, over the same lines: a line they catch and the compiler pass
  does not becomes a row of its own (`pattern`), to be looked at.

Each site gets a proposed kind (the plan's 2.2: motion, accelerated, decay, approach, turning, timer, periodic,
chance, threshold, ...), the helper that kind converts with, and the status `proposed`. Review changes a row's kind,
helper, status (`reviewed`, `converted`, `tested`, `not-frame-tied: <reason>`) and scenario by hand; a later run keeps
those columns for every row it finds again (matched by file, function and code, not by line, which patches move), and
lists the rows that are gone.

The ledger's lines are the patched copy's (BUILD/decomp_src/src/...), as compiled.
"""
import argparse
import collections
import csv
import json
import multiprocessing
import os
import re
import shlex
import subprocess
import sys

COLUMNS = ["file", "function", "line", "code", "kind", "helper", "status", "scenario", "found", "category", "reached"]
KEPT = ("kind", "helper", "status", "scenario")  # the columns review owns

HELPERS = {
    "motion": "gt_move", "accelerated": "gt_fall", "decay": "gt_decay", "approach": "gt_approach",
    "turning": "gt_turn", "timer": "gt_timer", "periodic": "gt_every", "chance": "gt_wait_chance (per pass) or none",
    "threshold": "crossing check", "animation": "motion position", "review": "",
}

TIMEISH = re.compile(r"(timer|time|frame|wait|delay|count|cnt|tick|step|clock|period|interval|duration|elapsed|"
                     r"countdown|life|age)", re.I)
ANGLEISH = re.compile(r"(angle|rot|yaw|pitch|roll|spin|turn|dir)", re.I)
VELOCITYISH = re.compile(r"(speed|vel|fall|grav|accel|spd|momentum)", re.I)

# the plan's first census, as patterns over a line (section 1)
PATTERNS = {
    "counter ++/--": re.compile(r"(->|\.)\w+(\[[^\]]*\])?\s*(\+\+|--)|(\+\+|--)\s*\w+(->|\.)|"
                                r"\b(g_|s_|D_)?\w*(timer|time|frame|count|wait|delay|cnt|tick)\w*\s*(\+\+|--)", re.I),
    "+=/-= small int": re.compile(r"(\+|-)=\s*(1|2|3|4|5|6|8|10|15|16|30|60)\s*;"),
    "timer compared": re.compile(r"\w*(timer|frame|wait|delay|count|tick)\w*\s*(<|>|<=|>=|==)\s*\d+", re.I),
    "movement step": re.compile(r"(\+|-)=\s*[^;]*(speed|vel|accel|gravity|spd|rate|step)", re.I),
    "rand": re.compile(r"\brand\s*\("),
}

COMPARE_OPS = {"<", ">", "<=", ">=", "==", "!="}
BIT_OPS = {"&", "|", "^", "<<", ">>"}  # flags and masks: not a step in time


# ---- One file's syntax tree ----------------------------------------------------------------------------------------

class Where:
    """clang's JSON writes a location's file and line only when they change: follow them in the order it wrote"""

    def __init__(self):
        self.file = None
        self.line = None

    def bare(self, loc):
        if "file" in loc:
            self.file = loc["file"]
        if "line" in loc:
            self.line = loc["line"]

    def take(self, loc):
        """follow `loc`; the (file, line) where its code is (the macro's use, not its definition)"""
        if not loc:
            return None
        if "spellingLoc" in loc:
            self.bare(loc["spellingLoc"])
            self.bare(loc["expansionLoc"])
        else:
            self.bare(loc)
        return (self.file, self.line)


def children(node):
    """a node's child nodes in the order clang wrote them (`inner`, and `array_filler`, where a table's elements are)"""
    for key, value in node.items():
        if isinstance(value, list) and key in ("inner", "array_filler"):
            for child in value:
                if isinstance(child, dict):
                    yield child


def strip(node):
    while node and node.get("kind") in ("ParenExpr", "ImplicitCastExpr", "CStyleCastExpr", "ConstantExpr",
                                        "FullExpr", "ExprWithCleanups") and node.get("inner"):
        node = node["inner"][0]
    return node


def is_number(node):
    n = strip(node)
    if n is None:
        return False
    if n.get("kind") in ("IntegerLiteral", "FloatingLiteral", "CharacterLiteral"):
        return True
    if n.get("kind") == "UnaryOperator" and n.get("opcode") == "-" and n.get("inner"):
        return is_number(n["inner"][0])
    return False


def signature(node):
    """an expression's shape, to tell whether the right side of `x = ...` reads the very x written"""
    n = strip(node)
    if n is None:
        return "?"
    k = n.get("kind")
    inner = n.get("inner", []) or []
    if k == "DeclRefExpr":
        return "D%s" % n.get("referencedDecl", {}).get("id")
    if k == "MemberExpr":
        return "M%s%s(%s)" % ("->" if n.get("isArrow") else ".", n.get("name"), signature(inner[0]) if inner else "")
    if k == "ArraySubscriptExpr" and len(inner) == 2:
        return "A(%s)[%s]" % (signature(inner[0]), signature(inner[1]))
    if k == "UnaryOperator" and inner:
        return "U%s(%s)" % (n.get("opcode"), signature(inner[0]))
    if k in ("IntegerLiteral", "FloatingLiteral", "CharacterLiteral"):
        return "L%s" % n.get("value")
    return k + "(" + ",".join(signature(c) for c in inner if isinstance(c, dict)) + ")"


def is_pointer(type_name):
    return "*" in type_name or "[" in type_name


class FileCensus:
    def __init__(self, path, text_lines):
        self.path = path
        self.lines = text_lines
        self.where = Where()
        self.functions = []      # (key, name, static, first line, last line)
        self.statics = set()     # static functions' names in this file
        self.calls = []          # (caller key or None, callee name, how: call | address)
        self.sites = []          # dicts
        self.locals = set()
        self.function = None     # (key, name)
        self.callees = set()     # the DeclRefExpr nodes that are a call's callee (id())

    def text(self, line):
        if line and 1 <= line <= len(self.lines):
            return self.lines[line - 1].strip()
        return ""

    # what an assignment writes: (outlives the function?, the name it goes by)
    def target(self, node):
        n = strip(node)
        if n is None:
            return True, "?"
        k = n.get("kind")
        if k == "DeclRefExpr":
            ref = n.get("referencedDecl", {})
            return ref.get("id") not in self.locals, ref.get("name", "?")
        if k == "MemberExpr":
            if n.get("isArrow"):
                return True, n.get("name", "?")
            outlives, _ = self.target(n["inner"][0])
            return outlives, n.get("name", "?")
        if k == "ArraySubscriptExpr":
            base = n["inner"][0]
            if base.get("kind") == "ImplicitCastExpr" and base.get("castKind") == "ArrayToPointerDecay":
                return self.target(base["inner"][0])
            return True, self.target(base)[1]
        if k == "UnaryOperator" and n.get("opcode") == "*":
            return True, self.target(n["inner"][0])[1]
        return True, "?"

    def site(self, category, at, detail):
        if self.function is None or at is None or at[0] != self.path:
            return
        self.sites.append({"function": self.function[0], "line": at[1], "category": category, "detail": detail})

    def visit(self, node, parent_kind=None):
        at = None
        if "loc" in node:
            at = self.where.take(node["loc"])
        if "range" in node:
            begin = self.where.take(node["range"].get("begin"))
            end = self.where.take(node["range"].get("end"))
            at = begin or at
        else:
            end = at
        kind = node.get("kind")
        entered = False

        if kind == "FunctionDecl" and any(c.get("kind") == "CompoundStmt" for c in node.get("inner", [])) \
                and at is not None and at[0] == self.path:
            name = node.get("name", "?")
            static = node.get("storageClass") == "static"
            key = "%s:%s" % (os.path.basename(self.path), name) if static else name
            if static:
                self.statics.add(name)
            self.function = (key, name)
            self.locals = set()
            self.functions.append([key, name, static, at[1], end[1] if end else at[1]])
            entered = True
        elif kind in ("VarDecl", "ParmVarDecl") and self.function is not None and node.get("storageClass") != "static":
            self.locals.add(node.get("id"))

        if self.function is not None:
            self.inspect(node, kind, at, parent_kind)

        for child in children(node):
            self.visit(child, kind)
        if entered:
            self.function = None

    def inspect(self, node, kind, at, parent_kind):
        inner = node.get("inner", []) or []
        if kind == "UnaryOperator" and node.get("opcode") in ("++", "--") and inner:
            outlives, name = self.target(inner[0])
            if outlives and not is_pointer(node.get("type", {}).get("qualType", "")):
                self.site("step", at, {"op": node["opcode"], "name": name, "type": node.get("type", {}).get("qualType", ""),
                                       "number": True})
        elif kind == "CompoundAssignOperator" and len(inner) == 2 and node.get("opcode") in ("+=", "-=", "*=", "/="):
            outlives, name = self.target(inner[0])
            if outlives and not is_pointer(node.get("type", {}).get("qualType", "")):
                op = node.get("opcode")
                self.site("scale" if op in ("*=", "/=") else "step", at,
                          {"op": op, "name": name, "type": node.get("type", {}).get("qualType", ""),
                           "number": is_number(inner[1])})
        elif kind == "BinaryOperator" and node.get("opcode") == "=" and len(inner) == 2:
            outlives, name = self.target(inner[0])
            rhs = strip(inner[1])
            flags = rhs is not None and rhs.get("kind") == "BinaryOperator" and rhs.get("opcode") in BIT_OPS
            if outlives and name != "?" and not flags and self.reads(inner[1], signature(inner[0])):
                self.site("self", at, {"op": "=", "name": name, "type": node.get("type", {}).get("qualType", ""),
                                       "number": False})
        elif kind == "BinaryOperator" and node.get("opcode") in COMPARE_OPS and len(inner) == 2:
            for value, other in ((inner[0], inner[1]), (inner[1], inner[0])):
                if is_number(other) and not is_number(value):
                    v = strip(value)
                    if v is not None and v.get("kind") in ("DeclRefExpr", "MemberExpr", "ArraySubscriptExpr",
                                                           "UnaryOperator"):
                        outlives, name = self.target(v)
                        if outlives:
                            self.site("compare", at, {"op": node["opcode"], "name": name,
                                                      "type": v.get("type", {}).get("qualType", "")})
                    break
        elif kind == "CallExpr" and inner:
            callee = strip(inner[0])
            if callee is not None and callee.get("kind") == "DeclRefExpr":
                ref = callee.get("referencedDecl", {})
                if ref.get("kind") == "FunctionDecl":
                    self.callees.add(id(callee))
                    if ref.get("name") == "rand":
                        self.site("rand", at, {"name": "rand"})
        elif kind == "DeclRefExpr":
            ref = node.get("referencedDecl", {})
            if ref.get("kind") == "FunctionDecl":
                how = "call" if id(node) in self.callees else "address"
                self.calls.append((self.function[0], ref.get("name"), how))
            elif ref.get("name") == "frame_counter":
                self.site("clock", at, {"name": "frame_counter"})
    def reads(self, node, written):
        """1 when `node` reads the expression whose signature is `written`"""
        stack = [node]
        while stack:
            x = stack.pop()
            if not isinstance(x, dict):
                continue
            if x.get("kind") in ("DeclRefExpr", "MemberExpr", "ArraySubscriptExpr", "UnaryOperator") \
                    and signature(x) == written:
                return True
            stack.extend(children(x))
        return False


def table_functions(tree, path):
    """functions whose address a file-scope initializer holds (a table of handlers): (None, name, 'table')"""
    out = []
    for decl in tree.get("inner", []):
        if decl.get("kind") != "VarDecl" or not decl.get("init"):
            continue
        stack = list(children(decl))
        while stack:
            x = stack.pop()
            ref = x.get("referencedDecl", {})
            if x.get("kind") == "DeclRefExpr" and ref.get("kind") == "FunctionDecl":
                out.append((None, ref.get("name"), "table"))
            stack.extend(children(x))
    return out


def clang_args(entry):
    args = shlex.split(entry["command"]) if "command" in entry else list(entry["arguments"])
    out = ["clang"]
    skip = False
    for a in args[1:]:
        if skip:
            skip = False
            continue
        if a in ("-o", "-MF", "-MT", "-MQ"):
            skip = True
            continue
        if a in ("-c", "-MD", "-MMD") or a == entry["file"] or a.endswith(".c"):
            continue
        out.append(a)
    return out + ["-fsyntax-only", "-w", "-Xclang", "-ast-dump=json", entry["file"]]


def census_of(entry):
    path = entry["file"]
    with open(path, errors="replace") as f:
        lines = f.read().split("\n")
    r = subprocess.run(clang_args(entry), cwd=entry["directory"], capture_output=True)
    if r.returncode != 0:
        return {"path": path, "error": r.stderr.decode(errors="replace")[:2000]}
    tree = json.loads(r.stdout)
    fc = FileCensus(path, lines)
    for decl in tree.get("inner", []):
        fc.visit(decl)
    calls = fc.calls + table_functions(tree, path)
    return {"path": path, "functions": fc.functions, "statics": sorted(fc.statics), "calls": calls,
            "sites": fc.sites, "lines": lines}


# ---- Kinds -----------------------------------------------------------------------------------------------------

def propose(category, d, code):
    name = d.get("name", "")
    is_float = "float" in d.get("type", "") or "f32" in d.get("type", "")
    if category == "rand":
        return "chance"
    if category == "clock":
        return "periodic" if re.search(r"frame_counter\s*[&%]|[&%]\s*frame_counter", code) else "timer"
    if category == "scale":
        return "decay"
    if category == "compare":
        return "threshold" if is_float else "timer"
    if category == "self":
        if re.search(r"\(\s*[^()]*-[^()]*\)\s*\*|\*\s*\(\s*[^()]*-", code):
            return "approach"
        return "turning" if ANGLEISH.search(name) else "motion"
    if category == "step":
        if ANGLEISH.search(name) and is_float:
            return "turning"
        if is_float:
            return "accelerated" if VELOCITYISH.search(name) else "motion"
        return "timer"
    return "review"


# ---- The ledger ----------------------------------------------------------------------------------------------------

def read_ledger(path):
    if not os.path.exists(path):
        return []
    with open(path, newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def row_key(row, occurrence):
    return (row["file"], row["function"], " ".join(row["code"].split()), row.get("category", ""), occurrence)


def keyed(rows):
    seen = collections.Counter()
    out = {}
    for r in rows:
        base = row_key(r, 0)[:4]
        out[row_key(r, seen[base])] = r
        seen[base] += 1
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--build", default="out/linux-clang")
    p.add_argument("--ledger", default="docs/plans/delta-time-ledger.tsv")
    p.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 2))
    p.add_argument("--summary", action="store_true", help="print the counts only, write nothing")
    a = p.parse_args()

    commands = json.load(open(os.path.join(a.build, "compile_commands.json")))
    src_root = os.path.realpath(os.path.join(a.build, "decomp_src", "src"))
    entries = [e for e in commands if os.path.realpath(e["file"]).startswith(src_root + os.sep)]
    if not entries:
        sys.exit("dt_census: no game files in %s/compile_commands.json" % a.build)
    # Holyland's own C (game/, port/) calls into the game too (saves, mods, the overlay): its calls are roots of
    # what runs outside the play loop, though its own lines are not the ledger's
    repo = os.path.realpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
    host_entries = [e for e in commands if e["file"].endswith(".c") and not os.path.realpath(e["file"]).startswith(
        src_root + os.sep) and os.path.realpath(e["file"]).startswith((os.path.join(repo, "game") + os.sep,
                                                                      os.path.join(repo, "port") + os.sep))]
    host_entries = list({e["file"]: e for e in host_entries}.values())
    with multiprocessing.Pool(a.jobs) as pool:
        results = pool.map(census_of, entries, chunksize=1)
        host_results = pool.map(census_of, host_entries, chunksize=1)
    errors = [r for r in results if "error" in r]
    for r in errors:
        print("dt_census: clang failed on %s:\n%s" % (r["path"], r["error"]), file=sys.stderr)
    if errors:
        sys.exit(1)

    # the call graph: names resolve to a file's static first, then to the extern
    statics_of = {r["path"]: set(r["statics"]) for r in results}
    edges = collections.defaultdict(set)
    table_roots = set()
    for r in results:
        base = os.path.basename(r["path"])
        for caller, callee, how in r["calls"]:
            target = "%s:%s" % (base, callee) if callee in statics_of[r["path"]] else callee
            if caller is None:
                table_roots.add(target)
            else:
                edges[caller].add((target, how))
    reached = {}
    frontier = [("GameLoop_Run", "call")]
    while frontier:
        fn, how = frontier.pop()
        if fn in reached:
            continue
        reached[fn] = how
        for target, h in edges.get(fn, ()):
            frontier.append((target, "call" if h == "call" and how == "call" else "pointer"))
    for fn in list(table_roots):  # handlers in tables: reached through the table's users; marked as such
        frontier.append((fn, "table"))
    while frontier:
        fn, how = frontier.pop()
        if fn in reached:
            continue
        reached[fn] = how
        for target, _ in edges.get(fn, ()):
            frontier.append((target, how))

    # then what runs outside the play loop: from main (boot, the title), and any function whose address is taken
    # anywhere (interrupt handlers such as the game clock's vblank tick, handlers stored by unreached code)
    frontier = [("main", "outside-loop"), ("kf4_game_main", "outside-loop")]
    for r in host_results:
        for _caller, callee, _how in r.get("calls", ()):
            frontier.append((callee, "outside-loop"))
    for fn_edges in edges.values():
        for target, h in fn_edges:
            if h == "address":
                frontier.append((target, "outside-loop"))
    while frontier:
        fn, how = frontier.pop()
        if fn in reached:
            continue
        reached[fn] = how
        for target, _ in edges.get(fn, ()):
            frontier.append((target, how))

    rows = []
    stepped = set()
    for r in results:
        for s in r["sites"]:
            if s["category"] == "step" and s["detail"].get("number"):
                stepped.add(s["detail"].get("name"))
    for r in results:
        rel = os.path.relpath(r["path"], src_root)
        lines = r["lines"]
        ast_lines = set()
        names = {f[0]: f[1] for f in r["functions"]}
        for s in r["sites"]:
            d = s["detail"]
            if s["category"] == "compare" and not (TIMEISH.search(d.get("name", "")) or d.get("name") in stepped):
                continue
            code = lines[s["line"] - 1].strip() if 0 < s["line"] <= len(lines) else ""
            ast_lines.add(s["line"])
            kind = propose(s["category"], d, code)
            rows.append({"file": rel, "function": names.get(s["function"], s["function"]), "line": s["line"],
                         "code": code, "kind": kind, "helper": HELPERS.get(kind, ""), "status": "proposed",
                         "scenario": "", "found": "compiler", "category": s["category"],
                         "reached": reached.get(s["function"], "no")})
        # the patterns over the functions' lines, for what the compiler pass did not list
        for key, name, _static, first, last in r["functions"]:
            for ln in range(first, min(last, len(lines)) + 1):
                text = lines[ln - 1]
                hits = [k for k, rx in PATTERNS.items() if rx.search(text)]
                if not hits:
                    continue
                if ln in ast_lines:
                    for row in rows:
                        if row["file"] == rel and row["line"] == ln and row["found"] == "compiler":
                            row["found"] = "both"
                    continue
                rows.append({"file": rel, "function": name, "line": ln, "code": text.strip(), "kind": "review",
                             "helper": "", "status": "proposed", "scenario": "", "found": "pattern",
                             "category": "pattern: " + ", ".join(hits), "reached": reached.get(key, "no")})

    # one row per (line, category): a line with two ++ on the same thing is one site to review
    seen = set()
    unique = []
    for row in sorted(rows, key=lambda x: (x["file"], int(x["line"]), x["category"])):
        k = (row["file"], row["line"], row["category"])
        if k in seen:
            continue
        seen.add(k)
        unique.append(row)
    rows = unique

    def counts(label, key):
        c = collections.Counter(key(r) for r in rows)
        print("%s:" % label)
        for k, v in c.most_common():
            print("  %6d  %s" % (v, k))

    print("%d sites in %d files; %d functions run (from the play loop or outside it)" % (len(rows), len(results),
                                                                                      len(reached)))
    counts("by category", lambda r: r["category"] if not r["category"].startswith("pattern") else "pattern only")
    counts("by proposed kind", lambda r: r["kind"])
    counts("by how GameLoop_Run reaches them", lambda r: r["reached"])
    counts("found by", lambda r: r["found"])
    counts("by folder", lambda r: r["file"].split("/")[1] if r["file"].startswith("game/") and r["file"].count("/") > 1
           else r["file"].split("/")[0])
    if a.summary:
        return

    old = keyed(read_ledger(a.ledger))
    new_keyed = keyed(rows)
    kept = 0
    for k, row in new_keyed.items():
        prev = old.get(k)
        if prev is not None and prev.get("status") != "proposed":
            for c in KEPT:
                row[c] = prev.get(c, row[c])
            kept += 1
    gone = [r for k, r in old.items() if k not in new_keyed and r.get("status") != "proposed"]
    with open(a.ledger, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=COLUMNS, delimiter="\t", lineterminator="\n")
        w.writeheader()
        for row in rows:
            w.writerow({c: row.get(c, "") for c in COLUMNS})
    print("wrote %s: %d rows, %d reviewed rows kept" % (a.ledger, len(rows), kept))
    if gone:
        print("%d reviewed rows are no longer found (their code changed or went):" % len(gone))
        for r in gone[:40]:
            print("  %s:%s %s  %s" % (r["file"], r["line"], r["function"], r["code"]))


if __name__ == "__main__":
    main()
