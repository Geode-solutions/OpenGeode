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
# all copies and substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

import os

import geode_test_env

import opengeode_py_basic as basic
import opengeode_py_geometry as geometry
import opengeode_py_mesh as mesh
import opengeode_py_model as model
import opengeode

PRESSURE = "pressure"
VELOCITY = "velocity"
TIMES = [0.0, 10.0]


def pressure(unique_vertex, time):
    return unique_vertex + time


# Polyhedra are numbered over all the Blocks, in brep.blocks() order
def velocity(polyhedron):
    return [float(polyhedron), 1.0, 2.0]


def create_unique_vertices(brep):
    vertices = mesh.PointSet3D.create()
    builder = mesh.PointSetBuilder3D.create(vertices)
    unique_vertices = []
    visited = [False] * brep.nb_unique_vertices()
    for block in brep.blocks():
        block_mesh = block.mesh()
        for vertex in range(block_mesh.nb_vertices()):
            unique_vertex = brep.unique_vertex(
                model.ComponentMeshVertex(block.component_id(), vertex)
            )
            if visited[unique_vertex]:
                continue
            visited[unique_vertex] = True
            builder.create_point(block_mesh.point(vertex))
            unique_vertices.append(unique_vertex)
    manager = vertices.vertex_attribute_manager()
    values = basic.AttributeValuesDouble()
    for time in TIMES:
        attribute_id = manager.create_time_step_attribute_variable_double(
            PRESSURE, time, values, basic.AttributeProperties()
        )
        attribute = manager.find_attribute_variable_double(attribute_id)
        for point, unique_vertex in enumerate(unique_vertices):
            attribute.set_value(point, pressure(unique_vertex, time))
    return vertices


def create_cell_barycenters(brep, translation):
    barycenters = mesh.PointSet3D.create()
    builder = mesh.PointSetBuilder3D.create(barycenters)
    manager = barycenters.vertex_attribute_manager()
    values = basic.AttributeValuesArrayDouble3()
    values.default_value = [0.0, 0.0, 0.0]
    values.no_value = [0.0, 0.0, 0.0]
    attribute_id = manager.create_time_step_attribute_variable_arraydouble3(
        VELOCITY, TIMES[1], values, basic.AttributeProperties()
    )
    attribute = manager.find_attribute_variable_arraydouble3(attribute_id)
    for block in brep.blocks():
        block_mesh = block.mesh()
        for polyhedron in range(block_mesh.nb_polyhedra()):
            point = builder.create_point(
                block_mesh.polyhedron_barycenter(polyhedron) + translation
            )
            attribute.set_value(point, velocity(point))
    return barycenters


def create_time_series(brep, translation=geometry.Point3D()):
    time_series = model.ExternalTimeSeries()
    time_series.set_unique_vertices(create_unique_vertices(brep))
    time_series.set_cell_barycenters(create_cell_barycenters(brep, translation))
    return time_series


def check_pressures(brep):
    for block in brep.blocks():
        block_mesh = block.mesh()
        series = basic.AttributeTimeSeriesDouble(
            block_mesh.vertex_attribute_manager(), PRESSURE
        )
        if series.nb_time_steps() != len(TIMES):
            raise ValueError("[Test] Wrong number of pressure time steps")
        for step, time in enumerate(TIMES):
            if series.time(step) != time:
                raise ValueError("[Test] Wrong pressure time")
            for vertex in range(block_mesh.nb_vertices()):
                unique_vertex = brep.unique_vertex(
                    model.ComponentMeshVertex(block.component_id(), vertex)
                )
                if series.value(step, vertex) != pressure(unique_vertex, time):
                    raise ValueError("[Test] Wrong pressure on vertex")


def check_velocities(brep):
    model_polyhedron = 0
    for block in brep.blocks():
        block_mesh = block.mesh()
        series = basic.AttributeTimeSeriesArrayDouble3(
            block_mesh.polyhedron_attribute_manager(), VELOCITY
        )
        if series.nb_time_steps() != 1 or series.time(0) != TIMES[1]:
            raise ValueError("[Test] Wrong velocity time steps")
        for polyhedron in range(block_mesh.nb_polyhedra()):
            if series.value(0, polyhedron) != velocity(model_polyhedron):
                raise ValueError("[Test] Wrong velocity on polyhedron")
            model_polyhedron += 1


# Barycenters of the first Block only (e.g. a simulation of some regions)
def create_first_block_time_series(brep, nb_missing_polyhedra):
    barycenters = create_cell_barycenters(brep, geometry.Point3D())
    nb_kept = next(iter(brep.blocks())).mesh().nb_polyhedra() - nb_missing_polyhedra
    to_delete = [point >= nb_kept for point in range(barycenters.nb_vertices())]
    mesh.PointSetBuilder3D.create(barycenters).delete_vertices(to_delete)
    time_series = model.ExternalTimeSeries()
    time_series.set_cell_barycenters(barycenters)
    return time_series


# The Blocks absent from the simulation are left untouched
def check_single_block(filename):
    brep = opengeode.load_one(model.load_brep(filename), filename)
    create_first_block_time_series(brep, 0).apply_to(brep)
    blocks = list(brep.blocks())
    block_mesh = blocks[0].mesh()
    series = basic.AttributeTimeSeriesArrayDouble3(
        block_mesh.polyhedron_attribute_manager(), VELOCITY
    )
    for polyhedron in range(block_mesh.nb_polyhedra()):
        if series.value(0, polyhedron) != velocity(polyhedron):
            raise ValueError("[Test] Wrong velocity on the first Block")
    for block in blocks[1:]:
        if block.mesh().polyhedron_attribute_manager().time_steps(VELOCITY):
            raise ValueError("[Test] The other Blocks should be left untouched")


# A Block represented in the simulation must have all its polyhedra matched
def check_single_block_unmatched(filename):
    brep = opengeode.load_one(model.load_brep(filename), filename)
    try:
        create_first_block_time_series(brep, 1).apply_to(brep)
    except basic.OpenGeodeDataError:
        pass
    else:
        raise ValueError("[Test] A partially matched Block should be rejected")
    for block in brep.blocks():
        if block.mesh().polyhedron_attribute_manager().time_steps(VELOCITY):
            raise ValueError("[Test] A rejected matching should write no value")


if __name__ == "__main__":
    model.OpenGeodeModelLibrary.initialize()
    test_dir = os.path.dirname(__file__)
    data_dir = os.path.abspath(os.path.join(test_dir, "../../../../tests/data"))
    filename = os.path.join(data_dir, "test_mesh3.og_brep")
    brep = opengeode.load_one(model.load_brep(filename), filename)
    time_series = create_time_series(brep)
    output = "python_time_series." + model.ExternalTimeSeries.native_extension_static()
    model.save_external_time_series(time_series, output)
    model.load_external_time_series(output).apply_to(brep)
    check_pressures(brep)
    check_velocities(brep)

    other = opengeode.load_one(model.load_brep(filename), filename)
    model.load_brep_time_series(other, output)
    check_pressures(other)

    wrong = create_time_series(
        brep, geometry.Point3D([100 * basic.GLOBAL_EPSILON, 0.0, 0.0])
    )
    try:
        wrong.apply_to(opengeode.load_one(model.load_brep(filename), filename))
    except Exception:
        pass
    else:
        raise ValueError("[Test] Translated barycenters should be rejected")

    check_single_block(filename)
    check_single_block_unmatched(filename)
