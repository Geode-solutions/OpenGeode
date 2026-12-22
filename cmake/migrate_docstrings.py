# Copyright (c) 2019 - 2026 Geode-solutions
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

"""Move the docstrings of the Python bindings into the C++ header comments.

    migrate_docstrings.py [--repo <root>] [--doxygen <exe>] <command> ...

    report [--module <m>]... [--format markdown|json] [--output <file>]
    apply-headers --module <m>... --review <file>
    rewrite-bindings --module <m>... [--clang-format <exe>]

A module is a folder of <repo>/bindings/python/src (basic, mesh, ...). Every
docstring literal of a binding call (.def, .def_static, .def_readonly,
.def_property*, .value, def_readwrite_named, pybind11::class_,
pybind11::native_enum) is resolved to the C++ entity it binds (the
`&Class::member` of the call, inside checked(...), static_cast<...>, a lambda
...; pybind11::init<...> to a constructor) and compared with the header text
rendered by generate_docstrings.py. Status: header-missing, identical, differ,
python-only (lambda without member, dunder, operator, init of a lambda) or
unresolved. Texts with Python-specific remarks (PYTHON_REMARKS) are flagged:
they are left to a manual migration.

apply-headers writes the binding text (true/false/nullptr for True/False/None,
std::nullopt for None if the entity has an optional type) as the /*! */
comment of the declaration for the header-missing and differ entries not
flagged; a replaced comment keeps its @param/@return/... lines and
is appended to the review file. rewrite-bindings runs doxygen again and
replaces each literal matching its header text by DOC( ... ) (a Python-only
tail stays a literal after it), adds the doc.hpp and docstrings.hpp includes,
then runs clang-format on the rewritten files. Installed helper headers
(bindings/python/helpers/CMakeLists.txt) are never read. Not installed: run it
from an OpenGeode checkout with --repo pointing to any project.
"""

import argparse
import dataclasses
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import textwrap

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import generate_docstrings as generator  # noqa: E402

BINDINGS = os.path.join("bindings", "python", "src")
HELPERS = os.path.join("bindings", "python", "helpers", "CMakeLists.txt")
STATUSES = ("header-missing", "identical", "differ", "python-only", "unresolved")
# Python-specific remarks: an entry whose text has one is migrated by hand.
PYTHON_REMARKS = re.compile(
    r"\b(?:IndexError|ValueError|TypeError|KeyError|RuntimeError|StopIteration"
    r"|OpenGeode\w*Error|numpy|ndarray|keyword|kwargs|[Rr]aise[sd]?|Python|GIL"
    r"|keep[_ -]alive|alive|reference_internal|by reference|live reference"
    r"|as a copy|dangling|iterators?|iterable)\b|__\w+__|^Internal:"
    r"|\b[A-Za-z_]\w*\.[a-z_]\w*\("
)
CALL = re.compile(
    r"(?:\.\s*(def|def_static|def_readonly|def_readwrite|def_property"
    r"|def_property_readonly|def_property_static|def_property_readonly_static"
    r"|value)|\b(def_readwrite_named)|\b(class_|native_enum|enum_)\s*(?=<))\s*[(<]"
)
FUNCTIONS = ("function",)
FIELDS = ("variable",)
KINDS = {
    "def_readonly": FIELDS,
    "def_readwrite": FIELDS,
    "def_readwrite_named": FIELDS,
    "value": ("enumvalue",),
    "class_": generator.CLASS_KINDS,
    "native_enum": ("enum",),
    "enum_": ("enum",),
}
NAME_INDEX = {"def_readwrite_named": 1, "class_": 1, "native_enum": 1, "enum_": 1}
DUNDER = re.compile(r"__\w+__$")
LAMBDA = re.compile(r"^\s*\[[^\]]*\]\s*(?:\(|\{|mutable)")
OPTION = re.compile(
    r"^\s*(?:pybind11|py)::(?:arg|return_value_policy|keep_alive|call_guard"
    r"|is_method|prepend|doc|name|sibling|scope|dynamic_attr|module_local)\b"
)
ARG_NAME = re.compile(r"^[\s\\]*(?:pybind11|py)::arg\s*\(\s*\"(\w*)\"")
PATH_START = re.compile(r"\s*(?:::)?\s*[A-Za-z_][\w#]*")
PATH_NEXT = re.compile(r"\s*::\s*~?[A-Za-z_][\w#]*")
TAG = re.compile(
    r"^[@\\](?:param|tparam|returns?|retval|exception|throws?|note|warning|pre"
    r"|post|see|sa|deprecated|invariant|remark|attention|todo|since)\b"
)
CPP_WORDS = {"True": "true", "False": "false", "None": "nullptr"}
CPP_WORD = re.compile(r"(?<!\w)(True|False|None)(?!\w)")
OPTIONAL = re.compile(r"\boptional\b")
BLOCK_TITLES = ("Args:", "Returns:", "Raises:") + tuple(
    title + ":" for title in set(generator.SECTIONS.values())
)
ESCAPE = re.compile(r"\\(x[0-9A-Fa-f]+|[0-7]{1,3}|.)", re.S)
SIMPLE_ESCAPES = {"n": "\n", "t": "\t", "r": "\r", "a": "\a", "b": "\b", "f": "\f"}


# ---------------------------------------------------------------- bindings


@dataclasses.dataclass
class Binding:
    """A docstring literal of a binding call; start and end delimit it in the
    file (adjacent literals included). references: the C++ paths it binds;
    signature: parameter types from static_cast, overload_cast or init."""

    file: str
    module: str
    line: int
    kind: str
    python_name: str
    text: str
    start: int
    end: int
    arg_names: tuple
    references: list = dataclasses.field(default_factory=list)
    signature: tuple = None
    python_only: str = ""


def mask(text):
    """The text with comments, line continuations and string/char literal
    contents blanked (quotes kept, offsets and newlines unchanged)."""
    out = list(text)
    i, n = 0, len(text)

    def blank(begin, end):
        for k in range(begin, end):
            if out[k] != "\n":
                out[k] = " "

    while i < n:
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            blank(i, j)
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            blank(i, j)
            i = j
        elif text[i] == '"' and re.search(r"(?:^|\W)(?:u8|u|U|L)?R$", text[i - 4 : i]):
            delimiter = text[i + 1 : text.find("(", i)]
            j = text.find(")" + delimiter + '"', i)
            j = n if j < 0 else j + len(delimiter) + 1
            blank(i + 1, j)
            i = j + 1
        elif text[i] == '"' or (text[i] == "'" and not text[i - 1 : i].isalnum()):
            j = i + 1
            while j < n and text[j] != text[i] and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            blank(i + 1, j)
            i = j + 1
        else:
            i += 1
    return re.sub(r"\\(?=\r?\n)", " ", "".join(out))


def matching(masked, index):
    """Index of the bracket closing the one at index (or len(masked)); inside
    angle brackets, a ; { or } means they were no template arguments."""
    stack = [masked[index]]
    for i in range(index + 1, len(masked)):
        c = masked[i]
        if c in "([{" or (c == "<" and stack[-1] == "<"):
            stack.append(c)
        elif stack[-1] == "<" and c == ">":
            stack.pop()
        elif stack[-1] == "<" and c in ";{}":
            return len(masked)
        elif c in ")]}":
            if "([{"[")]}".index(c)] != stack[-1]:
                return len(masked)
            stack.pop()
        if not stack:
            return i
    return len(masked)


def split_arguments(masked, begin, end):
    """[(start, end)] of the top-level arguments of masked[begin:end]; angle
    brackets count only after an identifier (template arguments)."""
    arguments = []
    depth = angles = 0
    start = begin
    for i in range(begin, end):
        c = masked[i]
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
        elif depth or (c == "," and angles):
            continue
        elif c == "<" and re.search(r"\w\s*$", masked[start:i]):
            angles += masked[i + 1 : i + 2] not in ("<", "=")
        elif c == ">" and angles and masked[i - 1] != "-":
            angles -= 1
        elif c == ",":
            arguments.append((start, i))
            start = i + 1
    if masked[start:end].strip():
        arguments.append((start, end))
    return arguments


def unescape(content):
    """The value of the contents of a C string literal (UTF-8 bytes)."""
    data = bytearray()
    position = 0
    for match in ESCAPE.finditer(content):
        data += content[position : match.start()].encode("utf-8")
        escape = match.group(1)
        if escape[0] == "x":
            data.append(int(escape[1:], 16) & 0xFF)
        elif escape[0] in "01234567":
            data.append(int(escape, 8) & 0xFF)
        else:
            data += SIMPLE_ESCAPES.get(escape, escape).encode("utf-8")
        position = match.end()
    data += content[position:].encode("utf-8")
    return data.decode("utf-8", errors="replace")


def literal(text, masked, begin, end):
    """(value, start, end) if the argument is only adjacent string literals."""
    if not re.fullmatch(r'(?:\s|"[^"\n]*")*"[^"\n]*"\s*', masked[begin:end]):
        return None
    spans = [
        (begin + m.start(), begin + m.end())
        for m in re.finditer(r'"[^"\n]*"', masked[begin:end])
    ]
    value = "".join(unescape(text[s + 1 : e - 1]) for s, e in spans)
    return value, spans[0][0], spans[-1][1]


def name_tokens(path):
    """("geode", "SurfaceMesh", "edges") of
    "geode::SurfaceMesh##dimension##D::edges" or "SurfaceMesh< 3 >::edges"."""
    path = re.sub(r"\b(?:typename|const|struct|class|enum)\b|\s+", "", path)
    path = generator.strip_template_arguments(path)
    tokens = [token.split("##")[0] for token in path.split("::")]
    return tuple(token for token in tokens if token)


def references(masked, begin, end):
    """The `&qualified::name` (address-of) paths of masked[begin:end]; an
    unqualified one only outside a lambda body (not a local variable)."""
    found = []
    for match in re.finditer(r"&", masked[begin:end]):
        i = begin + match.start()
        before = masked[begin:i].rstrip()
        if before and before[-1] not in "(,={" and not before.endswith("return"):
            continue
        j = i + 1
        part = PATH_START.match(masked, j)
        while part:
            j = part.end()
            template = re.compile(r"\s*<").match(masked, j)
            if template:
                close = matching(masked, template.end() - 1)
                if close >= end:
                    break
                j = close + 1
            part = PATH_NEXT.match(masked, j)
        tokens = name_tokens(masked[i + 1 : j])
        if len(tokens) == 1 and before.count("{") > before.count("}"):
            continue
        if tokens and tokens not in found:
            found.append(tokens)
    return found


def template_arguments(masked, open_index):
    close = matching(masked, open_index)
    arguments = split_arguments(masked, open_index + 1, close)
    return [masked[s:e].strip() for s, e in arguments], close


def signature_types(masked, begin, end):
    """The parameter types of overload_cast< types > or static_cast< R (
    X::* )( types ) > in masked[begin:end], or None."""
    cast = re.compile(r"\boverload_cast\s*<").search(masked, begin, end)
    if cast:
        return tuple(template_arguments(masked, cast.end() - 1)[0])
    pointer = re.compile(r"(?:::\s*)?\*\s*\)\s*\(").search(masked, begin, end)
    if not pointer:
        return None
    close = matching(masked, pointer.end() - 1)
    arguments = split_arguments(masked, pointer.end(), close)
    return tuple(masked[s:e].strip() for s, e in arguments)


def statement_start(masked, index):
    depth = 0
    for i in range(index - 1, -1, -1):
        c = masked[i]
        if (c == ";" and depth == 0) or (c in "([{" and depth == 0):
            return i + 1
        if c == "}" and depth == 0:
            return i + 1
        depth += (c in ")]}") - (c in "([{")
    return 0


def receiver_class(masked, index):
    """The class (template argument of class_) a chained call applies to: in
    the statement, or in the declaration of the variable the statement starts
    with (`vertex.def(...)`, `define_string_representation( vertex, ... )`)."""
    start = statement_start(masked, index)
    match = re.compile(r"class_\s*<").search(masked, start, index)
    variable = re.compile(r"\s*(\w+)\s*(?:\(\s*(\w+)\s*,)?").match(masked, start)
    for name in filter(None, variable.groups() if variable and not match else ()):
        declaration = r"\bauto\s*&?\s*%s\s*=|class_\s*<[^;]*?>\s*%s\s*[({]"
        found = list(re.finditer(declaration % (name, name), masked[:start]))
        if found:
            start = found[-1].start()
            match = re.compile(r"class_\s*<").search(masked, start, index)
            break
    if not match:
        return None
    arguments, _ = template_arguments(masked, match.end() - 1)
    return name_tokens(arguments[0]) if arguments else None


def dynamic_name(text, masked, expression, before):
    """"Shape*" for a name built at run time (name##dimension.c_str() with
    name##dimension = "Shape" + ...), else the expression."""
    variable = re.match(r"([\w#]+)\.c_str\(\)$", expression)
    pattern = r"\b%s\s*=" % re.escape(variable.group(1)) if variable else None
    found = list(re.finditer(pattern, masked[:before])) if pattern else []
    if not found:
        return expression
    start = found[-1].end()
    value = re.compile(r'"[^"\n]*"').search(masked, start, masked.find(";", start))
    if not value:
        return expression
    return unescape(text[value.start() + 1 : value.end() - 1]) + "*"


def parse_bindings(text, file, module):
    """The Binding of every docstring literal of a binding source."""
    masked = mask(text)
    bindings = []
    for match in CALL.finditer(masked):
        kind = match.group(1) or match.group(2) or match.group(3)
        open_index = match.end() - 1
        template = None
        if masked[open_index] == "<":
            template, close = template_arguments(masked, open_index)
            after = re.compile(r"\s*\w*\s*[({]").match(masked, close + 1)
            if not after:
                continue
            open_index = after.end() - 1
        close = matching(masked, open_index)
        arguments = split_arguments(masked, open_index + 1, close)
        values = [literal(text, masked, s, e) for s, e in arguments]
        name_index = NAME_INDEX.get(kind, 0)
        if name_index >= len(arguments):
            continue
        if values[name_index]:
            python_name = values[name_index][0]
        else:
            python_name = " ".join(masked[slice(*arguments[name_index])].split())
            if re.search(r"::(?:init|self)\b", python_name):
                name_index = -1
                python_name = "__init__" if "init" in python_name else python_name
            else:
                python_name = dynamic_name(text, masked, python_name, match.start())
        documented = [
            k
            for k, value in enumerate(values)
            if value and k != name_index and not (kind == "native_enum" and k == 2)
        ]
        if not documented:
            continue
        doc = values[documented[-1]]
        rest = [
            arguments[k]
            for k in range(len(arguments))
            if k not in (name_index, documented[-1]) and not values[k]
        ]
        names = [ARG_NAME.match(text[s:e]) for s, e in rest]
        names = tuple(name.group(1) for name in names if name)
        line = masked.count("\n", 0, match.start()) + 1
        binding = Binding(file, module, line, kind, python_name, *doc, names)
        code = [(s, e) for s, e in rest if not OPTION.match(masked[s:e])]
        if template is not None:
            binding.references = [name_tokens(template[0])] if template else []
        elif kind == "value":
            binding.references = [name_tokens(masked[s:e]) for s, e in code[:1]]
        else:
            describe_callable(binding, masked, code, open_index)
        bindings.append(binding)
    return bindings


def describe_callable(binding, masked, code, open_index):
    """Set the references, signature or python_only reason of a def call."""
    joined = " ".join(masked[s:e] for s, e in code)
    if DUNDER.match(binding.python_name) and binding.python_name != "__init__":
        binding.python_only = "dunder " + binding.python_name
        return
    if re.search(r"\b(?:pybind11|py)::self\b", joined):
        binding.python_only = "operator"
        return
    for s, e in code:
        for reference in references(masked, s, e):
            if reference not in binding.references:
                binding.references.append(reference)
        if binding.signature is None:
            binding.signature = signature_types(masked, s, e)
    init = re.compile(r"\b(?:pybind11|py)::init\s*<")
    start = next(filter(None, (init.search(masked, s, e) for s, e in code)), None)
    if start:
        binding.signature = tuple(template_arguments(masked, start.end() - 1)[0])
        cls = receiver_class(masked, open_index)
        binding.references = [cls + (cls[-1],)] if cls else []
        return
    if binding.kind.startswith("def_property"):
        binding.references = binding.references[:1]
    if not binding.references:
        texts = [masked[s:e] for s, e in code]
        if any(LAMBDA.match(t) or re.search(r"\binit\s*\(", t) for t in texts):
            binding.python_only = "lambda without C++ member"
        elif texts and re.fullmatch(r"\s*(?:::)?[\w:#<>\s,]+", texts[0]):
            binding.references = [name_tokens(texts[0])]


def installed_helpers(repo):
    path = os.path.join(repo, HELPERS)
    if not os.path.isfile(path):
        return set()
    helpers = re.findall(r"\$\{helpers_source\}/([^\"\s]+)", read(path))
    return {os.path.normpath(os.path.join(BINDINGS, helper)) for helper in helpers}


def binding_files(repo, modules):
    """[(module, file relative to repo)] of the binding sources to read."""
    root = os.path.join(repo, BINDINGS)
    excluded = installed_helpers(repo)
    files = []
    for module in modules or sorted(os.listdir(root)):
        directory = os.path.join(root, module)
        if not os.path.isdir(directory):
            if modules:
                raise SystemExit("unknown module: " + directory)
            continue
        for folder, _, names in sorted(os.walk(directory)):
            for name in sorted(names):
                relative = os.path.relpath(os.path.join(folder, name), repo)
                if name.endswith((".cpp", ".hpp")) and (
                    os.path.normpath(relative) not in excluded
                ):
                    files.append((module, relative.replace("\\", "/")))
    return files


def read(path):
    with open(path, newline="", encoding="utf-8") as file:
        return file.read()


# -------------------------------------------------------------- resolution


@dataclasses.dataclass
class Entry:
    """A binding docstring resolved: tokens are its DOC( ... ) arguments,
    header the text of that macro, target the entity apply-headers writes."""

    binding: Binding
    status: str
    entity: object = None
    tokens: tuple = None
    header: str = ""
    flags: tuple = ()
    note: str = ""
    target: object = None
    remainder: str = None


def python_remarks(text):
    return tuple(sorted({match.group(0) for match in PYTHON_REMARKS.finditer(text)}))


def cpp_text(text, none="nullptr"):
    """The text with True/False/None as true/false/<none>."""
    words = {**CPP_WORDS, "None": none}
    return CPP_WORD.sub(lambda match: words[match.group(1)], text)


def none_word(entity):
    """std::nullopt for a function returning or a variable of an optional
    type, else nullptr: the C++ word of None in the comment of an entity."""
    return "std::nullopt" if OPTIONAL.search(entity.declared_type) else "nullptr"


def normalize(text):
    return cpp_text(" ".join(text.split())).rstrip(".").rstrip()


def description(text):
    """The paragraphs of a rendered header text before its blocks (Args:,
    Returns:, Note: ...)."""
    paragraphs = []
    for paragraph in text.split("\n\n"):
        if paragraph.startswith(BLOCK_TITLES):
            break
        paragraphs.append(paragraph)
    return "\n\n".join(paragraphs)


def entity_name(entity):
    name = "::".join(entity.scope + (entity.name,))
    if entity.parameters is not None:
        name += "(%s)" % ", ".join(entity.parameters)
    return name


def type_key(type_name):
    return re.sub(r"\b(?:const|volatile|typename)\b|[\s&*]|\b\w+::", "", type_name)


class Index:
    """The entities of the headers, their DOC identifiers and macros."""

    def __init__(self, entities):
        self.entities = entities
        self.identifiers = generator.assign_identifiers(entities)
        self.macros = generator.docstrings(entities)
        self.by_name = {}
        self.by_refid = {}
        for entity in entities:
            self.by_name.setdefault(entity.name, []).append(entity)
            self.by_refid[entity.refid] = entity

    def header_text(self, entity):
        return self.macros.get(generator.macro_name(self.identifiers[entity]), "")

    def lookup(self, tokens, kinds, depth=0):
        """The entities (one overload group) named by tokens, found as is,
        with a "<n>D" alias suffix removed, or in a base class; or a reason."""
        alias = tuple(re.sub(r"(?<=[A-Za-z])\dD$", "", token) for token in tokens)
        for variant in (tokens, alias):
            found = [
                entity
                for entity in self.by_name.get(variant[-1], ())
                if entity.kind in kinds
                and (entity.scope + (entity.name,))[-len(variant) :] == variant
            ]
            paths = sorted({entity.scope + (entity.name,) for entity in found})
            shortest = [path for path in paths if len(path) == min(map(len, paths))]
            if len(shortest) > 1:
                return "ambiguous: " + ", ".join("::".join(path) for path in paths)
            if shortest:
                return [e for e in found if e.scope + (e.name,) == shortest[0]]
        classes = None
        if len(tokens) > 1 and depth < 10:
            classes = self.lookup(tokens[:-1], generator.CLASS_KINDS, depth + 1)
        if isinstance(classes, list):
            for refid in sorted({base for cls in classes for base in cls.bases}):
                base = self.by_refid.get(refid)
                if base:
                    path = base.scope + (base.name, tokens[-1])
                    found = self.lookup(path, kinds, depth + 1)
                    if isinstance(found, list):
                        return found
        return "no entity " + "::".join(tokens)

    def base_member(self, entity):
        """The documented member an undocumented override reimplements."""
        seen = set()
        while entity and not entity.text and entity.reimplements:
            if entity.reimplements[0] in seen:
                return None
            seen.add(entity.reimplements[0])
            entity = self.by_refid.get(entity.reimplements[0])
        return entity if entity and entity.text else None


def choose(candidates, binding, identifiers):
    """The overload a binding refers to (by signature types, then argument
    names, then arity), or a reason. Overloads sharing one DOC identifier
    (specializations, same text) give their documented one."""
    signature = binding.signature
    if len(candidates) > 1 and signature is not None:
        arity = [c for c in candidates if len(c.parameters or ()) == len(signature)]

        def score(candidate):
            pairs = zip(candidate.types or (), signature)
            return sum(type_key(a) == type_key(b) for a, b in pairs)

        if arity:
            best = max(map(score, arity))
            candidates = [c for c in arity if score(c) == best]
    if len(candidates) > 1:
        names = binding.arg_names
        exact = [c for c in candidates if c.parameters == names]
        same = [c for c in candidates if len(c.parameters or ()) == len(names)]
        candidates = exact or same or candidates
    if len({identifiers[c] for c in candidates}) == 1:
        return next((c for c in candidates if c.text), candidates[0])
    return "ambiguous overloads: " + ", ".join(entity_name(c) for c in candidates)


def remainder_split(text, header):
    """The Python-only tail of a binding text whose head is the header text
    (kept as a literal after DOC), or None."""
    if not header or description(header) != header or python_remarks(header):
        return None
    expected = " ".join(cpp_text(header).split())
    for match in re.finditer(r"\s+|(?=[.;,(])", text):
        head, tail = text[: match.start()], text[match.start() :]
        if " ".join(cpp_text(head).split()) == expected:
            if python_remarks(tail) and not python_remarks(head):
                return tail
    return None


def resolve(binding, index):
    """The Entry of a binding: status, entity, DOC tokens, flags."""
    entry = Entry(binding, "unresolved", flags=python_remarks(binding.text))
    if binding.python_only:
        entry.status, entry.note = "python-only", binding.python_only
        return entry
    if len(binding.references) != 1:
        paths = ", ".join("::".join(path) for path in binding.references)
        entry.note = "several members: " + paths if paths else "no C++ member"
        return entry
    kinds = KINDS.get(binding.kind, FUNCTIONS)
    if binding.kind.startswith("def_property"):
        kinds = FUNCTIONS + FIELDS
    entity = index.lookup(binding.references[0], kinds)
    if isinstance(entity, list):
        entity = choose(entity, binding, index.identifiers)
    if isinstance(entity, str):
        entry.note = entity
        return entry
    entry.entity = entry.target = entity
    entry.tokens = index.identifiers[entity]
    entry.header = index.header_text(entity)
    base = None if entity.text else index.base_member(entity)
    if base and normalize(binding.text) == normalize(description(base.text)):
        entry.tokens, entry.header = index.identifiers[base], base.text
        entry.target = None
        entry.note = "override: DOC of the base member " + entity_name(base)
    elif base:
        entry.note = "override differs from the base member %s: " % entity_name(base)
        entry.note += "comment on the override"
    if not entry.header:
        entry.status = "header-missing"
    elif normalize(binding.text) == normalize(description(entry.header)):
        entry.status = "identical"
    else:
        entry.remainder = remainder_split(binding.text, entry.header)
        entry.status = "differ" if entry.remainder is None else "identical"
        if entry.status == "differ" and not entity.text:
            entry.note += "; text of an overload sharing the DOC"
    if not 1 <= len(entry.tokens) <= 6:
        entry.note += "; DOC takes 1 to 6 names"
    return entry


def collect(repo, modules, doxygen):
    """Run doxygen on the current headers and resolve every binding."""
    with tempfile.TemporaryDirectory() as xml_dir:
        generator.run_doxygen(repo, xml_dir, doxygen)
        index = Index(generator.parse_entities(xml_dir))
    entries = []
    for module, file in binding_files(repo, modules):
        for binding in parse_bindings(read(os.path.join(repo, file)), file, module):
            entries.append(resolve(binding, index))
    return entries, index


def rewritable(entry):
    """Resolved, matching its header text, not flagged (but for a tail)."""
    return (
        entry.status == "identical"
        and 1 <= len(entry.tokens) <= 6
        and (not entry.flags or entry.remainder is not None)
    )


# ------------------------------------------------------------------ report


def summary(entries):
    counts = {}
    for entry in entries:
        row = counts.setdefault(
            entry.binding.module, dict.fromkeys(STATUSES + ("flagged",), 0)
        )
        row[entry.status] += 1
        row["flagged"] += bool(entry.flags)
    return counts


def entry_dict(entry):
    return {
        "location": "%s:%d" % (entry.binding.file, entry.binding.line),
        "module": entry.binding.module,
        "python_name": entry.binding.python_name,
        "entity": entity_name(entry.entity) if entry.entity else "",
        "declaration": entry.entity.location() if entry.entity else "",
        "doc": "DOC( %s )" % ", ".join(entry.tokens) if entry.tokens else "",
        "status": entry.status,
        "flags": list(entry.flags),
        "binding_text": entry.binding.text,
        "header_text": entry.header,
        "remainder": entry.remainder,
        "note": entry.note.strip("; "),
    }


def render_markdown(entries):
    def row(cells):
        cells = ["" if c is None else str(c) for c in cells]
        cells = [c.replace("|", "\\|").replace("\n", "<br>") for c in cells]
        return "| " + " | ".join(cells) + " |"

    keys = STATUSES + ("flagged",)
    counts = summary(entries)
    lines = ["# Docstring migration report", "", row(("module",) + keys)]
    lines.append("|---" * (len(keys) + 1) + "|")
    lines += [row([module] + [counts[module][k] for k in keys]) for module in counts]
    columns = [c for c in entry_dict(entries[0]) if c != "module"] if entries else []
    for module in counts:
        lines += ["", "## " + module, "", row(columns), "|---" * len(columns) + "|"]
        for entry in entries:
            if entry.binding.module == module:
                values = entry_dict(entry)
                values["flags"] = ", ".join(values["flags"])
                lines.append(row(values[column] for column in columns))
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------- header editing


def comment_lines(text, indent, kept, none="nullptr"):
    """The /*! */ block of a text (wrapped at 80 columns, doxygen commands
    escaped, True/False/None as true/false/<none>) and the kept tag lines."""
    width = max(80 - len(indent) - 3, 20)
    text = cpp_text(text, none).strip().replace("\\", "\\\\").replace("@", "\\@")
    body = []
    for number, paragraph in enumerate(text.split("\n\n")):
        body += [""] if number else []
        for line in paragraph.split("\n"):
            wrapped = textwrap.wrap(
                line, width, break_long_words=False, break_on_hyphens=False
            )
            body += wrapped or [""]
    lines = [" * " + line if line else " *" for line in body + kept]
    return [indent + line for line in ["/*!"] + lines + [" */"]]


def declaration_line(lines, entity):
    """0-based index of the first line of the declaration of an entity
    (template <...> and attribute lines included), or None."""
    index = entity.line - 1
    if entity.kind == "enumvalue":
        index = next((k for k in range(index, len(lines)) if "{" in lines[k]), index)
        pattern = re.compile(r"\s*%s\b\s*(?:=|,|$|//|/\*)" % re.escape(entity.name))
        for k in range(index, len(lines)):
            if pattern.match(lines[k].rstrip("\r\n")):
                return k
            if "}" in lines[k]:
                return None
        return None
    while index > 0:
        previous = re.sub(r"//.*$", "", lines[index - 1]).strip()
        if (
            not previous
            or previous.endswith((";", "{", "}", "*/", ":"))
            or previous.startswith(("#", "/*", "*"))
            or re.fullmatch(r"[A-Z0-9_]+\(.*\)", previous)
        ):
            return index
        index -= 1
    return index


def comment_block(lines, index):
    """(first, last) 0-based lines of the doc comment above a line, or None."""
    last = index - 1
    while last >= 0 and not lines[last].strip():
        last -= 1
    if last < 0:
        return None
    if lines[last].strip().startswith(("///", "//!")):
        first = last
        while first > 0 and lines[first - 1].strip().startswith(("///", "//!")):
            first -= 1
        return first, last
    if lines[last].strip().endswith("*/"):
        first = last
        while first >= 0 and "/*" not in lines[first]:
            first -= 1
        if first >= 0 and re.search(r"/\*[!*]", lines[first]):
            return first, last
    return None


def split_block(block_lines):
    """(description, kept lines) of a doc comment: the paragraphs of its tags
    (@param, @return, @note...) are kept, the rest (plain paragraphs, @brief,
    @details) is the description the binding text replaces."""
    replaced, kept = [], []
    current = replaced
    for line in block_lines:
        line = re.sub(r"^(?:/\*[!*]|//[/!]<?)|\*/$", "", line.strip()).strip()
        line = re.sub(r"^\* ?", "", line).rstrip()
        if not line or re.match(r"[@\\]\w+", line):
            current = kept if TAG.match(line) else replaced
        current.append(line)
    return " ".join(" ".join(replaced).split()), kept


def header_edit(lines, entity, text):
    """(first, last exclusive, new lines, old description, tags kept) of the
    comment of an entity, or a reason; first == last inserts."""
    index = declaration_line(lines, entity)
    if index is None:
        return "declaration of %s not found" % entity.name
    newline = "\r\n" if lines[index].endswith("\r\n") else "\n"
    indent = re.match(r"[ \t]*", lines[index]).group(0)
    block = comment_block(lines, index) if entity.text else None
    if entity.text and block is None:
        return "comment of %s not found above its declaration" % entity.name
    old, kept, first, last = "", [], index, index
    if block:
        first, last = block[0], block[1] + 1
        old, kept = split_block(lines[first:last])
    comment = comment_lines(text, indent, kept, none_word(entity))
    new = [line + newline for line in comment]
    return first, last, new, old, bool(kept)


def where(binding):
    return "%s:%d %s" % (binding.file, binding.line, binding.python_name)


def header_targets(entries, index, messages):
    """{entity: entry} of the comments to write: header-missing and differ
    entries, but the flagged ones and the overload collisions (listed in
    messages). Bindings of one entity with other texts keep the header text
    if one of them has it; if none has it, none is written and all of them
    are listed, for a text true for all of them to be written by hand."""
    groups = {}
    for entry in entries:
        if entry.target is not None and not entry.flags:
            groups.setdefault(entry.target, []).append(entry)
    kept = {}
    for target, group in groups.items():
        identical = [e for e in group if e.status == "identical"]
        if identical or len({normalize(e.binding.text) for e in group}) == 1:
            kept[target] = (identical or group)[0]
        elif any(e.status in ("header-missing", "differ") for e in group):
            texts = "".join(
                "\n  %s: %s" % (where(e.binding), generator.c_string(e.binding.text))
                for e in group
            )
            messages.append(
                "manual (bindings disagree on %s, none matches the header):%s"
                % (entity_name(target), texts)
            )
    targets = {}
    for entry in entries:
        if entry.status not in ("header-missing", "differ") or entry.target is None:
            continue
        binding = entry.binding
        if entry.flags:
            flags = ", ".join(entry.flags)
            messages.append("manual (flagged %s): %s" % (flags, where(binding)))
            continue
        other = kept.get(entry.target)
        if other is None:
            continue
        if normalize(other.binding.text) != normalize(binding.text):
            messages.append(
                "manual (other text at %s:%d): %s"
                % (other.binding.file, other.binding.line, where(binding))
            )
        elif other is entry:
            targets[entry.target] = entry
    while targets:
        texts = {
            e: dataclasses.replace(e, text=t.binding.text) for e, t in targets.items()
        }
        try:
            generator.assign_identifiers([texts.get(e, e) for e in index.entities])
            return targets
        except generator.DocstringError as error:
            collisions = set(re.findall(r" (\S+):(\d+)", str(error)))
            left = {
                entity: entry
                for entity, entry in targets.items()
                if (entity.file, str(entity.line)) not in collisions
            }
            if len(left) == len(targets):
                raise
            for entity in set(targets) - set(left):
                messages.append(
                    "manual (would collide with another overload): %s:%d %s"
                    % (targets[entity].binding.file, targets[entity].binding.line,
                       entity_name(entity))
                )
            targets = left
    return targets


def apply_headers(repo, entries, index, review):
    """Write the binding texts into the headers; return the messages."""
    messages = []
    by_file = {}
    for entity, entry in header_targets(entries, index, messages).items():
        by_file.setdefault(entity.file, []).append((entity, entry))
    reviewed = []
    for file in sorted(by_file):
        path = os.path.join(repo, file)
        lines = read(path).splitlines(True)
        edits = []
        for entity, entry in by_file[file]:
            edit = header_edit(lines, entity, entry.binding.text)
            if isinstance(edit, str):
                binding = entry.binding
                location = "%s:%d" % (binding.file, binding.line)
                messages.append("manual (%s): %s" % (edit, location))
            elif lines[edit[0] : edit[1]] != edit[2]:
                edits.append(edit)
                if edit[0] != edit[1]:
                    reviewed.append((file, entity, entry, edit))
        for first, last, new, _, _ in sorted(edits, key=lambda e: e[0], reverse=True):
            lines[first:last] = new
        if edits:
            with open(path, "w", newline="", encoding="utf-8") as stream:
                stream.write("".join(lines))
            messages.append("wrote %d comment(s) in %s" % (len(edits), file))
    if reviewed:
        with open(review, "a", encoding="utf-8") as stream:
            for file, entity, entry, (first, _, _, old, kept) in reviewed:
                stream.write(
                    "### %s:%d `%s`\n\nBinding: %s:%d\n\nOld text%s:\n\n> %s\n\n"
                    "New text:\n\n> %s\n\n"
                    % (file, first + 1, entity_name(entity), entry.binding.file,
                       entry.binding.line, " (tag lines kept)" if kept else "",
                       old, entry.binding.text.replace("\n", "\n> "))
                )
        messages.append("%d replaced comment(s) added to %s" % (len(reviewed), review))
    return messages


# --------------------------------------------------------- binding rewrite


def include_lines(repo, file):
    """The doc.hpp (relative, or installed by OpenGeode) and docstrings.hpp
    includes of a binding source."""
    source = os.path.join(repo, BINDINGS)
    relative = os.path.relpath(source, os.path.dirname(os.path.join(repo, file)))
    relative = relative.replace("\\", "/")
    doc = "#include <geode/bindings/python/doc.hpp>"
    if os.path.isfile(os.path.join(source, "doc.hpp")):
        doc = '#include "%s/doc.hpp"' % relative
    return [doc, '#include "%s/docstrings.hpp"' % relative]


def add_includes(text, includes):
    """The text with the missing includes after its last quoted include."""
    newline = "\r\n" if "\r\n" in text else "\n"
    lines = text.splitlines(True)
    missing = [include for include in includes if include + newline not in lines]
    if not missing:
        return text
    quoted = [k for k, line in enumerate(lines) if line.startswith('#include "')]
    other = [k for k, line in enumerate(lines) if line.startswith("#include")]
    position = quoted[-1] + 1 if quoted else (other[0] if other else 0)
    added = [include + newline for include in missing]
    lines[position:position] = added + ([newline] if other and not quoted else [])
    return "".join(lines)


def rewrite_bindings(repo, entries, clang_format):
    """Replace the rewritable literals by DOC( ... ); return the messages."""
    messages = []
    by_file = {}
    for entry in filter(rewritable, entries):
        by_file.setdefault(entry.binding.file, []).append(entry)
    paths = []
    for file in sorted(by_file):
        path = os.path.join(repo, file)
        text = read(path)
        for entry in sorted(by_file[file], key=lambda e: e.binding.start, reverse=True):
            doc = "DOC( %s )" % ", ".join(entry.tokens)
            if entry.remainder:
                doc += " " + generator.c_string(entry.remainder)
            text = text[: entry.binding.start] + doc + text[entry.binding.end :]
        with open(path, "w", newline="", encoding="utf-8") as stream:
            stream.write(add_includes(text, include_lines(repo, file)))
        paths.append(path)
        messages.append("rewrote %d docstring(s) in %s" % (len(by_file[file]), file))
    if paths and clang_format:
        if shutil.which(clang_format) is None:
            messages.append("%s not found: format the rewritten files" % clang_format)
        else:
            subprocess.run([clang_format, "-i", "--style=file"] + paths, check=True)
    left = summary([entry for entry in entries if not rewritable(entry)])
    for module, row in sorted(left.items()):
        counts = ", ".join("%s %d" % (key, n) for key, n in row.items() if n)
        messages.append("left as literals in %s: %s" % (module, counts))
    return messages


# -------------------------------------------------------------------- main


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--repo", default=os.getcwd(), help="project root (default: .)")
    parser.add_argument("--doxygen", default="doxygen", help="doxygen executable")
    commands = parser.add_subparsers(dest="command", required=True)
    report = commands.add_parser("report", help="status of every binding docstring")
    apply = commands.add_parser("apply-headers", help="write the texts in the headers")
    rewrite = commands.add_parser("rewrite-bindings", help="replace literals by DOC")
    for command in (report, apply, rewrite):
        command.add_argument(
            "--module",
            action="append",
            required=command is not report,
            help="folder of bindings/python/src (repeatable; report: all by default)",
        )
    report.add_argument("--format", choices=("markdown", "json"), default="markdown")
    report.add_argument("--output", help="file to write (default: standard output)")
    apply.add_argument(
        "--review", required=True, help="Markdown file the replaced comments go to"
    )
    rewrite.add_argument(
        "--clang-format", default="clang-format", help="'' to skip formatting"
    )
    arguments = parser.parse_args(argv)
    if shutil.which(arguments.doxygen) is None:
        print("doxygen not found: " + arguments.doxygen, file=sys.stderr)
        return 2
    repo = os.path.abspath(arguments.repo)
    try:
        entries, index = collect(repo, arguments.module, arguments.doxygen)
    except generator.DocstringError as error:
        print(error, file=sys.stderr)
        return 1
    if arguments.command == "report":
        if arguments.format == "json":
            content = {"summary": summary(entries)}
            content["entries"] = list(map(entry_dict, entries))
            content = json.dumps(content, indent=1) + "\n"
        else:
            content = render_markdown(entries)
        if arguments.output:
            with open(arguments.output, "w", encoding="utf-8") as stream:
                stream.write(content)
        else:
            sys.stdout.write(content)
        return 0
    if arguments.command == "apply-headers":
        messages = apply_headers(repo, entries, index, arguments.review)
    else:
        messages = rewrite_bindings(repo, entries, arguments.clang_format)
    print("\n".join(messages))
    return 0


if __name__ == "__main__":
    sys.exit(main())
