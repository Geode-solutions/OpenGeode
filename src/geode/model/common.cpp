/*
 * Copyright (c) 2019 - 2026 Geode-solutions
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 */

#include <geode/model/common.hpp>

#include <geode/mesh/common.hpp>

#include <geode/model/mixin/core/bitsery_archive.hpp>
#include <geode/model/representation/io/geode/geode_brep_input.hpp>
#include <geode/model/representation/io/geode/geode_brep_output.hpp>
#include <geode/model/representation/io/geode/geode_brep_time_series_input.hpp>
#include <geode/model/representation/io/geode/geode_section_input.hpp>
#include <geode/model/representation/io/geode/geode_section_output.hpp>
#include <geode/model/representation/io/geode/geode_wire_input.hpp>
#include <geode/model/representation/io/geode/geode_wire_output.hpp>

namespace
{
    void register_brep_input()
    {
        geode::BRepInputFactory::register_creator< geode::OpenGeodeBRepInput >(
            geode::OpenGeodeBRepOutput::extension().data() );
    }

    void register_section_input()
    {
        geode::SectionInputFactory::register_creator<
            geode::OpenGeodeSectionInput >(
            geode::OpenGeodeSectionOutput::extension().data() );
    }

    void register_brep_time_series_input()
    {
        geode::BRepTimeSeriesInputFactory::register_creator<
            geode::OpenGeodeBRepTimeSeriesInput >(
            geode::OpenGeodeBRepTimeSeriesInput::extension().data() );
    }

    void register_brep_output()
    {
        geode::BRepOutputFactory::register_creator<
            geode::OpenGeodeBRepOutput >(
            geode::OpenGeodeBRepOutput::extension().data() );
    }

    void register_section_output()
    {
        geode::SectionOutputFactory::register_creator<
            geode::OpenGeodeSectionOutput >(
            geode::OpenGeodeSectionOutput::extension().data() );
    }

    void register_wire_input()
    {
        geode::WireInputFactory::register_creator< geode::OpenGeodeWireInput >(
            geode::OpenGeodeWireOutput::extension().data() );
    }

    void register_wire_output()
    {
        geode::WireOutputFactory::register_creator<
            geode::OpenGeodeWireOutput >(
            geode::OpenGeodeWireOutput::extension().data() );
    }
} // namespace

namespace geode
{
    OPENGEODE_LIBRARY_IMPLEMENTATION( OpenGeode, Model )
    {
        OpenGeodeMeshLibrary::initialize();
        register_brep_input();
        register_section_input();
        register_wire_input();
        register_brep_time_series_input();
        register_brep_output();
        register_section_output();
        register_wire_output();
        BitseryExtensions::register_functions(
            register_model_serialize_pcontext,
            register_model_deserialize_pcontext );
    }
} // namespace geode
