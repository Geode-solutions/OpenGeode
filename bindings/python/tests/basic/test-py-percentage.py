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
"""Percentage truthiness, float conversion and comparisons."""

import os
from fractions import Fraction
import tempfile

import geode_test_env

import opengeode as og


def check(condition, message):
    if not condition:
        raise ValueError("[Test] " + message)


def check_raises(exception, function, message):
    try:
        function()
    except exception:
        return
    except Exception as error:
        raise ValueError(f"[Test] {message}: raised {type(error).__name__}, not {exception.__name__}")
    raise ValueError(f"[Test] {message}: no {exception.__name__} raised")


def test_bool():
    check(not og.Percentage(0), "0% is falsy")
    check(bool(og.Percentage(0)) is False, "bool of 0% is False")
    check(bool(og.Percentage(0.5)) is True, "bool of 50% is True")
    check(bool(og.Percentage(1)) is True, "bool of 100% is True")
    check(bool(og.Percentage(1e-300)) is True, "a tiny positive Percentage is truthy")
    percentage = og.Percentage(0)
    percentage.set_value(0.25)
    check(bool(percentage), "set_value to 25% makes it truthy")
    percentage.set_value(0)
    check(not percentage, "set_value to 0 makes it falsy")


def test_float():
    check(float(og.Percentage(0.5)) == 0.5, "float of 50%")
    check(isinstance(float(og.Percentage(1)), float), "float returns a float")
    check(float(og.Percentage(0)) == 0.0, "float of 0%")
    check(abs(og.Percentage(0.25).value() - float(og.Percentage(0.25))) == 0, "float is value()")


def test_comparisons_between_percentages():
    low = og.Percentage(0.25)
    high = og.Percentage(0.75)
    same = og.Percentage(0.25)
    check(low == same and not (low != same), "equal Percentages")
    check(low != high and not (low == high), "different Percentages")
    check(low < high and not (high < low) and not (low < same), "<")
    check(low <= high and low <= same and not (high <= low), "<=")
    check(high > low and not (low > high) and not (low > same), ">")
    check(high >= low and low >= same and not (low >= high), ">=")
    check(max(low, high) is high and min(low, high) is low, "max and min")
    check(sorted([high, low]) == [low, high], "sorted")


def test_comparisons_with_numbers():
    half = og.Percentage(0.5)
    check(half == 0.5 and 0.5 == half, "== float both sides")
    check(half != 0.25 and 0.25 != half, "!= float both sides")
    check(not (half != 0.5) and not (0.5 != half), "!= equal float")
    check(og.Percentage(1) == 1 and 1 == og.Percentage(1), "== int both sides")
    check(og.Percentage(0) == 0 and 0 == og.Percentage(0), "== 0")
    check(og.Percentage(0) != 1 and 1 != og.Percentage(0), "!= int")
    check(half < 0.75 and 0.25 < half, "< float both sides")
    check(not (half < 0.5) and not (0.5 < half), "< equal float")
    check(half <= 0.5 and 0.5 <= half and half <= 1, "<= both sides")
    check(half > 0.25 and 0.75 > half and half > 0, "> both sides")
    check(half >= 0.5 and 0.5 >= half and not (half >= 1), ">= both sides")
    check(not (og.Percentage(0) > 0), "0% is not > 0")
    check(half == Fraction(1, 2) and Fraction(1, 2) == half, "== Fraction both sides")
    check(half < Fraction(3, 4) and Fraction(1, 4) < half, "< Fraction both sides")
    check(not (half == 10**400), "== an int too large for a float is False")
    check_raises(TypeError, lambda: half < 10**400, "< an int too large for a float")


def test_comparisons_with_unsupported_types():
    half = og.Percentage(0.5)
    check((half == "0.5") is False and ("0.5" == half) is False, "== str is False")
    check((half != "0.5") is True and ("0.5" != half) is True, "!= str is True")
    check((half == None) is False, "== None is False")
    check_raises(TypeError, lambda: half < "0.5", "< str")
    check_raises(TypeError, lambda: "0.5" < half, "str < Percentage")
    check_raises(TypeError, lambda: half <= None, "<= None")
    check_raises(TypeError, lambda: half > [], "> list")
    check_raises(TypeError, lambda: half >= "a", ">= str")


def test_unhashable():
    check_raises(TypeError, lambda: hash(og.Percentage(0.5)), "a mutable Percentage is unhashable")
    check_raises(TypeError, lambda: {og.Percentage(0.5)}, "a Percentage is not a set member")


def test_value_range():
    check_raises(og.OpenGeodeDataError, lambda: og.Percentage(-0.1), "negative value")
    check_raises(og.OpenGeodeDataError, lambda: og.Percentage(1.5), "value above 1")
    percentage = og.Percentage(0.5)
    check_raises(og.OpenGeodeDataError, lambda: percentage.set_value(2), "set_value above 1")
    check(percentage == 0.5, "a refused set_value keeps the value")


def test_loadable(directory):
    brep = og.BRep()
    brep_file = os.path.join(directory, "a.og_brep")
    og.save_brep(brep, brep_file)
    check(not og.is_brep_loadable(os.path.join(directory, "a.unknown")), "unknown extension is not a loadable BRep")
    check(og.is_brep_loadable(brep_file), "og_brep is a loadable BRep")
    check(og.is_brep_loadable(brep_file) == 1, "og_brep is fully loadable")

    surface = og.TriangulatedSurface3D.create()
    builder = og.TriangulatedSurfaceBuilder3D.create(surface)
    builder.create_point(og.Point3D([0, 0, 0]))
    builder.create_point(og.Point3D([1, 0, 0]))
    builder.create_point(og.Point3D([0, 1, 0]))
    builder.create_triangle([0, 1, 2])
    surface_file = os.path.join(directory, "a.og_tsf3d")
    og.save_triangulated_surface3D(surface, surface_file)
    check(
        not og.is_triangulated_surface_loadable3D(os.path.join(directory, "a.unknown")),
        "unknown extension is not a loadable TriangulatedSurface3D",
    )
    check(og.is_triangulated_surface_loadable3D(surface_file), "og_tsf3d is a loadable TriangulatedSurface3D")
    check(not og.is_loadable(og.TriangulatedSurface3D, os.path.join(directory, "a.unknown")), "generic is_loadable falsy")
    check(og.is_loadable(og.TriangulatedSurface3D, surface_file), "generic is_loadable truthy")


if __name__ == "__main__":
    test_bool()
    test_float()
    test_comparisons_between_percentages()
    test_comparisons_with_numbers()
    test_comparisons_with_unsupported_types()
    test_unhashable()
    test_value_range()
    with tempfile.TemporaryDirectory() as directory:
        test_loadable(directory)
