cmake_minimum_required(VERSION 3.24)
project(lorentzet VERSION 0.1.0 LANGUAGES CXX)

# The compiler, Geant4, GeoModel, CLHEP, Eigen and ROOT are those of Athena 25.0.62 on CVMFS;
# scripts/build.sh sets them up inside the AlmaLinux 9 container of ATLAS (SOURCES.md).
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# scripts/coverage.sh turns this on: gcov counts the lines of src/ that the tests run, not those of
# the Athena code.
option(LORENTZET_COVERAGE "Count the lines of src/ that run" OFF)
if(LORENTZET_COVERAGE)
    file(GLOB_RECURSE COVERED_SOURCES CONFIGURE_DEPENDS src/*.cxx)
    set_source_files_properties(${COVERED_SOURCES} PROPERTIES COMPILE_OPTIONS --coverage)
    link_libraries(--coverage)
endif()

find_package(Geant4 10.6.3 EXACT REQUIRED CONFIG)
find_package(GeoModelCore REQUIRED CONFIG)
find_package(GeoModelIO REQUIRED CONFIG)
find_package(Eigen3 REQUIRED CONFIG)
find_package(Boost REQUIRED CONFIG COMPONENTS headers)
# HepMC3 3.3.1 numbers itself 3.03.01 in its CMake package.
find_package(HepMC3 3.03.01 EXACT REQUIRED CONFIG)
# TBB holds the barcodes of the legacy barcode service of the simulation truth, as in Athena.
find_package(TBB 2022.2.0 EXACT REQUIRED CONFIG)
# HepPDT, the particle data table of the simulation input, has no CMake package; scripts/build.sh
# puts the one of the LCG release of Athena 25.0.62 in the prefix path.
find_path(HEPPDT_INCLUDE_DIR HepPDT/ParticleDataTable.hh REQUIRED)
find_library(HEPPDT_LIBRARY HepPDT REQUIRED)
find_library(HEPPID_LIBRARY HepPID REQUIRED)
# The Gaudi headers that the Athena code includes (GaudiKernel/PhysicalConstants.h) are those of
# AthenaExternals, installed next to Geant4.
get_filename_component(ATHENA_EXTERNALS "${Geant4_DIR}/../.." ABSOLUTE)
# ROOT serves the matrix decomposition in the polynomial fit of the EMEC wheels and the hits file;
# its libraries come from root-config rather than from the ROOT CMake package and its dependencies.
find_program(ROOT_CONFIG root-config REQUIRED)
execute_process(COMMAND ${ROOT_CONFIG} --incdir OUTPUT_VARIABLE ROOT_INCLUDE_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND ${ROOT_CONFIG} --libdir OUTPUT_VARIABLE ROOT_LIBRARY_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND ${ROOT_CONFIG} --bindir OUTPUT_VARIABLE ROOT_BINARY_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
add_library(lorentzet_root INTERFACE)
target_include_directories(lorentzet_root SYSTEM INTERFACE ${ROOT_INCLUDE_DIR})
target_link_libraries(lorentzet_root INTERFACE
    ${ROOT_LIBRARY_DIR}/libMatrix.so ${ROOT_LIBRARY_DIR}/libMathCore.so
    ${ROOT_LIBRARY_DIR}/libTree.so ${ROOT_LIBRARY_DIR}/libTreePlayer.so
    ${ROOT_LIBRARY_DIR}/libRIO.so ${ROOT_LIBRARY_DIR}/libCore.so)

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
    ${ATHENA}/LArCalorimeter/LArCnv/LArSimEventTPCnv/src/*.cxx
    ${ATHENA}/TileCalorimeter/TileSvc/TileSimEventTPCnv/src/*.cxx
    ${ATHENA}/Generators/GeneratorObjectsTPCnv/src/*.cxx
    ${ATHENA}/Simulation/BeamEffects/src/*.cxx
    ${ATHENA}/Control/AthenaKernel/src/*.cxx
    ${ATHENA}/Simulation/Tools/AtlasCLHEP_RandomGenerators/src/*.cxx
    ${ATHENA}/Simulation/ISF/ISF_Core/ISF_Event/src/*.cxx
    ${ATHENA}/Simulation/ISF/ISF_Core/ISF_Services/src/*.cxx
    ${ATHENA}/Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/*.cxx
    ${ATHENA}/Simulation/ISF/ISF_Geant4/ISF_Geant4Event/src/*.cxx
    ${ATHENA}/Simulation/ISF/ISF_Geant4/ISF_Geant4Tools/src/*.cxx
    ${ATHENA}/Simulation/Barcode/BarcodeServices/src/*.cxx
    ${ATHENA}/Simulation/G4Sim/SimHelpers/src/*.cxx
    ${ATHENA}/Simulation/G4Sim/MCTruth/src/*.cxx
    ${ATHENA}/AtlasGeometryCommon/SubDetectorEnvelopes/src/*.cxx
    ${ATHENA}/Simulation/G4Extensions/ExtraParticles/src/*.cxx
    ${ATHENA}/Simulation/G4Extensions/G4ExtraProcesses/src/*.cxx
    ${ATHENA}/Simulation/G4Utilities/G4StepLimitation/src/*.cxx
    ${ATHENA}/Simulation/G4Utilities/G4UserActions/src/*.cxx
    ${ATHENA}/MagneticField/MagFieldElements/src/*.cxx
    ${ATHENA}/Simulation/G4Atlas/G4AtlasServices/src/*.cxx
    ${ATHENA}/Simulation/G4Atlas/G4AtlasTools/src/*.cxx
    ${ATHENA}/Simulation/G4Utilities/G4FastSimulation/src/*.cxx
    ${ATHENA}/LArCalorimeter/LArG4/LArG4FastSimulation/src/*.cxx
    ${ATHENA}/LArCalorimeter/LArG4/LArG4ShowerLib/src/*.cxx
    ${ATHENA}/LArCalorimeter/LArG4/LArG4ShowerLibSvc/src/*.cxx
    ${ATHENA}/DetectorDescription/AtlasDetDescr/src/*.cxx
    ${ATHENA}/Control/CxxUtils/Root/*.cxx
    ${ATHENA}/DetectorDescription/Identifier/src/*.cxx)
add_library(lorentzet_athena STATIC ${ATHENA_SOURCES}
    src/lorentzet/athena/EmecDataStore.cxx
    src/lorentzet/athena/InputTable.cxx
    src/lorentzet/athena/LArTables.cxx
    src/lorentzet/athena/TileLookupLoader.cxx)
# HEPMC3 is the switch with which the generator code of Athena uses HepMC3, as Athena 25.0.62 does.
# DSFMT_MEXP is the period of the dSFMT generator that Athena builds with (FinddSFMT.cmake).
target_compile_definitions(lorentzet_athena PUBLIC PORTABLE_LAR_SHAPE HEPMC3 DSFMT_MEXP=19937)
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
    ${ATHENA}/LArCalorimeter/LArCnv/LArSimEventTPCnv
    ${ATHENA}/TileCalorimeter/TileSvc/TileSimEventTPCnv
    ${ATHENA}/Generators/GeneratorObjectsTPCnv
    ${ATHENA}/Generators/GeneratorObjects
    ${ATHENA}/Generators/AtlasHepMC
    ${ATHENA}/Generators/TruthUtils
    ${ATHENA}/Simulation/BeamEffects/src
    ${ATHENA}/Simulation/Interfaces/HepMC_Interfaces
    ${ATHENA}/Simulation/Tools/AtlasCLHEP_RandomGenerators
    ${ATHENA}/Simulation/ISF/ISF_Core/ISF_Event
    ${ATHENA}/Simulation/ISF/ISF_Core/ISF_Interfaces
    ${ATHENA}/Simulation/ISF/ISF_Core/ISF_Services/src
    ${ATHENA}/Simulation/ISF/ISF_HepMC/ISF_HepMC_Interfaces
    ${ATHENA}/Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src
    ${ATHENA}/Simulation/ISF/ISF_Geant4/ISF_Geant4Event
    ${ATHENA}/Simulation/ISF/ISF_Geant4/ISF_Geant4Tools/src
    ${ATHENA}/Simulation/Barcode/BarcodeInterfaces
    ${ATHENA}/Simulation/Barcode/BarcodeServices/src
    ${ATHENA}/Simulation/G4Sim/SimHelpers
    ${ATHENA}/Simulation/G4Sim/MCTruth
    ${ATHENA}/AtlasGeometryCommon/SubDetectorEnvelopes
    ${ATHENA}/AtlasGeometryCommon/SubDetectorEnvelopes/src
    ${ATHENA}/DetectorDescription/AtlasDetDescr
    ${ATHENA}/Simulation/G4Extensions/ExtraParticles/src
    ${ATHENA}/Simulation/G4Extensions/G4ExtraProcesses/src
    ${ATHENA}/Simulation/G4Utilities/G4StepLimitation/src
    ${ATHENA}/Simulation/G4Utilities/G4UserActions/src
    ${ATHENA}/Simulation/G4Atlas/G4AtlasInterfaces
    ${ATHENA}/MagneticField/MagFieldElements
    ${ATHENA}/Simulation/G4Atlas/G4AtlasServices/src
    ${ATHENA}/Simulation/G4Atlas/G4AtlasTools
    ${ATHENA}/Simulation/G4Atlas/G4AtlasTools/src
    ${ATHENA}/Simulation/G4Utilities/G4FastSimulation/src
    ${ATHENA}/LArCalorimeter/LArG4/LArG4FastSimulation/src
    ${ATHENA}/LArCalorimeter/LArG4/LArG4ShowerLib
    ${ATHENA}/LArCalorimeter/LArG4/LArG4ShowerLibSvc
    ${ATHENA}/LArCalorimeter/LArG4/LArG4ShowerLibSvc/src
    ${ATHENA}/Control/AthenaKernel
    ${ATHENA}/DetectorDescription/Identifier)
target_link_libraries(lorentzet_athena PUBLIC
    ${Geant4_LIBRARIES}
    GeoModelCore::GeoModelKernel
    Eigen3::Eigen
    Boost::headers
    ${HEPMC3_LIBRARIES}
    ${ATHENA_EXTERNALS}/lib/libdSFMT-std.a
    ${ATHENA_EXTERNALS}/lib/libdSFMT-sse2.a
    ${HEPPDT_LIBRARY}
    ${HEPPID_LIBRARY}
    TBB::tbb
    lorentzet_root)
target_include_directories(lorentzet_athena SYSTEM PUBLIC
    ${Geant4_INCLUDE_DIRS}
    ${HEPMC3_INCLUDE_DIR}
    ${HEPPDT_INCLUDE_DIR}
    ${ATHENA_EXTERNALS}/include
    ${ATHENA_EXTERNALS}/include/Gaudi)

add_library(lorentzet_geometry STATIC
    src/lorentzet/geometry/AtlasGeometry.cxx
    src/lorentzet/geometry/AtlasRegions.cxx
    src/lorentzet/geometry/AtlasWorld.cxx
    src/lorentzet/geometry/FcalModules.cxx
    src/lorentzet/geometry/LArAlignment.cxx)
target_link_libraries(lorentzet_geometry PUBLIC
    lorentzet_athena
    GeoModelIO::GeoModelRead
    GeoModelIO::GeoModelDBManager)

add_executable(lorentzet-geometry src/apps/lorentzet_geometry.cxx)
target_link_libraries(lorentzet-geometry PRIVATE lorentzet_geometry)

add_library(lorentzet_simulation STATIC
    src/lorentzet/simulation/DetectorConstruction.cxx
    src/lorentzet/simulation/EventAction.cxx
    src/lorentzet/simulation/EventRandom.cxx
    src/lorentzet/simulation/FastSimulation.cxx
    src/lorentzet/simulation/LArHitsCollector.cxx
    src/lorentzet/simulation/MagneticField.cxx
    src/lorentzet/simulation/PrimaryGenerators.cxx
    src/lorentzet/simulation/ReferencePhysics.cxx
    src/lorentzet/simulation/SettingsReport.cxx
    src/lorentzet/simulation/SimulationTruth.cxx
    src/lorentzet/simulation/TileHitsCollector.cxx)
target_link_libraries(lorentzet_simulation PUBLIC lorentzet_athena lorentzet_geometry
    lorentzet_input lorentzet_io)

# The ROOT dictionary of the persistent classes of the hits file and of the generator events of the
# EVNT files, made by genreflex from the Athena headers, as Athena makes it (issues #7 and #8). With
# HEPMC3, GenEvent_p6 has the members of the HepMC3 attributes, as in the files of Athena 25.0.62.
# The library, its rootmap and the pcm file next to it let ROOT read the hits files with these
# classes.
set(HITS_DICT ${CMAKE_CURRENT_BINARY_DIR}/lorentzet_hits_dict.cxx)
# The classes that the dictionary describes; genreflex gives no dependency file.
file(GLOB HITS_CLASSES CONFIGURE_DEPENDS
    ${ATHENA}/LArCalorimeter/LArCnv/LArSimEventTPCnv/LArSimEventTPCnv/*.h
    ${ATHENA}/TileCalorimeter/TileSvc/TileSimEventTPCnv/TileSimEventTPCnv/*.h
    ${ATHENA}/Generators/GeneratorObjectsTPCnv/GeneratorObjectsTPCnv/*.h)
add_custom_command(OUTPUT ${HITS_DICT}
    COMMAND ${ROOT_BINARY_DIR}/genreflex
        ${CMAKE_CURRENT_SOURCE_DIR}/src/lorentzet/io/HitsDict.h
        --select=${CMAKE_CURRENT_SOURCE_DIR}/src/lorentzet/io/selection.xml
        --output ${HITS_DICT}
        --rootmap=liblorentzet_hits_dict.rootmap --rootmap-lib=liblorentzet_hits_dict.so
        -DHEPMC3
        -I${ATHENA}/LArCalorimeter/LArCnv/LArSimEventTPCnv
        -I${ATHENA}/TileCalorimeter/TileSvc/TileSimEventTPCnv
        -I${ATHENA}/Generators/GeneratorObjectsTPCnv
    DEPENDS src/lorentzet/io/HitsDict.h src/lorentzet/io/selection.xml ${HITS_CLASSES}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    VERBATIM)
add_library(lorentzet_hits_dict SHARED ${HITS_DICT})
target_include_directories(lorentzet_hits_dict PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/lorentzet/io
    ${ATHENA}/LArCalorimeter/LArCnv/LArSimEventTPCnv
    ${ATHENA}/TileCalorimeter/TileSvc/TileSimEventTPCnv
    ${ATHENA}/Generators/GeneratorObjectsTPCnv)
target_compile_definitions(lorentzet_hits_dict PRIVATE HEPMC3)
target_link_libraries(lorentzet_hits_dict PRIVATE lorentzet_root)

add_library(lorentzet_io STATIC src/lorentzet/io/HitsFile.cxx src/lorentzet/io/EvntFile.cxx)
target_link_libraries(lorentzet_io PUBLIC lorentzet_athena lorentzet_hits_dict)

add_library(lorentzet_input STATIC src/lorentzet/input/BeamEffects.cxx
    src/lorentzet/input/EvntInput.cxx)
target_link_libraries(lorentzet_input PUBLIC lorentzet_athena lorentzet_io)

add_executable(lorentzet-simulate src/apps/lorentzet_simulate.cxx)
target_link_libraries(lorentzet-simulate PRIVATE lorentzet_geometry lorentzet_simulation
    lorentzet_input lorentzet_io)

add_executable(lorentzet-read-hits src/apps/lorentzet_read_hits.cxx)
target_link_libraries(lorentzet-read-hits PRIVATE lorentzet_io)

add_executable(lorentzet-read-evnt src/apps/lorentzet_read_evnt.cxx)
target_link_libraries(lorentzet-read-evnt PRIVATE lorentzet_io lorentzet_input)

# The tests, described in tests/README.md. They run in the container of the build:
# scripts/run.sh ctest --test-dir build
enable_testing()
foreach(TEST inputs geometry settings lar tile hits_file evnt looper validate)
    add_test(NAME ${TEST} COMMAND tests/test_${TEST}.sh WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endforeach()
