#!/usr/bin/env bash
# Copies the Athena files that lorentzet uses into third_party/athena, from the
# public Athena repository at the release of the reference (issue #4), then
# applies the lorentzet patches in third_party/athena/patches. The list below
# is the record of which file comes from where; NOTICE points to it.
#
# Usage: scripts/import_athena.sh
# Needs curl and patch. Reads https://gitlab.cern.ch/atlas/athena anonymously.
set -euo pipefail

readonly release=25.0.62
readonly base="https://gitlab.cern.ch/atlas/athena/-/raw/release/${release}"

top=$(git rev-parse --show-toplevel)
target="${top}/third_party/athena"

files=(
    # Conversion of the GeoModel tree to Geant4, as the simulation does it.
    Simulation/G4Utilities/Geo2G4/src/ExtParameterisedVolumeBuilder.cxx
    Simulation/G4Utilities/Geo2G4/src/ExtParameterisedVolumeBuilder.h
    Simulation/G4Utilities/Geo2G4/src/G4ShiftedCone.cxx
    Simulation/G4Utilities/Geo2G4/src/G4ShiftedCone.h
    Simulation/G4Utilities/Geo2G4/src/G4ShiftedCone.icc
    Simulation/G4Utilities/Geo2G4/src/Geo2G4AssemblyFactory.cxx
    Simulation/G4Utilities/Geo2G4/src/Geo2G4AssemblyFactory.h
    Simulation/G4Utilities/Geo2G4/src/Geo2G4AssemblyTriplet.h
    Simulation/G4Utilities/Geo2G4/src/Geo2G4AssemblyVolume.cxx
    Simulation/G4Utilities/Geo2G4/src/Geo2G4AssemblyVolume.h
    Simulation/G4Utilities/Geo2G4/src/Geo2G4LVFactory.cxx
    Simulation/G4Utilities/Geo2G4/src/Geo2G4LVFactory.h
    Simulation/G4Utilities/Geo2G4/src/Geo2G4LogicalVolumeFactory.cxx
    Simulation/G4Utilities/Geo2G4/src/Geo2G4LogicalVolumeFactory.h
    Simulation/G4Utilities/Geo2G4/src/Geo2G4STParameterisation.cxx
    Simulation/G4Utilities/Geo2G4/src/Geo2G4STParameterisation.h
    Simulation/G4Utilities/Geo2G4/src/Geo2G4SolidFactory.cxx
    Simulation/G4Utilities/Geo2G4/src/Geo2G4SolidFactory.h
    Simulation/G4Utilities/Geo2G4/src/LArFanSection.cxx
    Simulation/G4Utilities/Geo2G4/src/LArFanSection.h
    Simulation/G4Utilities/Geo2G4/src/LArWheelSliceSolid.cxx
    Simulation/G4Utilities/Geo2G4/src/LArWheelSliceSolid.h
    Simulation/G4Utilities/Geo2G4/src/LArWheelSliceSolidDisToIn.cxx
    Simulation/G4Utilities/Geo2G4/src/LArWheelSliceSolidDisToOut.cxx
    Simulation/G4Utilities/Geo2G4/src/LArWheelSliceSolidInit.cxx
    Simulation/G4Utilities/Geo2G4/src/LArWheelSolid.cxx
    Simulation/G4Utilities/Geo2G4/src/LArWheelSolid.h
    Simulation/G4Utilities/Geo2G4/src/LArWheelSolidDisToIn.cxx
    Simulation/G4Utilities/Geo2G4/src/LArWheelSolidDisToOut.cxx
    Simulation/G4Utilities/Geo2G4/src/LArWheelSolidInit.cxx
    Simulation/G4Utilities/Geo2G4/src/LArWheelSolid_type.h
    Simulation/G4Utilities/Geo2G4/src/VolumeBuilder.h
    # Conversion of GeoModel materials and elements to Geant4.
    Simulation/G4Utilities/GeoMaterial2G4/GeoMaterial2G4/Geo2G4MatPropTableFactory.h
    Simulation/G4Utilities/GeoMaterial2G4/GeoMaterial2G4/Geo2G4MaterialFactory.h
    Simulation/G4Utilities/GeoMaterial2G4/src/Geo2G4ElementFactory.cxx
    Simulation/G4Utilities/GeoMaterial2G4/src/Geo2G4ElementFactory.h
    Simulation/G4Utilities/GeoMaterial2G4/src/Geo2G4MatPropTableFactory.cxx
    Simulation/G4Utilities/GeoMaterial2G4/src/Geo2G4MaterialFactory.cxx
    # The geometry of the EMEC wheels.
    DetectorDescription/GeoModel/GeoSpecialShapes/GeoSpecialShapes/EMECData.h
    DetectorDescription/GeoModel/GeoSpecialShapes/GeoSpecialShapes/LArWheelCalculator.h
    DetectorDescription/GeoModel/GeoSpecialShapes/GeoSpecialShapes/LArWheelCalculatorEnums.h
    DetectorDescription/GeoModel/GeoSpecialShapes/GeoSpecialShapes/vec_parametrized_sincos.h
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator.cxx
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculatorGeometry.cxx
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/DistanceCalculatorFactory.cxx
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/DistanceCalculatorFactory.h
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/DistanceCalculatorSaggingOff.cxx
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/DistanceCalculatorSaggingOff.h
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/DistanceCalculatorSaggingOn.cxx
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/DistanceCalculatorSaggingOn.h
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/FanCalculatorFactory.cxx
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/FanCalculatorFactory.h
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/IDistanceCalculator.h
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/IFanCalculator.h
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/ModuleFanCalculator.cxx
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/ModuleFanCalculator.h
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/WheelFanCalculator.h
    DetectorDescription/GeoModel/GeoSpecialShapes/src/LArWheelCalculator_Impl/sincos_poly.cxx
    DetectorDescription/GeoModel/GeoSpecialShapes/PortableMsgStream/PortableMsgStream.h
    # The Tile sensitive detector and its calculator, as the simulation uses them.
    TileCalorimeter/TileG4/TileGeoG4SD/TileGeoG4SD/TileGeoG4Lookup.hh
    TileCalorimeter/TileG4/TileGeoG4SD/TileGeoG4SD/TileGeoG4LookupBuilder.hh
    TileCalorimeter/TileG4/TileGeoG4SD/TileGeoG4SD/TileHitVectorBuilder.hh
    TileCalorimeter/TileG4/TileGeoG4SD/TileGeoG4SD/TileSDOptions.h
    TileCalorimeter/TileG4/TileGeoG4SD/src/TileGeoG4Lookup.cc
    TileCalorimeter/TileG4/TileGeoG4SD/src/TileGeoG4LookupBuilder.cc
    TileCalorimeter/TileG4/TileGeoG4SD/src/TileGeoG4SD.cc
    TileCalorimeter/TileG4/TileGeoG4SD/src/TileGeoG4SD.hh
    TileCalorimeter/TileG4/TileGeoG4SD/src/TileGeoG4SDCalc.cc
    TileCalorimeter/TileG4/TileGeoG4SD/src/TileGeoG4SDCalc.hh
    TileCalorimeter/TileG4/TileG4Interfaces/TileG4Interfaces/ITileCalculator.h
    # The Tile hits and the identifiers they carry.
    TileCalorimeter/TileSimEvent/TileSimEvent/TileHit.h
    TileCalorimeter/TileSimEvent/TileSimEvent/TileHitVector.h
    TileCalorimeter/TileSimEvent/TileSimEvent/TileSimHit.h
    TileCalorimeter/TileSimEvent/src/TileHit.cxx
    TileCalorimeter/TileSimEvent/src/TileSimHit.cxx
    DetectorDescription/Identifier/Identifier/HWIdentifier.h
    DetectorDescription/Identifier/Identifier/Identifier.h
    DetectorDescription/Identifier/Identifier/Identifier.icc
    DetectorDescription/Identifier/Identifier/Identifier32.h
    DetectorDescription/Identifier/src/Identifier.cxx
    DetectorDescription/Identifier/src/Identifier32.cxx
    # Helpers the files above include.
    DetectorDescription/GeoModel/GeoModelUtilities/GeoModelUtilities/GeoExtendedMaterial.h
    DetectorDescription/GeoModel/GeoModelUtilities/GeoModelUtilities/GeoMPVEntry.h
    DetectorDescription/GeoModel/GeoModelUtilities/GeoModelUtilities/GeoMaterialPropertiesTable.h
    DetectorDescription/GeoModel/GeoModelUtilities/GeoModelUtilities/GeoMaterialPropertyVector.h
    DetectorDescription/GeoModel/GeoModelUtilities/GeoModelUtilities/GeoOpticalPhysVol.h
    DetectorDescription/GeoModel/GeoModelUtilities/src/GeoExtendedMaterial.cxx
    DetectorDescription/GeoModel/GeoModelUtilities/src/GeoMPVEntry.cxx
    DetectorDescription/GeoModel/GeoModelUtilities/src/GeoMaterialPropertiesTable.cxx
    DetectorDescription/GeoModel/GeoModelUtilities/src/GeoMaterialPropertyVector.cxx
    DetectorDescription/GeoModel/GeoModelUtilities/src/GeoOpticalPhysVol.cxx
    DetectorDescription/GeoPrimitives/GeoPrimitives/CLHEPtoEigenConverter.h
    DetectorDescription/GeoPrimitives/GeoPrimitives/GeoPrimitives.h
    Event/EventPrimitives/EventPrimitives/AmgMatrixBasePlugin.h
    Event/EventPrimitives/EventPrimitives/AmgTransformPlugin.h
    Event/EventPrimitives/EventPrimitives/EventPrimitives.h
    Control/CxxUtils/CxxUtils/checker_macros.h
    Control/CxxUtils/CxxUtils/features.h
    Control/CxxUtils/CxxUtils/inline_hints.h
    Control/CxxUtils/CxxUtils/restrict.h
    Control/CxxUtils/CxxUtils/sincos.h
    Control/CxxUtils/CxxUtils/vec.h
    Control/CxxUtils/CxxUtils/vec_fb.h
)

for file in "${files[@]}"; do
    mkdir -p "${target}/$(dirname "${file}")"
    curl --silent --fail --show-error --output "${target}/${file}" "${base}/${file}"
done
echo "Copied ${#files[@]} files of Athena ${release}."

for patch_file in "${target}"/patches/*.patch; do
    [[ -e "${patch_file}" ]] || continue
    patch --silent --strip=1 --directory="${target}" <"${patch_file}"
    echo "Applied $(basename "${patch_file}")"
done
