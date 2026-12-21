# -*- coding: utf-8 -*-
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

"""cmake/migrate_docstrings.py on a fixture project written in a temporary
directory (headers, bindings, an installed helper): the report gives the
status of every binding docstring, apply-headers writes the expected header
comments and review file, rewrite-bindings the expected DOC( ... ) calls and
includes, CRLF files stay CRLF and running each command twice changes nothing.
Skipped without doxygen (exit code SKIPPED, the SKIP_RETURN_CODE of the ctest
test). Argument: the path of migrate_docstrings.py."""

import geode_test_env

import json
import os
import shutil
import subprocess
import sys
import tempfile

SCRIPT = os.path.abspath(sys.argv[1])
SKIPPED = 77
CLANG_FORMAT = os.path.join(os.path.dirname(os.path.dirname(SCRIPT)), ".clang-format")
sys.path.insert(0, os.path.dirname(SCRIPT))
import generate_docstrings  # noqa: E402
import migrate_docstrings  # noqa: E402

SHAPES = """namespace geode
{
    /*!
     * Old shape text.
     */
    template < index_t dimension >
    class opengeode_fixture_api Shape
    {
    public:
        Shape( double size );

        /*!
         * Return the area.
         */
        [[nodiscard]] virtual double area() const;

        [[nodiscard]] double
            perimeter( int sides ) const;

        /*!
         * Old scale text.
         * @param[in] factor Scale factor.
         * @return The new size.
         * @details Old detail.
         *
         * Old paragraph.
         */
        bool scale( double factor );

        void move( int x );
        void move( int x, int y );

        /*!
         * Return the name.
         */
        [[nodiscard]] std::string name() const;

        /*!
         * Return true if the shape has no area.
         */
        [[nodiscard]] bool is_empty() const;

        [[nodiscard]] const std::optional< double >& radius() const;

        static int count();

        /*!
         * Describe the shape.
         */
        virtual std::string describe() const;
    };

    class Square : public Shape< 2 >
    {
    public:
        double area() const override;

        std::string describe() const override;

        /*!
         * Length of the side
         */
        double side;

        std::optional< std::string > label;
    };

    template < index_t dimension >
    [[nodiscard]] double size_of( const Shape< dimension >& shape );
} // namespace geode
"""

SHAPES_APPLIED = """namespace geode
{
    /*!
     * A shape whose size is given at construction: its area, perimeter and name
     */
    template < index_t dimension >
    class opengeode_fixture_api Shape
    {
    public:
        /*!
         * Build a shape of the given size
         */
        Shape( double size );

        /*!
         * Return the area.
         */
        [[nodiscard]] virtual double area() const;

        /*!
         * Return the perimeter of a polygon with this number of sides
         */
        [[nodiscard]] double
            perimeter( int sides ) const;

        /*!
         * Scale the shape by the given factor and return true if its size
         * changed, nullptr never
         * @param[in] factor Scale factor.
         * @return The new size.
         */
        bool scale( double factor );

        /*!
         * Move along x
         */
        void move( int x );
        /*!
         * Move along x and y
         */
        void move( int x, int y );

        /*!
         * Return the name.
         */
        [[nodiscard]] std::string name() const;

        /*!
         * Return true if the shape has no area.
         */
        [[nodiscard]] bool is_empty() const;

        /*!
         * Return the radius, std::nullopt for a polygon
         */
        [[nodiscard]] const std::optional< double >& radius() const;

        static int count();

        /*!
         * Describe the shape.
         */
        virtual std::string describe() const;
    };

    /*!
     * Square shape
     */
    class Square : public Shape< 2 >
    {
    public:
        double area() const override;

        /*!
         * Describe the square
         */
        std::string describe() const override;

        /*!
         * Length of the side
         */
        double side;

        /*!
         * Label of the square, std::nullopt if unset
         */
        std::optional< std::string > label;
    };

    template < index_t dimension >
    [[nodiscard]] double size_of( const Shape< dimension >& shape );
} // namespace geode
"""

COLOR = """namespace geode
{
    enum struct Color
    {
        red,
        green
    };

    /*!
     * Return the number of shapes.
     */
    int shape_count();
} // namespace geode
"""

COLOR_APPLIED = """namespace geode
{
    /*!
     * Colors of a shape
     */
    enum struct Color
    {
        /*!
         * Red color
         */
        red,
        green
    };

    /*!
     * Return the number of shapes.
     */
    int shape_count();
} // namespace geode
"""

SHAPES_BINDING = r"""#include "../common.hpp"

#include <geode/fixture/shapes.hpp>

#define PYTHON_SHAPE( dimension )                                              \
    const auto name##dimension =                                               \
        "Shape" + std::to_string( dimension ) + "D";                           \
    pybind11::class_< Shape##dimension##D >( module,                           \
        name##dimension.c_str(),                                               \
        "A shape whose size is given at construction: its area, perimeter "    \
        "and name" )                                                           \
        .def( pybind11::init< double >(), pybind11::arg( "size" ),             \
            "Build a shape of the given size" )                                \
        .def( "area", &Shape##dimension##D::area, "Return the area" )          \
        .def( "perimeter",                                                     \
            geode::checked( "perimeter", &Shape##dimension##D::perimeter,      \
                geode::SideCheck{} ),                                          \
            "Return the perimeter of a polygon with this number of sides",     \
            pybind11::arg( "sides" ) )                                         \
        .def( "scale", &Shape##dimension##D::scale, pybind11::arg( "factor" ), \
            "Scale the shape by the given factor and return True if its size " \
            "changed, None never" )                                            \
        .def( "move",                                                          \
            static_cast< void ( Shape##dimension##D::* )( int ) >(             \
                &Shape##dimension##D::move ),                                  \
            pybind11::arg( "x" ), "Move along x" )                             \
        .def( "move_xy",                                                       \
            static_cast< void ( Shape##dimension##D::* )( int, int ) >(        \
                &Shape##dimension##D::move ),                                  \
            pybind11::arg( "x" ), pybind11::arg( "y" ), "Move along x and y" ) \
        .def( "name", &Shape##dimension##D::name,                              \
            "Return the name. Raise IndexError if the shape is unnamed" )      \
        .def( "is_empty", &Shape##dimension##D::is_empty,                      \
            "Return True if the shape has no area" )                           \
        .def( "radius", &Shape##dimension##D::radius,                          \
            "Return the radius, None for a polygon" )                          \
        .def_static( "count", &Shape##dimension##D::count,                     \
            "Return the number of shapes; raise ValueError if there is none" ) \
        .def( "missing", &Shape##dimension##D::missing, "No such member" )     \
        .def(                                                                  \
            "__repr__",                                                        \
            []( const Shape##dimension##D& shape ) {                           \
                return std::string{ "Shape" };                                 \
            },                                                                 \
            "Return a description" )                                           \
        .def(                                                                  \
            "doubled_area",                                                    \
            []( const Shape##dimension##D& shape ) {                           \
                return 2 * shape.area();                                       \
            },                                                                 \
            "Return twice the area" )

namespace geode
{
    void define_shapes( pybind11::module& module )
    {
        PYTHON_SHAPE( 2 );
        PYTHON_SHAPE( 3 );
        pybind11::class_< Square, Shape2D > square(
            module, "Square", "Square shape" );
        square.def( "area", &Square::area, "Return the area." )
            .def( "describe", &Square::describe, "Describe the square" );
        def_readwrite_named(
            square, "side", &Square::side, "Length of the side" );
        def_readwrite_named(
            square, "length", &Square::side, "Side length of the square" );
        def_readwrite_named( square, "label", &Square::label,
            "Label of the square, None if unset" );
        module.def(
            "size_of2D", &size_of< 2 >, "Return the area of a 2D shape" );
        module.def(
            "size_of3D", &size_of< 3 >, "Return the volume of a 3D shape" );
    }
} // namespace geode
"""

COLOR_BINDING = """#include "../common.hpp"

#include <geode/fixture/color.hpp>

namespace geode
{
    void define_color( pybind11::module& module )
    {
        pybind11::native_enum< Color >(
            module, "Color", "enum.Enum", "Colors of a shape" )
            .value( "red", Color::red, "Red color" )
            .value( "green", Color::green )
            .finalize();
        module.def( "shape_count", &shape_count,
            "Return the number of shapes" );
    }
} // namespace geode
"""

HELPERS = """install(FILES "${helpers_source}/fixture/helper.hpp"
    DESTINATION "${helpers_destination}/fixture"
)
"""

HELPER = """#pragma once
template < typename Mapping >
void define_helper( pybind11::class_< Mapping >& mapping )
{
    mapping.def( "size", &Mapping::size, "Return the number of pairs" );
}
"""

STATUSES = {
    ("shapes.cpp", "Shape*"): ("differ", ()),
    ("shapes.cpp", "__init__"): ("header-missing", ()),
    ("shapes.cpp", "area"): ("identical", ()),
    ("shapes.cpp", "perimeter"): ("header-missing", ()),
    ("shapes.cpp", "scale"): ("differ", ()),
    ("shapes.cpp", "move"): ("header-missing", ()),
    ("shapes.cpp", "move_xy"): ("header-missing", ()),
    ("shapes.cpp", "name"): ("identical", ("IndexError", "Raise")),
    ("shapes.cpp", "is_empty"): ("identical", ()),
    ("shapes.cpp", "radius"): ("header-missing", ()),
    ("shapes.cpp", "count"): ("header-missing", ("ValueError", "raise")),
    ("shapes.cpp", "missing"): ("unresolved", ()),
    ("shapes.cpp", "__repr__"): ("python-only", ()),
    ("shapes.cpp", "doubled_area"): ("python-only", ()),
    ("shapes.cpp", "Square"): ("header-missing", ()),
    ("shapes.cpp", "describe"): ("header-missing", ()),
    ("shapes.cpp", "side"): ("identical", ()),
    ("shapes.cpp", "size_of2D"): ("header-missing", ()),
    ("shapes.cpp", "size_of3D"): ("header-missing", ()),
    ("shapes.cpp", "length"): ("differ", ()),
    ("shapes.cpp", "label"): ("header-missing", ()),
    ("color.cpp", "Color"): ("header-missing", ()),
    ("color.cpp", "red"): ("header-missing", ()),
    ("color.cpp", "shape_count"): ("identical", ()),
}

DOCS = [
    ("shapes.cpp", "DOC( geode, Shape ) )"),
    ("shapes.cpp", 'pybind11::arg( "size" ), DOC( geode, Shape, Shape ) )'),
    ("shapes.cpp", "&Shape##dimension##D::area, DOC( geode, Shape, area ) )"),
    ("shapes.cpp", 'DOC( geode, Shape, perimeter ), pybind11::arg( "sides" ) )'),
    ("shapes.cpp", 'pybind11::arg( "factor" ), DOC( geode, Shape, scale ) )'),
    ("shapes.cpp", 'pybind11::arg( "x" ), DOC( geode, Shape, move__x ) )'),
    ("shapes.cpp", 'pybind11::arg( "y" ), DOC( geode, Shape, move__x_y ) )'),
    ("shapes.cpp", 'DOC( geode, Shape, name ) " Raise IndexError if the shape is'),
    ("shapes.cpp", "&Shape##dimension##D::is_empty, DOC( geode, Shape, is_empty ) )"),
    ("shapes.cpp", 'square( module, "Square", DOC( geode, Square ) );'),
    ("shapes.cpp", 'square.def( "area", &Square::area, DOC( geode, Shape, area ) )'),
    ("shapes.cpp", '"describe", &Square::describe, DOC( geode, Square, describe ) );'),
    ("shapes.cpp", "&Square::side, DOC( geode, Square, side ) );"),
    ("shapes.cpp", "&Shape##dimension##D::radius, DOC( geode, Shape, radius ) )"),
    ("shapes.cpp", "&Square::label, DOC( geode, Square, label ) );"),
    ("color.cpp", '"enum.Enum", DOC( geode, Color ) )'),
    ("color.cpp", '.value( "red", Color::red, DOC( geode, Color, red ) )'),
    ("color.cpp", '"shape_count", &shape_count, DOC( geode, shape_count ) );'),
]

LITERALS = [
    ("shapes.cpp", '"Return the number of shapes; raise ValueError if there is none"'),
    ("shapes.cpp", '"No such member"'),
    ("shapes.cpp", '"Return a description"'),
    ("shapes.cpp", '"Return twice the area"'),
    ("shapes.cpp", '"Side length of the square"'),
    ("shapes.cpp", '"Return the area of a 2D shape"'),
    ("shapes.cpp", '"Return the volume of a 3D shape"'),
]


def expect(condition, message):
    if not condition:
        raise ValueError("[Test] " + message)


def write(path, content, newline="\n"):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", newline="", encoding="utf-8") as file:
        file.write(content.replace("\n", newline))


def read(path):
    with open(path, newline="", encoding="utf-8") as file:
        return file.read()


def write_project(project):
    headers = os.path.join(project, "include", "geode", "fixture")
    write(os.path.join(headers, "shapes.hpp"), SHAPES)
    write(os.path.join(headers, "color.hpp"), COLOR, "\r\n")
    source = os.path.join(project, "bindings", "python", "src")
    write(os.path.join(source, "doc.hpp"), "#pragma once\n")
    write(os.path.join(source, "fixture", "shapes.cpp"), SHAPES_BINDING)
    write(os.path.join(source, "fixture", "color.cpp"), COLOR_BINDING, "\r\n")
    write(os.path.join(source, "fixture", "helper.hpp"), HELPER)
    helpers = os.path.join(project, "bindings", "python", "helpers")
    write(os.path.join(helpers, "CMakeLists.txt"), HELPERS)
    shutil.copy(CLANG_FORMAT, os.path.join(project, ".clang-format"))


def run(project, *arguments):
    result = subprocess.run(
        [sys.executable, SCRIPT, "--repo", project, *arguments],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )
    expect(result.returncode == 0, " ".join(arguments) + " failed: " + result.stderr)
    return result.stdout


def snapshot(project):
    files = {}
    for folder, _, names in os.walk(project):
        for name in names:
            path = os.path.join(folder, name)
            files[os.path.relpath(path, project)] = read(path)
    return files


def check_report(project):
    report = json.loads(run(project, "report", "--format", "json"))
    statuses = {}
    for entry in report["entries"]:
        key = (os.path.basename(entry["location"].split(":")[0]), entry["python_name"])
        statuses[key] = (entry["status"], tuple(entry["flags"]))
    for key, expected in STATUSES.items():
        expect(statuses.get(key) == expected, "%s is %s" % (key, statuses.get(key)))
    expect(
        len(report["entries"]) == len(STATUSES) + 1,
        "unexpected entries: %s" % sorted(set(statuses) - set(STATUSES)),
    )
    entries = {entry["python_name"]: entry for entry in report["entries"]}
    expect(
        entries["name"]["remainder"] == " Raise IndexError if the shape is unnamed",
        "wrong Python-only remainder: %s" % entries["name"]["remainder"],
    )
    expect(
        entries["describe"]["entity"] == "geode::Square::describe()",
        "the override is not resolved to itself",
    )
    expect(
        "differs from the base member geode::Shape::describe()"
        in entries["describe"]["note"],
        "the override note is missing",
    )
    area = [e for e in report["entries"] if e["entity"] == "geode::Square::area()"]
    expect(
        len(area) == 1 and area[0]["doc"] == "DOC( geode, Shape, area )",
        "an undocumented override with the base text does not use the base DOC",
    )
    expect(
        entries["move_xy"]["entity"] == "geode::Shape::move(x, y)",
        "the static_cast overload is not chosen",
    )
    expect(report["summary"]["fixture"]["flagged"] == 2, "wrong flagged count")
    markdown = run(project, "report", "--module", "fixture")
    expect(
        "| fixture | 13 | 6 | 3 | 2 | 1 | 2 |" in markdown,
        "wrong Markdown summary:\n" + markdown,
    )


def check_apply(project, review):
    output = run(project, "apply-headers", "--module", "fixture", "--review", review)
    expect(
        "manual (flagged ValueError, raise): bindings/python/src/fixture/shapes.cpp"
        in output,
        "the flagged entry is not listed:\n" + output,
    )
    expect(
        "manual (other text at bindings/python/src/fixture/shapes.cpp:" in output
        and "shapes.cpp:65 length" in output,
        "a second text for one entity is not listed:\n" + output,
    )
    disagree = (
        "manual (bindings disagree on geode::size_of(shape), none matches the "
        "header):\n"
        '  bindings/python/src/fixture/shapes.cpp:69 size_of2D: '
        '"Return the area of a 2D shape"\n'
        '  bindings/python/src/fixture/shapes.cpp:71 size_of3D: '
        '"Return the volume of a 3D shape"'
    )
    expect(disagree in output, "disagreeing bindings are not listed:\n" + output)
    headers = os.path.join(project, "include", "geode", "fixture")
    shapes = read(os.path.join(headers, "shapes.hpp"))
    expect(shapes == SHAPES_APPLIED, "wrong comments in shapes.hpp:\n" + shapes)
    color = read(os.path.join(headers, "color.hpp"))
    expect(
        color == COLOR_APPLIED.replace("\n", "\r\n"),
        "wrong comments or line endings in the CRLF header:\n" + repr(color),
    )
    text = read(review)
    for line in (
        "### include/geode/fixture/shapes.hpp:3 `geode::Shape`",
        "> Old shape text.",
        "> A shape whose size is given at construction: its area, perimeter and name",
        "### include/geode/fixture/shapes.hpp:20 `geode::Shape::scale(factor)`",
        "Old text (tag lines kept):",
        "> Old scale text. @details Old detail. Old paragraph.",
        "> Scale the shape by the given factor and return True if its size changed, "
        "None never",
    ):
        expect(line in text, "the review file misses %r:\n%s" % (line, text))
    expect(text.count("### ") == 2, "the review lists insertions:\n" + text)
    before = snapshot(project)
    run(project, "apply-headers", "--module", "fixture", "--review", review)
    expect(snapshot(project) == before, "a second apply-headers changes the files")


def check_rewrite(project):
    clang_format = "clang-format" if shutil.which("clang-format") else ""
    arguments = ("rewrite-bindings", "--module", "fixture")
    arguments += ("--clang-format", clang_format)
    output = run(project, *arguments)
    for count, name in ((15, "shapes.cpp"), (3, "color.cpp")):
        expect(
            "rewrote %d docstring(s) in bindings/python/src/fixture/%s" % (count, name)
            in output,
            "wrong rewrite count:\n" + output,
        )
    source = os.path.join(project, "bindings", "python", "src", "fixture")
    texts = {}
    for name in ("shapes.cpp", "color.cpp"):
        texts[name] = read(os.path.join(source, name))
    for name, doc in DOCS + LITERALS:
        flat = " ".join(texts[name].replace("\\\n", " ").split())
        message = "%s misses %s:\n%s" % (name, doc, texts[name])
        expect(" ".join(doc.split()) in flat, message)
    includes = '#include "../common.hpp"\n#include "../doc.hpp"\n'
    includes += '#include "../docstrings.hpp"'
    for name, text in texts.items():
        expect(includes in text.replace("\r\n", "\n"), name + " misses the includes")
    expect("\r\n" not in texts["shapes.cpp"], "the LF binding has CRLF")
    expect(
        texts["color.cpp"].count("\n") == texts["color.cpp"].count("\r\n"),
        "the CRLF binding has LF lines",
    )
    macros = generate_docstrings.generate(project)
    for name, doc in DOCS:
        tokens = doc.split("DOC( ")[1].split(" )")[0].split(", ")
        macro = "#define %s " % generate_docstrings.macro_name(tokens)
        expect(macro in macros, "undefined " + doc)
    before = snapshot(project)
    run(project, *arguments)
    expect(snapshot(project) == before, "a second rewrite-bindings changes the files")


def check_downstream_include(migrator):
    with tempfile.TemporaryDirectory() as project:
        os.makedirs(os.path.join(project, "bindings", "python", "src"))
        includes = migrator.include_lines(project, "bindings/python/src/x/y.cpp")
    expect(
        includes
        == ["#include <geode/bindings/python/doc.hpp>", '#include "../docstrings.hpp"'],
        "wrong includes without a doc.hpp of the project: %s" % includes,
    )


if __name__ == "__main__":
    if shutil.which("doxygen") is None:
        print("doxygen not found: test skipped")
        sys.exit(SKIPPED)
    with tempfile.TemporaryDirectory() as project:
        write_project(project)
        check_report(project)
        check_apply(project, os.path.join(project, "review.md"))
        check_rewrite(project)
    check_downstream_include(migrate_docstrings)
    print("The binding docstrings migrate to the header comments")
