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

#pragma once

#include "../../docstrings.hpp"
#include <geode/bindings/python/doc.hpp>

#include <pybind11/native_enum.h>

#include <geode/model/mixin/core/component.hpp>

#include <geode/geosciences/simulation/helpers/simulation_report.hpp>

namespace geode
{
    void define_simulation_report( pybind11::module& module )
    {
        pybind11::native_enum< SIMULATION_ISSUE_SEVERITY >( module,
            "SimulationIssueSeverity", "enum.Enum",
            DOC( SIMULATION_ISSUE_SEVERITY ) )
            .value( "error", SIMULATION_ISSUE_SEVERITY::error )
            .value( "warning", SIMULATION_ISSUE_SEVERITY::warning )
            .finalize();
        pybind11::native_enum< SIMULATION_CHECK_STAGE >( module,
            "SimulationCheckStage", "enum.Enum", DOC( SIMULATION_CHECK_STAGE ) )
            .value( "problem", SIMULATION_CHECK_STAGE::problem )
            .value( "regions", SIMULATION_CHECK_STAGE::regions )
            .value( "mesh", SIMULATION_CHECK_STAGE::mesh )
            .value( "properties", SIMULATION_CHECK_STAGE::properties )
            .value( "simulator", SIMULATION_CHECK_STAGE::simulator )
            .finalize();
        pybind11::native_enum< SIMULATION_ELEMENT_TYPE >( module,
            "SimulationElementType", "enum.Enum",
            DOC( SIMULATION_ELEMENT_TYPE ) )
            .value( "none", SIMULATION_ELEMENT_TYPE::none )
            .value( "vertex", SIMULATION_ELEMENT_TYPE::vertex )
            .value( "polygon", SIMULATION_ELEMENT_TYPE::polygon )
            .value( "polyhedron", SIMULATION_ELEMENT_TYPE::polyhedron )
            .finalize();
        module.def( "simulation_check_stage_string",
            &simulation_check_stage_string, pybind11::arg( "stage" ),
            DOC( simulation_check_stage_string ) );

        pybind11::class_< SimulationIssueLocation > location_class(
            module, "SimulationIssueLocation", DOC( SimulationIssueLocation ) );
        define_string_representation( location_class,
            []( const SimulationIssueLocation& location ) {
                return "SimulationIssueLocation(component="
                       + python_repr( location.component ) + ", element_type="
                       + python_repr( location.element_type ) + ", nb_elements="
                       + python_repr( location.nb_elements ) + ")";
            } )
            .def( pybind11::init<>(), "Build an empty location" );
        def_readwrite_named( location_class, "component",
            &SimulationIssueLocation::component,
            DOC( SimulationIssueLocation, component ) );
        def_readwrite_named( location_class, "name",
            &SimulationIssueLocation::name,
            DOC( SimulationIssueLocation, name ) );
        def_readwrite_named( location_class, "element_type",
            &SimulationIssueLocation::element_type,
            DOC( SimulationIssueLocation, element_type ) );
        def_readwrite_named( location_class, "elements",
            &SimulationIssueLocation::elements,
            DOC( SimulationIssueLocation, elements ) );
        def_readwrite_named( location_class, "all_elements",
            &SimulationIssueLocation::all_elements,
            DOC( SimulationIssueLocation, all_elements ) );
        def_readwrite_named( location_class, "nb_elements",
            &SimulationIssueLocation::nb_elements,
            DOC( SimulationIssueLocation, nb_elements ) );
        def_readwrite_named( location_class, "detail",
            &SimulationIssueLocation::detail,
            DOC( SimulationIssueLocation, detail ) );

        pybind11::class_< SimulationIssue > issue_class(
            module, "SimulationIssue", DOC( SimulationIssue ) );
        define_string_representation( issue_class,
            []( const SimulationIssue& issue ) {
                return "SimulationIssue(severity="
                       + python_repr( issue.severity )
                       + ", stage=" + python_repr( issue.stage )
                       + ", subject=" + python_repr( issue.subject )
                       + ", message=" + python_repr( issue.message ) + ")";
            } )
            .def( "add_location", &SimulationIssue::add_location,
                pybind11::arg( "component" ),
                pybind11::return_value_policy::reference_internal,
                DOC( SimulationIssue, add_location ) )
            .def( "is_error", &SimulationIssue::is_error,
                DOC( SimulationIssue, is_error ) )
            .def_readonly( "severity", &SimulationIssue::severity,
                DOC( SimulationIssue, severity ) )
            .def_readonly( "stage", &SimulationIssue::stage,
                DOC( SimulationIssue, stage ) )
            .def_readonly( "subject", &SimulationIssue::subject,
                DOC( SimulationIssue, subject ) )
            .def_readonly( "message", &SimulationIssue::message,
                DOC( SimulationIssue, message ) )
            .def_readonly(
                "fix", &SimulationIssue::fix, DOC( SimulationIssue, fix ) )
            .def_readonly( "locations", &SimulationIssue::locations,
                DOC( SimulationIssue, locations ) );

        const auto add_issue =
            []( SimulationReport& report, SIMULATION_ISSUE_SEVERITY severity,
                SIMULATION_CHECK_STAGE stage, std::string subject,
                std::string message, std::string fix,
                std::vector< SimulationIssueLocation > locations ) {
                SimulationIssue issue{ severity, stage, std::move( subject ),
                    std::move( message ) };
                issue.fix = std::move( fix );
                issue.locations = std::move( locations );
                report.add_issue( std::move( issue ) );
            };
        define_string_representation(
            pybind11::class_< SimulationReport >(
                module, "SimulationReport", DOC( SimulationReport ) ),
            []( const SimulationReport& report ) {
                return "SimulationReport(simulator="
                       + python_repr( std::string{ report.simulator() } )
                       + ", model_name="
                       + python_repr( std::string{ report.model_name() } )
                       + ", nb_errors=" + python_repr( report.nb_errors() )
                       + ", nb_warnings=" + python_repr( report.nb_warnings() )
                       + ")";
            } )
            .def( pybind11::init<>(), "Build an empty report" )
            .def( "simulator", &SimulationReport::simulator,
                DOC( SimulationReport, simulator ) )
            .def( "set_simulator", &SimulationReport::set_simulator,
                pybind11::arg( "simulator" ),
                DOC( SimulationReport, set_simulator ) )
            .def( "model_name", &SimulationReport::model_name,
                DOC( SimulationReport, model_name ) )
            .def( "set_model_name", &SimulationReport::set_model_name,
                pybind11::arg( "model_name" ),
                DOC( SimulationReport, set_model_name ) )
            .def( "add_issue", add_issue, pybind11::arg( "severity" ),
                pybind11::arg( "stage" ), pybind11::arg( "subject" ),
                pybind11::arg( "message" ), pybind11::arg( "fix" ) = "",
                pybind11::arg( "locations" ) =
                    std::vector< SimulationIssueLocation >{},
                DOC( SimulationReport, add_issue ) )
            .def(
                "add_error",
                [add_issue]( SimulationReport& report,
                    SIMULATION_CHECK_STAGE stage, std::string subject,
                    std::string message, std::string fix,
                    std::vector< SimulationIssueLocation > locations ) {
                    add_issue( report, SIMULATION_ISSUE_SEVERITY::error, stage,
                        std::move( subject ), std::move( message ),
                        std::move( fix ), std::move( locations ) );
                },
                pybind11::arg( "stage" ), pybind11::arg( "subject" ),
                pybind11::arg( "message" ), pybind11::arg( "fix" ) = "",
                pybind11::arg( "locations" ) =
                    std::vector< SimulationIssueLocation >{},
                "Add an error with its stage, subject and message, and "
                "optionally how to fix it and its locations" )
            .def(
                "add_warning",
                [add_issue]( SimulationReport& report,
                    SIMULATION_CHECK_STAGE stage, std::string subject,
                    std::string message, std::string fix,
                    std::vector< SimulationIssueLocation > locations ) {
                    add_issue( report, SIMULATION_ISSUE_SEVERITY::warning,
                        stage, std::move( subject ), std::move( message ),
                        std::move( fix ), std::move( locations ) );
                },
                pybind11::arg( "stage" ), pybind11::arg( "subject" ),
                pybind11::arg( "message" ), pybind11::arg( "fix" ) = "",
                pybind11::arg( "locations" ) =
                    std::vector< SimulationIssueLocation >{},
                "Add a warning with its stage, subject and message, and "
                "optionally how to fix it and its locations" )
            .def( "is_simulable", &SimulationReport::is_simulable,
                DOC( SimulationReport, is_simulable ) )
            .def( "nb_errors", &SimulationReport::nb_errors,
                DOC( SimulationReport, nb_errors ) )
            .def( "nb_warnings", &SimulationReport::nb_warnings,
                DOC( SimulationReport, nb_warnings ) )
            .def(
                "issues",
                []( const SimulationReport& report ) {
                    return report.issues();
                },
                "Return a list of copies of the issues, in the order they "
                "were added" )
            .def(
                "stage_issues",
                []( const SimulationReport& report,
                    SIMULATION_CHECK_STAGE stage ) {
                    std::vector< SimulationIssue > issues;
                    for( const auto* issue : report.issues( stage ) )
                    {
                        issues.push_back( *issue );
                    }
                    return issues;
                },
                pybind11::arg( "stage" ),
                "Return a list of copies of the issues of the "
                "SimulationCheckStage" );
    }
} // namespace geode
