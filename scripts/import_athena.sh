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

top=$(cd "${BASH_SOURCE[0]%/*}/.." && pwd -P)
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
    # The LAr sensitive detectors and calculators, as the simulation uses them.
    LArCalorimeter/LArG4/LArG4Code/LArG4Code/EnergySpot.h
    LArCalorimeter/LArG4/LArG4Code/LArG4Code/ILArCalculatorSvc.h
    LArCalorimeter/LArG4/LArG4Code/LArG4Code/ILArCalibCalculatorSvc.h
    LArCalorimeter/LArG4/LArG4Code/LArG4Code/LArCalculatorSvcImp.h
    LArCalorimeter/LArG4/LArG4Code/LArG4Code/LArG4BirksLaw.h
    LArCalorimeter/LArG4/LArG4Code/LArG4Code/LArG4EnumDefs.h
    LArCalorimeter/LArG4/LArG4Code/LArG4Code/LArG4Identifier.h
    LArCalorimeter/LArG4/LArG4Code/LArG4Code/LArG4SimpleSD.h
    LArCalorimeter/LArG4/LArG4Code/LArG4Code/LArHitContainerBuilder.h
    LArCalorimeter/LArG4/LArG4Code/LArG4Code/LArVG4DetectorParameters.h
    LArCalorimeter/LArG4/LArG4Code/LArG4Code/VolumeUtils.h
    LArCalorimeter/LArG4/LArG4Code/src/LArG4BirksLaw.cc
    LArCalorimeter/LArG4/LArG4Code/src/LArG4Identifier.cc
    LArCalorimeter/LArG4/LArG4Code/src/LArG4SimpleSD.cc
    LArCalorimeter/LArG4/LArG4Code/src/LArHitContainerBuilder.cc
    LArCalorimeter/LArG4/LArG4Code/src/VolumeUtils.cc
    LArCalorimeter/LArG4/LArG4Barrel/src/AccMap.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/AccMap.h
    LArCalorimeter/LArG4/LArG4Barrel/src/CurrMap.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/CurrMap.h
    LArCalorimeter/LArG4/LArG4Barrel/src/ILArBarrelGeometry.h
    LArCalorimeter/LArG4/LArG4Barrel/src/ILArBarrelPresamplerGeometry.h
    LArCalorimeter/LArG4/LArG4Barrel/src/LArBarrelCalculator.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/LArBarrelCalculator.h
    LArCalorimeter/LArG4/LArG4Barrel/src/LArBarrelGeometry.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/LArBarrelGeometry.h
    LArCalorimeter/LArG4/LArG4Barrel/src/LArBarrelPresamplerCalculator.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/LArBarrelPresamplerCalculator.h
    LArCalorimeter/LArG4/LArG4Barrel/src/LArBarrelPresamplerGeometry.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/LArBarrelPresamplerGeometry.h
    LArCalorimeter/LArG4/LArG4Barrel/src/LArBarrelSampling.h
    LArCalorimeter/LArG4/LArG4Barrel/src/LArCoudeAbsorbers.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/LArCoudeAbsorbers.h
    LArCalorimeter/LArG4/LArG4Barrel/src/LArCoudeElectrodes.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/LArCoudeElectrodes.h
    LArCalorimeter/LArG4/LArG4Barrel/src/LArCoudes.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/LArCoudes.h
    LArCalorimeter/LArG4/LArG4Barrel/src/LArStraightAbsorbers.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/LArStraightAbsorbers.h
    LArCalorimeter/LArG4/LArG4Barrel/src/LArStraightElectrodes.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/LArStraightElectrodes.h
    LArCalorimeter/LArG4/LArG4Barrel/src/MapEta.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/MapEta.h
    LArCalorimeter/LArG4/LArG4Barrel/src/PhysicalVolumeAccessor.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/PhysicalVolumeAccessor.h
    LArCalorimeter/LArG4/LArG4Barrel/src/PresParameterDef.h
    LArCalorimeter/LArG4/LArG4Barrel/src/PsMap.cxx
    LArCalorimeter/LArG4/LArG4Barrel/src/PsMap.h
    LArCalorimeter/LArG4/LArG4EC/LArG4EC/IECPresamplerGeometry.h
    LArCalorimeter/LArG4/LArG4EC/LArG4EC/PresamplerGeometry.h
    LArCalorimeter/LArG4/LArG4EC/src/BarretteEnergyCalculator.cc
    LArCalorimeter/LArG4/LArG4EC/src/EnergyCalculator.cc
    LArCalorimeter/LArG4/LArG4EC/src/EnergyCalculator.h
    LArCalorimeter/LArG4/LArG4EC/src/GapAdjustments.cc
    LArCalorimeter/LArG4/LArG4EC/src/GetCurrent1.cc
    LArCalorimeter/LArG4/LArG4EC/src/HVHelper.cc
    LArCalorimeter/LArG4/LArG4EC/src/HVHelper.h
    LArCalorimeter/LArG4/LArG4EC/src/LArEMECChargeCollection.cc
    LArCalorimeter/LArG4/LArG4EC/src/LArEndcapPresamplerCalculator.cc
    LArCalorimeter/LArG4/LArG4EC/src/LArEndcapPresamplerCalculator.h
    LArCalorimeter/LArG4/LArG4EC/src/PresamplerGeometry.cc
    LArCalorimeter/LArG4/LArG4HEC/LArG4HEC/IHECGeometry.h
    LArCalorimeter/LArG4/LArG4HEC/src/HECGeometry.cc
    LArCalorimeter/LArG4/LArG4HEC/src/HECGeometry.h
    LArCalorimeter/LArG4/LArG4HEC/src/LArHECWheelCalculator.cc
    LArCalorimeter/LArG4/LArG4HEC/src/LArHECWheelCalculator.h
    LArCalorimeter/LArG4/LArG4FCAL/src/LArFCALCalculatorBase.cc
    LArCalorimeter/LArG4/LArG4FCAL/src/LArFCALCalculatorBase.h
    LArCalorimeter/LArGeoModel/LArReadoutGeometry/LArReadoutGeometry/FCAL_ChannelMap.h
    LArCalorimeter/LArGeoModel/LArReadoutGeometry/src/FCAL_ChannelMap.cxx
    # The LAr hits.
    LArCalorimeter/LArSimEvent/LArSimEvent/LArHit.h
    LArCalorimeter/LArSimEvent/LArSimEvent/LArHitContainer.h
    LArCalorimeter/LArSimEvent/src/LArHitContainer.cxx
    # The persistent classes of the hits files and the converters that fill them.
    LArCalorimeter/LArCnv/LArSimEventTPCnv/LArSimEventTPCnv/LArHitContainer_p2.h
    LArCalorimeter/LArCnv/LArSimEventTPCnv/LArSimEventTPCnv/LArHitContainerCnv_p2.h
    LArCalorimeter/LArCnv/LArSimEventTPCnv/src/LArHitContainerCnv_p2.cxx
    TileCalorimeter/TileSvc/TileSimEventTPCnv/TileSimEventTPCnv/TileHit_p1.h
    TileCalorimeter/TileSvc/TileSimEventTPCnv/TileSimEventTPCnv/TileHitVector_p1.h
    TileCalorimeter/TileSvc/TileSimEventTPCnv/TileSimEventTPCnv/TileHitCnv_p1.h
    TileCalorimeter/TileSvc/TileSimEventTPCnv/TileSimEventTPCnv/TileHitVectorCnv_p1.h
    TileCalorimeter/TileSvc/TileSimEventTPCnv/src/TileHitCnv_p1.cxx
    TileCalorimeter/TileSvc/TileSimEventTPCnv/src/TileHitVectorCnv_p1.cxx
    Control/CxxUtils/CxxUtils/Compressor.h
    Control/CxxUtils/Root/Compressor.cxx
    DetectorDescription/Identifier/Identifier/IdentifierHash.h
    DetectorDescription/Identifier/Identifier/IdentifierHash.icc
    # The generator events of the EVNT files and of the truth record: their persistent classes, the
    # converter that fills them, and the HepMC3 wrappers of ATLAS that the converter uses.
    Generators/GeneratorObjectsTPCnv/GeneratorObjectsTPCnv/McEventCollection_p6.h
    Generators/GeneratorObjectsTPCnv/GeneratorObjectsTPCnv/GenEvent_p6.h
    Generators/GeneratorObjectsTPCnv/GeneratorObjectsTPCnv/GenVertex_p6.h
    Generators/GeneratorObjectsTPCnv/GeneratorObjectsTPCnv/GenParticle_p6.h
    Generators/GeneratorObjectsTPCnv/GeneratorObjectsTPCnv/McEventCollectionCnv_p6.h
    Generators/GeneratorObjectsTPCnv/src/McEventCollectionCnv_p6.cxx
    # The persistent classes and converter of the EVNT files of AthGeneration 21.6, which hold
    # HepMC2 events; Athena 25.0.62 reads them with this converter.
    Generators/GeneratorObjectsTPCnv/GeneratorObjectsTPCnv/McEventCollection_p5.h
    Generators/GeneratorObjectsTPCnv/GeneratorObjectsTPCnv/GenEvent_p5.h
    Generators/GeneratorObjectsTPCnv/GeneratorObjectsTPCnv/GenVertex_p5.h
    Generators/GeneratorObjectsTPCnv/GeneratorObjectsTPCnv/GenParticle_p5.h
    Generators/GeneratorObjectsTPCnv/GeneratorObjectsTPCnv/McEventCollectionCnv_p5.h
    Generators/GeneratorObjectsTPCnv/src/McEventCollectionCnv_p5.cxx
    Generators/GeneratorObjectsTPCnv/src/McEventCollectionCnv_utils.h
    Generators/GeneratorObjectsTPCnv/src/HepMC3AccessStrings.h
    Generators/GeneratorObjectsTPCnv/src/HepMcDataPool.h
    Generators/GeneratorObjects/GeneratorObjects/McEventCollection.h
    Generators/AtlasHepMC/AtlasHepMC/Barcode.h
    Generators/AtlasHepMC/AtlasHepMC/Flow.h
    Generators/AtlasHepMC/AtlasHepMC/GenCrossSection.h
    Generators/AtlasHepMC/AtlasHepMC/GenEvent.h
    Generators/AtlasHepMC/AtlasHepMC/GenEvent_fwd.h
    Generators/AtlasHepMC/AtlasHepMC/GenParticle.h
    Generators/AtlasHepMC/AtlasHepMC/GenParticle_fwd.h
    Generators/AtlasHepMC/AtlasHepMC/GenRanges.h
    Generators/AtlasHepMC/AtlasHepMC/GenVertex.h
    Generators/AtlasHepMC/AtlasHepMC/GenVertex_fwd.h
    Generators/AtlasHepMC/AtlasHepMC/HeavyIon.h
    Generators/AtlasHepMC/AtlasHepMC/IteratorRange.h
    Generators/AtlasHepMC/AtlasHepMC/PdfInfo.h
    Generators/AtlasHepMC/AtlasHepMC/Polarization.h
    Generators/AtlasHepMC/AtlasHepMC/Relatives.h
    Generators/AtlasHepMC/AtlasHepMC/SimpleVector.h
    Generators/AtlasHepMC/AtlasHepMC/WeightContainer.h
    Generators/TruthUtils/TruthUtils/MagicNumbers.h
    # The beam effects applied to the generator events before the simulation: the validity check and
    # the vertex shift by the beam spot, with the random numbers that Athena seeds for them.
    Simulation/BeamEffects/src/GenEventValidityChecker.cxx
    Simulation/BeamEffects/src/GenEventValidityChecker.h
    Simulation/BeamEffects/src/GenEventVertexPositioner.cxx
    Simulation/BeamEffects/src/GenEventVertexPositioner.h
    Simulation/BeamEffects/src/VertexBeamCondPositioner.cxx
    Simulation/BeamEffects/src/VertexBeamCondPositioner.h
    Simulation/Interfaces/HepMC_Interfaces/HepMC_Interfaces/IGenEventManipulator.h
    Simulation/Interfaces/HepMC_Interfaces/HepMC_Interfaces/ILorentzVectorGenerator.h
    Control/AthenaKernel/AthenaKernel/RNGWrapper.h
    Control/AthenaKernel/src/RNGWrapper.cxx
    Control/AthenaKernel/src/crc_combine.h
    Control/CxxUtils/CxxUtils/crc64.h
    Control/CxxUtils/Root/crc64.cxx
    Control/CxxUtils/CxxUtils/MurmurHash2.h
    Control/CxxUtils/Root/MurmurHash2.cxx
    Control/CxxUtils/CxxUtils/AthUnlikelyMacros.h
    Simulation/Tools/AtlasCLHEP_RandomGenerators/AtlasCLHEP_RandomGenerators/dSFMTEngine.h
    Simulation/Tools/AtlasCLHEP_RandomGenerators/src/dSFMTEngine.cxx
    # The conversion of the generator events into the primary particles of Geant4, as the ISF input
    # converter of the reference does it: the filters of the generator particles, the patch of the
    # quasi-stable particles, the preselection of the truth record and the envelopes of the regions.
    AtlasGeometryCommon/SubDetectorEnvelopes/SubDetectorEnvelopes/IEnvelopeDefSvc.h
    AtlasGeometryCommon/SubDetectorEnvelopes/SubDetectorEnvelopes/RZPair.h
    AtlasGeometryCommon/SubDetectorEnvelopes/src/DetDescrDBEnvelopeSvc.cxx
    AtlasGeometryCommon/SubDetectorEnvelopes/src/DetDescrDBEnvelopeSvc.h
    DetectorDescription/AtlasDetDescr/AtlasDetDescr/AtlasRegion.h
    DetectorDescription/AtlasDetDescr/AtlasDetDescr/AtlasRegionHelper.h
    DetectorDescription/AtlasDetDescr/src/AtlasRegionHelper.cxx
    Generators/TruthUtils/TruthUtils/AtlasPID.h
    Generators/TruthUtils/TruthUtils/HepMCHelpers.h
    Simulation/BeamEffects/src/ZeroLifetimePositioner.cxx
    Simulation/BeamEffects/src/ZeroLifetimePositioner.h
    Simulation/G4Sim/MCTruth/MCTruth/PrimaryParticleInformation.h
    Simulation/G4Sim/MCTruth/src/PrimaryParticleInformation.cxx
    Simulation/ISF/ISF_Core/ISF_Event/ISF_Event/ISFParticle.h
    Simulation/ISF/ISF_Core/ISF_Event/ISF_Event/ISFParticle.icc
    Simulation/ISF/ISF_Core/ISF_Event/ISF_Event/ISFParticleContainer.h
    Simulation/ISF/ISF_Core/ISF_Event/ISF_Event/ParticleOrder.h
    Simulation/ISF/ISF_Core/ISF_Event/ISF_Event/ParticleUserInformation.h
    Simulation/ISF/ISF_Core/ISF_Event/ISF_Event/SimSvcID.h
    Simulation/ISF/ISF_Core/ISF_Event/ISF_Event/TruthBinding.h
    Simulation/ISF/ISF_Core/ISF_Event/ISF_Event/TruthBinding.icc
    Simulation/ISF/ISF_Core/ISF_Event/src/ISFParticle.cxx
    Simulation/ISF/ISF_Core/ISF_Event/src/ParticleUserInformation.cxx
    Simulation/ISF/ISF_Core/ISF_Interfaces/ISF_Interfaces/IGenEventFilter.h
    Simulation/ISF/ISF_Core/ISF_Interfaces/ISF_Interfaces/IGeoIDSvc.h
    Simulation/ISF/ISF_Core/ISF_Interfaces/ISF_Interfaces/IInputConverter.h
    Simulation/ISF/ISF_Core/ISF_Services/src/GeoIDSvc.cxx
    Simulation/ISF/ISF_Core/ISF_Services/src/GeoIDSvc.h
    Simulation/ISF/ISF_Core/ISF_Services/src/ISFEnvelopeDefSvc.cxx
    Simulation/ISF/ISF_Core/ISF_Services/src/ISFEnvelopeDefSvc.h
    Simulation/ISF/ISF_Core/ISF_Services/src/InputConverter.cxx
    Simulation/ISF/ISF_Core/ISF_Services/src/InputConverter.h
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Interfaces/ISF_HepMC_Interfaces/IGenParticleFilter.h
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenParticleGenericFilter.cxx
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenParticleGenericFilter.h
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenParticleInteractingFilter.cxx
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenParticleInteractingFilter.h
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenParticlePositionFilter.cxx
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenParticlePositionFilter.h
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenParticleSimAcceptList.cxx
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenParticleSimAcceptList.h
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenParticleSimQuasiStableFilter.cxx
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenParticleSimQuasiStableFilter.h
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/TruthPreselectionTool.cxx
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/TruthPreselectionTool.h
    Simulation/Interfaces/HepMC_Interfaces/HepMC_Interfaces/IZeroLifetimePatcher.h
    # The stacking action of the reference: the neutrino kill and the Russian roulette of the
    # low-energy neutrons and photons.
    Simulation/G4Utilities/G4UserActions/src/AthenaStackingAction.cxx
    Simulation/G4Utilities/G4UserActions/src/AthenaStackingAction.h
    # The action that gives the secondaries of a photon the process that made them.
    Simulation/G4Utilities/G4UserActions/src/FixG4CreatorProcess.cxx
    Simulation/G4Utilities/G4UserActions/src/FixG4CreatorProcess.h
    # The looper killer of the reference, the last of its default user actions.
    Simulation/G4Utilities/G4UserActions/src/LooperKiller.cxx
    Simulation/G4Utilities/G4UserActions/src/LooperKiller.h
    # The physics options of the reference: the electromagnetic processes of the extra particles and
    # the step limitation.
    Simulation/G4Extensions/G4ExtraProcesses/src/G4EMProcessesPhysicsTool.cxx
    Simulation/G4Extensions/G4ExtraProcesses/src/G4EMProcessesPhysicsTool.h
    Simulation/G4Utilities/G4StepLimitation/src/G4StepLimitationTool.cxx
    Simulation/G4Utilities/G4StepLimitation/src/G4StepLimitationTool.h
    # The magnetic field of the reference: the field map and its cache, the service that reads the
    # map, and the field managers with their stepper.
    MagneticField/MagFieldElements/MagFieldElements/AtlasFieldCache.h
    MagneticField/MagFieldElements/MagFieldElements/AtlasFieldCache.icc
    MagneticField/MagFieldElements/MagFieldElements/AtlasFieldMap.h
    MagneticField/MagFieldElements/MagFieldElements/AtlasFieldMap.icc
    MagneticField/MagFieldElements/MagFieldElements/BFieldCache.h
    MagneticField/MagFieldElements/MagFieldElements/BFieldCache.icc
    MagneticField/MagFieldElements/MagFieldElements/BFieldCacheZR.h
    MagneticField/MagFieldElements/MagFieldElements/BFieldCacheZR.icc
    MagneticField/MagFieldElements/MagFieldElements/BFieldCond.h
    MagneticField/MagFieldElements/MagFieldElements/BFieldMesh.h
    MagneticField/MagFieldElements/MagFieldElements/BFieldMesh.icc
    MagneticField/MagFieldElements/MagFieldElements/BFieldMeshZR.h
    MagneticField/MagFieldElements/MagFieldElements/BFieldMeshZR.icc
    MagneticField/MagFieldElements/MagFieldElements/BFieldVector.h
    MagneticField/MagFieldElements/MagFieldElements/BFieldVectorZR.h
    MagneticField/MagFieldElements/MagFieldElements/BFieldZone.h
    MagneticField/MagFieldElements/MagFieldElements/BFieldZone.icc
    MagneticField/MagFieldElements/src/AtlasFieldCache.cxx
    MagneticField/MagFieldElements/src/AtlasFieldMap.cxx
    MagneticField/MagFieldElements/src/BFieldCache.cxx
    MagneticField/MagFieldElements/src/BFieldCacheZR.cxx
    MagneticField/MagFieldElements/src/BFieldCond.cxx
    MagneticField/MagFieldElements/src/BFieldMeshZR.cxx
    Simulation/G4Atlas/G4AtlasServices/src/G4MagFieldSvcBase.cxx
    Simulation/G4Atlas/G4AtlasServices/src/G4MagFieldSvcBase.h
    Simulation/G4Atlas/G4AtlasServices/src/StandardFieldSvc.cxx
    Simulation/G4Atlas/G4AtlasServices/src/StandardFieldSvc.h
    Simulation/G4Atlas/G4AtlasTools/G4AtlasTools/DetectorFieldManagerTool.h
    Simulation/G4Atlas/G4AtlasTools/G4AtlasTools/G4FieldManagerToolBase.h
    Simulation/G4Atlas/G4AtlasTools/G4AtlasTools/GlobalFieldManagerTool.h
    Simulation/G4Atlas/G4AtlasTools/src/DetectorFieldManagerTool.cxx
    Simulation/G4Atlas/G4AtlasTools/src/G4FieldManagerHelper.h
    Simulation/G4Atlas/G4AtlasTools/src/G4FieldManagerToolBase.cxx
    Simulation/G4Atlas/G4AtlasTools/src/GlobalFieldManagerTool.cxx
    Simulation/G4Atlas/G4AtlasTools/src/SwitchingFieldManager.cxx
    Simulation/G4Atlas/G4AtlasTools/src/SwitchingFieldManager.h
    Simulation/G4Atlas/G4AtlasTools/src/TightMuonElseNoFieldManager.cxx
    Simulation/G4Atlas/G4AtlasTools/src/TightMuonElseNoFieldManager.h
    Simulation/G4Atlas/G4AtlasTools/src/TightMuonSteppingFieldManager.cxx
    Simulation/G4Atlas/G4AtlasTools/src/TightMuonSteppingFieldManager.h
    Simulation/G4Atlas/G4AtlasInterfaces/G4AtlasInterfaces/IEquationOfMotionTool.h
    Simulation/G4Atlas/G4AtlasInterfaces/G4AtlasInterfaces/IFieldManagerTool.h
    Simulation/G4Atlas/G4AtlasInterfaces/G4AtlasInterfaces/IG4FieldSvc.h
    Simulation/G4Atlas/G4AtlasInterfaces/G4AtlasInterfaces/IMagFieldSvc.h
    # The PDG particles that Geant4 does not know, added for the quasi-stable particles.
    Simulation/G4Atlas/G4AtlasInterfaces/G4AtlasInterfaces/IPhysicsConstructor.h
    Simulation/G4Atlas/G4AtlasInterfaces/G4AtlasInterfaces/IPhysicsOptionTool.h
    Simulation/G4Extensions/ExtraParticles/src/CustomParticle.cxx
    Simulation/G4Extensions/ExtraParticles/src/CustomParticle.hh
    Simulation/G4Extensions/ExtraParticles/src/ExtraParticlesPhysicsTool.cxx
    Simulation/G4Extensions/ExtraParticles/src/ExtraParticlesPhysicsTool.h
    # The fast simulation of the reference: the frozen showers of the FCal, the shower library
    # service and its libraries, the shower kill of DeadMaterial and the particle kill of
    # BeampipeFwdCut, with the physics constructor that adds the fast simulation process.
    Simulation/G4Atlas/G4AtlasInterfaces/G4AtlasInterfaces/IFastSimulation.h
    Simulation/G4Atlas/G4AtlasTools/G4AtlasTools/FastSimulationBase.h
    Simulation/G4Atlas/G4AtlasTools/src/FastSimulationBase.cxx
    Simulation/G4Atlas/G4AtlasTools/src/FastSimulationConstructorTool.cxx
    Simulation/G4Atlas/G4AtlasTools/src/FastSimulationConstructorTool.h
    Simulation/G4Utilities/G4FastSimulation/src/DeadMaterialShower.cxx
    Simulation/G4Utilities/G4FastSimulation/src/DeadMaterialShower.h
    Simulation/G4Utilities/G4FastSimulation/src/DeadMaterialShowerTool.cxx
    Simulation/G4Utilities/G4FastSimulation/src/DeadMaterialShowerTool.h
    Simulation/G4Utilities/G4FastSimulation/src/SimpleFastKiller.cxx
    Simulation/G4Utilities/G4FastSimulation/src/SimpleFastKiller.h
    Simulation/G4Utilities/G4FastSimulation/src/SimpleFastKillerTool.cxx
    Simulation/G4Utilities/G4FastSimulation/src/SimpleFastKillerTool.h
    LArCalorimeter/LArG4/LArG4FastSimulation/src/FCALFastSimDedicatedSD.cxx
    LArCalorimeter/LArG4/LArG4FastSimulation/src/FCALFastSimDedicatedSD.h
    LArCalorimeter/LArG4/LArG4FastSimulation/src/FastShowerConfigStruct.h
    LArCalorimeter/LArG4/LArG4FastSimulation/src/IFastSimDedicatedSD.h
    LArCalorimeter/LArG4/LArG4FastSimulation/src/LArFastShower.cxx
    LArCalorimeter/LArG4/LArG4FastSimulation/src/LArFastShower.h
    LArCalorimeter/LArG4/LArG4FastSimulation/src/LArFastShowerTool.cxx
    LArCalorimeter/LArG4/LArG4FastSimulation/src/LArFastShowerTool.h
    LArCalorimeter/LArG4/LArG4ShowerLib/LArG4ShowerLib/EtaEnergyShowerLib.h
    LArCalorimeter/LArG4/LArG4ShowerLib/LArG4ShowerLib/FCALDistEnergyShowerLib.h
    LArCalorimeter/LArG4/LArG4ShowerLib/LArG4ShowerLib/FCALDistEtaEnergyShowerLib.h
    LArCalorimeter/LArG4/LArG4ShowerLib/LArG4ShowerLib/IShowerLib.h
    LArCalorimeter/LArG4/LArG4ShowerLib/LArG4ShowerLib/Shower.h
    LArCalorimeter/LArG4/LArG4ShowerLib/LArG4ShowerLib/ShowerEnergySpot.h
    LArCalorimeter/LArG4/LArG4ShowerLib/LArG4ShowerLib/ShowerLibList.h
    LArCalorimeter/LArG4/LArG4ShowerLib/LArG4ShowerLib/ShowerLibStatistics.h
    LArCalorimeter/LArG4/LArG4ShowerLib/LArG4ShowerLib/TestShowerLib.h
    LArCalorimeter/LArG4/LArG4ShowerLib/src/EtaEnergyShowerLib.cxx
    LArCalorimeter/LArG4/LArG4ShowerLib/src/FCALDistEnergyShowerLib.cxx
    LArCalorimeter/LArG4/LArG4ShowerLib/src/FCALDistEtaEnergyShowerLib.cxx
    LArCalorimeter/LArG4/LArG4ShowerLib/src/IShowerLib.cxx
    LArCalorimeter/LArG4/LArG4ShowerLib/src/ShowerLibList.cxx
    LArCalorimeter/LArG4/LArG4ShowerLib/src/ShowerLibStatistics.cxx
    LArCalorimeter/LArG4/LArG4ShowerLib/src/TestShowerLib.cxx
    LArCalorimeter/LArG4/LArG4ShowerLibSvc/LArG4ShowerLibSvc/ILArG4ShowerLibSvc.h
    LArCalorimeter/LArG4/LArG4ShowerLibSvc/src/LArG4ShowerLibSvc.cxx
    LArCalorimeter/LArG4/LArG4ShowerLibSvc/src/LArG4ShowerLibSvc.h
    Generators/AtlasHepMC/AtlasHepMC/IO_GenEvent.h
    # The simulation truth of the reference, as the ISF kernel records it with the MC15aPlus truth
    # strategy: the track processor and truth user actions of the full Geant4 simulator, the
    # trajectory that hands each interaction to the truth service, the truth incident of a Geant4
    # step, the truth service with its generic strategies and the legacy barcode service, the track
    # information of MCTruth, and the user actions of G4AtlasServices that call them in order.
    Simulation/ISF/ISF_Geant4/ISF_Geant4Tools/src/TrackProcessorUserActionBase.cxx
    Simulation/ISF/ISF_Geant4/ISF_Geant4Tools/src/TrackProcessorUserActionBase.h
    Simulation/ISF/ISF_Geant4/ISF_Geant4Tools/src/TrackProcessorUserActionFullG4.cxx
    Simulation/ISF/ISF_Geant4/ISF_Geant4Tools/src/TrackProcessorUserActionFullG4.h
    Simulation/ISF/ISF_Geant4/ISF_Geant4Tools/src/MCTruthUserAction.cxx
    Simulation/ISF/ISF_Geant4/ISF_Geant4Tools/src/MCTruthUserAction.h
    Simulation/ISF/ISF_Geant4/ISF_Geant4Tools/src/ISFTrajectory.cxx
    Simulation/ISF/ISF_Geant4/ISF_Geant4Tools/src/ISFTrajectory.h
    Simulation/ISF/ISF_Geant4/ISF_Geant4Event/ISF_Geant4Event/Geant4TruthIncident.h
    Simulation/ISF/ISF_Geant4/ISF_Geant4Event/ISF_Geant4Event/ISFG4GeoHelper.h
    Simulation/ISF/ISF_Geant4/ISF_Geant4Event/ISF_Geant4Event/ISFG4Helper.h
    Simulation/ISF/ISF_Geant4/ISF_Geant4Event/src/Geant4TruthIncident.cxx
    Simulation/ISF/ISF_Geant4/ISF_Geant4Event/src/ISFG4GeoHelper.cxx
    Simulation/ISF/ISF_Geant4/ISF_Geant4Event/src/ISFG4Helper.cxx
    Simulation/ISF/ISF_Core/ISF_Event/ISF_Event/EntryLayer.h
    Simulation/ISF/ISF_Core/ISF_Event/ISF_Event/ITruthIncident.h
    Simulation/ISF/ISF_Core/ISF_Interfaces/ISF_Interfaces/ITruthSvc.h
    Simulation/ISF/ISF_Core/ISF_Services/src/TruthSvc.cxx
    Simulation/ISF/ISF_Core/ISF_Services/src/TruthSvc.h
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Interfaces/ISF_HepMC_Interfaces/ITruthStrategy.h
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenericTruthStrategy.cxx
    Simulation/ISF/ISF_HepMC/ISF_HepMC_Tools/src/GenericTruthStrategy.h
    Simulation/Barcode/BarcodeInterfaces/BarcodeInterfaces/IBarcodeSvc.h
    Simulation/Barcode/BarcodeServices/src/LegacyBarcodeSvc.cxx
    Simulation/Barcode/BarcodeServices/src/LegacyBarcodeSvc.h
    Simulation/G4Sim/MCTruth/MCTruth/TrackBarcodeInfo.h
    Simulation/G4Sim/MCTruth/MCTruth/TrackHelper.h
    Simulation/G4Sim/MCTruth/MCTruth/TrackInformation.h
    Simulation/G4Sim/MCTruth/MCTruth/VTrackInformation.h
    Simulation/G4Sim/MCTruth/src/TrackBarcodeInfo.cxx
    Simulation/G4Sim/MCTruth/src/TrackHelper.cxx
    Simulation/G4Sim/MCTruth/src/TrackInformation.cxx
    Simulation/G4Sim/MCTruth/src/VTrackInformation.cxx
    Simulation/G4Sim/SimHelpers/SimHelpers/StepHelper.h
    Simulation/G4Sim/SimHelpers/src/StepHelper.cxx
    Simulation/G4Atlas/G4AtlasServices/src/G4AtlasEventAction.cxx
    Simulation/G4Atlas/G4AtlasServices/src/G4AtlasEventAction.h
    Simulation/G4Atlas/G4AtlasServices/src/G4AtlasSteppingAction.cxx
    Simulation/G4Atlas/G4AtlasServices/src/G4AtlasSteppingAction.h
    Simulation/G4Atlas/G4AtlasServices/src/G4AtlasTrackingAction.cxx
    Simulation/G4Atlas/G4AtlasServices/src/G4AtlasTrackingAction.h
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
    Control/CxxUtils/CxxUtils/fpcompare.h
    Control/CxxUtils/CxxUtils/inline_hints.h
    Control/CxxUtils/CxxUtils/restrict.h
    Control/CxxUtils/CxxUtils/sincos.h
    Control/CxxUtils/CxxUtils/trapping_fp.h
    Control/AthenaKernel/AthenaKernel/Units.h
    Control/CxxUtils/CxxUtils/vec.h
    Control/CxxUtils/CxxUtils/vec_fb.h
)

# What is not in the list goes: the directory holds these files and the patches, nothing else.
find "${target}" -mindepth 1 -maxdepth 1 ! -name patches -exec rm -rf {} +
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
