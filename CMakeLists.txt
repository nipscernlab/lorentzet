cmake_minimum_required(VERSION 3.24)
project(lorentzet LANGUAGES CXX)

# The compiler, Geant4, GeoModel, CLHEP, Eigen and ROOT are those of Athena 25.0.62 on CVMFS;
# scripts/build.sh sets them up inside the AlmaLinux 9 container of ATLAS (SOURCES.md).
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Geant4 10.6.3 EXACT REQUIRED CONFIG)
find_package(GeoModelCore REQUIRED CONFIG)
find_package(GeoModelIO REQUIRED CONFIG)
find_package(Eigen3 REQUIRED CONFIG)
find_package(Boost REQUIRED CONFIG COMPONENTS headers)
# The Gaudi headers that the Athena code includes (GaudiKernel/PhysicalConstants.h) are those of
# AthenaExternals, installed next to Geant4.
get_filename_component(ATHENA_EXTERNALS "${Geant4_DIR}/../.." ABSOLUTE)
# Only the matrix decomposition of ROOT is used, in the polynomial fit of the EMEC wheels, so its
# libraries come from root-config rather than from the ROOT CMake package and its dependencies.
find_program(ROOT_CONFIG root-config REQUIRED)
execute_process(COMMAND ${ROOT_CONFIG} --incdir OUTPUT_VARIABLE ROOT_INCLUDE_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND ${ROOT_CONFIG} --libdir OUTPUT_VARIABLE ROOT_LIBRARY_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
add_library(lorentzet_root INTERFACE)
target_include_directories(lorentzet_root SYSTEM INTERFACE ${ROOT_INCLUDE_DIR})
target_link_libraries(lorentzet_root INTERFACE
    ${ROOT_LIBRARY_DIR}/libMatrix.so ${ROOT_LIBRARY_DIR}/libMathCore.so
    ${ROOT_LIBRARY_DIR}/libCore.so)

# Athena code, as scripts/import_athena.sh copies and patches it (third_party/athena, NOTICE).
# PORTABLE_LAR_SHAPE is the switch Athena provides to build its LAr shapes without Gaudi.
set(ATHENA ${CMAKE_CURRENT_SOURCE_DIR}/third_party/athena)
file(GLOB ATHENA_SOURCES CONFIGURE_DEPENDS
    ${ATHENA}/Simulation/G4Utilities/Geo2G4/src/*.cxx
    ${ATHENA}/Simulation/G4Utilities/GeoMaterial2G4/src/*.cxx
    ${ATHENA}/DetectorDescription/GeoModel/GeoSpecialShapes/src/*.cxx
    ${ATHENA}/DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/*.cxx
    ${ATHENA}/DetectorDescription/GeoModel/GeoModelUtilities/src/*.cxx
    ${ATHENA}/TileCalorimeter/TileG4/TileGeoG4SD/src/*.cc
    ${ATHENA}/TileCalorimeter/TileSimEvent/src/*.cxx
    ${ATHENA}/LArCalorimeter/LArG4/LArG4Code/src/*.cc
    ${ATHENA}/LArCalorimeter/LArG4/LArG4Barrel/src/*.cxx
    ${ATHENA}/LArCalorimeter/LArG4/LArG4EC/src/*.cc
    ${ATHENA}/LArCalorimeter/LArG4/LArG4HEC/src/*.cc
    ${ATHENA}/LArCalorimeter/LArG4/LArG4FCAL/src/*.cc
    ${ATHENA}/LArCalorimeter/LArGeoModel/LArReadoutGeometry/src/*.cxx
    ${ATHENA}/LArCalorimeter/LArSimEvent/src/*.cxx
    ${ATHENA}/DetectorDescription/Identifier/src/*.cxx)
add_library(lorentzet_athena STATIC ${ATHENA_SOURCES}
    src/lorentzet/athena/EmecDataStore.cxx
    src/lorentzet/athena/LArTables.cxx
    src/lorentzet/athena/TileLookupLoader.cxx)
target_compile_definitions(lorentzet_athena PUBLIC PORTABLE_LAR_SHAPE)
# LArG4Code builds LArG4Identifier without its ROOT dictionary, as Athena does (LARG4NOROOT).
target_compile_definitions(lorentzet_athena PRIVATE LARG4NOROOT)
# In the portable build the LAr wheel headers use ATLAS_NOT_THREAD_SAFE without including the
# header that defines it, so that header of Athena is included first in every file.
target_compile_options(lorentzet_athena PUBLIC -include CxxUtils/checker_macros.h)
target_include_directories(lorentzet_athena PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/compat
    ${ATHENA}/Simulation/G4Utilities/Geo2G4/src
    ${ATHENA}/Simulation/G4Utilities/GeoMaterial2G4
    ${ATHENA}/DetectorDescription/GeoModel/GeoSpecialShapes
    ${ATHENA}/DetectorDescription/GeoModel/GeoModelUtilities
    ${ATHENA}/DetectorDescription/GeoPrimitives
    ${ATHENA}/Event/EventPrimitives
    ${ATHENA}/Control/CxxUtils
    ${ATHENA}/TileCalorimeter/TileG4/TileGeoG4SD
    ${ATHENA}/TileCalorimeter/TileG4/TileGeoG4SD/src
    ${ATHENA}/TileCalorimeter/TileG4/TileG4Interfaces
    ${ATHENA}/TileCalorimeter/TileSimEvent
    ${ATHENA}/LArCalorimeter/LArG4/LArG4Code
    ${ATHENA}/LArCalorimeter/LArG4/LArG4Barrel/src
    ${ATHENA}/LArCalorimeter/LArG4/LArG4EC
    ${ATHENA}/LArCalorimeter/LArG4/LArG4EC/src
    ${ATHENA}/LArCalorimeter/LArG4/LArG4HEC
    ${ATHENA}/LArCalorimeter/LArG4/LArG4HEC/src
    ${ATHENA}/LArCalorimeter/LArG4/LArG4FCAL/src
    ${ATHENA}/LArCalorimeter/LArGeoModel/LArReadoutGeometry
    ${ATHENA}/LArCalorimeter/LArSimEvent
    ${ATHENA}/Control/AthenaKernel
    ${ATHENA}/DetectorDescription/Identifier)
target_link_libraries(lorentzet_athena PUBLIC
    ${Geant4_LIBRARIES}
    GeoModelCore::GeoModelKernel
    Eigen3::Eigen
    Boost::headers
    lorentzet_root)
target_include_directories(lorentzet_athena SYSTEM PUBLIC
    ${Geant4_INCLUDE_DIRS}
    ${ATHENA_EXTERNALS}/include/Gaudi)

add_library(lorentzet_geometry STATIC
    src/lorentzet/geometry/AtlasGeometry.cxx
    src/lorentzet/geometry/AtlasRegions.cxx
    src/lorentzet/geometry/AtlasWorld.cxx
    src/lorentzet/geometry/LArAlignment.cxx)
target_link_libraries(lorentzet_geometry PUBLIC
    lorentzet_athena
    GeoModelIO::GeoModelRead
    GeoModelIO::GeoModelDBManager)

add_executable(lorentzet-geometry src/apps/lorentzet_geometry.cxx)
target_link_libraries(lorentzet-geometry PRIVATE lorentzet_geometry)

add_library(lorentzet_simulation STATIC
    src/lorentzet/simulation/LArHitsCollector.cxx
    src/lorentzet/simulation/TileHitsCollector.cxx)
target_link_libraries(lorentzet_simulation PUBLIC lorentzet_athena)

add_executable(lorentzet-simulate src/apps/lorentzet_simulate.cxx)
target_link_libraries(lorentzet-simulate PRIVATE lorentzet_geometry lorentzet_simulation)
