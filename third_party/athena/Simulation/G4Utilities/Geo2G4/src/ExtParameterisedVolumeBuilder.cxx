/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "ExtParameterisedVolumeBuilder.h"
#include "Geo2G4AssemblyVolume.h"
#include "Geo2G4LVFactory.h"
#include "Geo2G4STParameterisation.h"
#include "G4LogicalVolume.hh"

#include "G4PVPlacement.hh"
#include "G4ReflectionFactory.hh"
#include "G4VPVParameterisation.hh"
#include "G4PVParameterised.hh"
#include "globals.hh"


#include "GeoModelKernel/GeoAccessVolAndSTAction.h"
#include "GeoModelKernel/GeoVolumeCursor.h"
#include "GeoModelKernel/GeoMaterial.h"
#include "GeoModelKernel/GeoLogVol.h"
#include "GeoModelKernel/GeoSerialTransformer.h"

#include <iostream>
#include <format>

#include "GeoPrimitives/CLHEPtoEigenConverter.h"

ExtParameterisedVolumeBuilder::ExtParameterisedVolumeBuilder(const std::string& n, Geo2G4AssemblyFactory* G4AssemblyFactory):
    VolumeBuilder(n), AthMessaging(n), m_G4AssemblyFactory(G4AssemblyFactory) {}

G4LogicalVolume* ExtParameterisedVolumeBuilder::Build(const PVConstLink theGeoPhysVolume, OpticalVolumesMap* optical_volumes) {

  PVConstLink theGeoPhysChild;
  const GeoSerialTransformer* serialTransformerChild{nullptr};
  G4LogicalVolume* theG4LogChild{nullptr};
  unsigned int numChildNodes;                      // number of child nodes (PV and ST)
  bool descend;                                    // flag to continue geo tree navigation
  bool serialExists = false;                       // flag for existence of ST among childs
  std::string nameChild;

  if(m_getMatEther) {
    getMatEther();
  }
  // BuildAssembly

  static Geo2G4LVFactory LVFactory;

  G4LogicalVolume* theG4LogVolume = LVFactory.Build(theGeoPhysVolume, descend);

  if(!descend) {
    return theG4LogVolume;
  }
  numChildNodes = theGeoPhysVolume->getNChildVolAndST();

  // *****************************************************************
  // **
  // ** If m_ST2Param flag is set:
  // ** Check if there's any serial transformer among child volumes
  // **
  // *****************************************************************

  if(m_paramOn){
    for(size_t counter1=0; counter1<numChildNodes; ++counter1) {
        GeoAccessVolAndSTAction actionVolAndST(counter1);
        theGeoPhysVolume->exec(&actionVolAndST);

        serialTransformerChild=actionVolAndST.getSerialTransformer();
        if(serialTransformerChild) {
            nameChild = actionVolAndST.getName();
            serialExists = true;
            break;
          }
      }
  }
  // ***************************************************************************
  // **                Next steps:
  // **
  // ** 1. If ST exists and numChildNodes==1, translate ST to G4 ST
  // **
  // ** 2. If ST exists and numChildNodes !=1, print information message and
  // **    translate ST to single placements as well as all other child volumes
  // **
  // ** 3. There's no ST - ok, nothing special ...
  // **
  // ***************************************************************************

  if(serialExists && numChildNodes==1) {
      theGeoPhysChild = serialTransformerChild->getVolume();

      // Build the child
      theG4LogChild = Build(theGeoPhysChild,optical_volumes);
      if(!theG4LogChild) {
        return nullptr;
      }
      if (nameChild == "ANON") {
        nameChild=theG4LogChild->GetName();
      }
      nameChild += "_Param";

      Geo2G4STParameterisation* stParameterisation = new Geo2G4STParameterisation(serialTransformerChild->getFunction(),
                                                                                  serialTransformerChild->getNCopies());

      [[maybe_unused]] G4VPhysicalVolume* pvParametrised = new G4PVParameterised(nameChild,
                                                                                 theG4LogChild,
                                                                                 theG4LogVolume,
                                                                                 kUndefined,
                                                                                 serialTransformerChild->getNCopies(),
                                                                                 stParameterisation);
  } else {
      if(serialExists) {
        PrintSTInfo(theGeoPhysVolume->getLogVol()->getName());
      }

      GeoVolumeCursor av(theGeoPhysVolume);
      while (!av.atEnd()) {
          int id = 16969;

          // Get child phys volume
          theGeoPhysChild = av.getVolume();
          // Get its transform
          G4Transform3D theG4Position(Amg::EigenTransformToCLHEP(av.getTransform()));

          std::optional<int> Qint =  av.getId();
          if(Qint) {
            id = *Qint;
          }

          const bool isEther = theGeoPhysChild->getLogVol()->getMaterial()->getName() =="special::Ether";
          const bool isHypUr = theGeoPhysChild->getLogVol()->getMaterial()->getName() =="special::HyperUranium";

          if(isEther) {
            Geo2G4AssemblyVolume* assembly = BuildAssembly(theGeoPhysChild);
      
            if(Qint) {
              assembly->MakeImprint(theG4LogVolume,theG4Position, id);
            } else {
               assembly->MakeImprint(theG4LogVolume,theG4Position);
            }
          } else if(isHypUr) {
            Geo2G4AssemblyVolume* assembly = BuildAssembly(theGeoPhysChild);

            if(Qint) {
              assembly->MakeImprint(theG4LogVolume,theG4Position,id,true);
            } else {
              assembly->MakeImprint(theG4LogVolume,theG4Position,0,true);
            }
          } else {
            nameChild = av.getName();

            // Build the child
            theG4LogChild = Build(theGeoPhysChild,optical_volumes);
            if(!theG4LogChild) {
              return nullptr;
            }
            if (nameChild == "ANON") {
              nameChild=theG4LogChild->GetName();
            }
            G4PhysicalVolumesPair pvPair = G4ReflectionFactory::Instance()->Place(theG4Position, nameChild, 
                                                                                  theG4LogChild, theG4LogVolume, false, id);

            // if GeoModel volume is optical store it in the map
            if(optical_volumes!=nullptr) {
              const GeoOpticalPhysVol* opticalGeoPhysChild = dynamic_cast < const GeoOpticalPhysVol* >(theGeoPhysChild.get());
              if(opticalGeoPhysChild) {
                (*optical_volumes)[opticalGeoPhysChild] = pvPair.first;
              }
            }
        }
        av.next();
      }
  }

  return theG4LogVolume;
}

Geo2G4AssemblyVolume* ExtParameterisedVolumeBuilder::BuildAssembly(const PVConstLink& pv) {
  PVConstLink theGeoPhysChild;
  G4LogicalVolume* theG4LogChild{nullptr};
  Geo2G4AssemblyVolume* theG4AssemblyChild{nullptr};
  bool descend{false};                                    // flag to continue geo tree navigation

  if(m_getMatEther) {
    getMatEther();
  }
  Geo2G4AssemblyVolume* assemblyVolume = m_G4AssemblyFactory->Build(pv, descend);

  if(!descend) {
    return assemblyVolume;
  }
  // Loop over child volumes and add them to the Geo2G4AssemblyVolume
  GeoVolumeCursor av(pv);
  while (!av.atEnd()) {
      theGeoPhysChild = av.getVolume();
      std::string nameChild = av.getName();

      std::string strVolume = std::format("Volume {:} ({:})", nameChild,
                                          theGeoPhysChild->getLogVol()->getName());

      // Check if it is an assembly
      bool isEther = theGeoPhysChild->getLogVol()->getMaterial()->getName() ==  "special::Ether";
      bool isHypUr = theGeoPhysChild->getLogVol()->getMaterial()->getName() ==  "special::HyperUranium";
      
      if(isEther || isHypUr) {
        // Build the child assembly
        theG4AssemblyChild = BuildAssembly(theGeoPhysChild);
        if(!theG4AssemblyChild) {
          return nullptr;
        }
        // Get its transform
        G4Transform3D theG4Position(Amg::EigenTransformToCLHEP(av.getTransform()));
  
        assemblyVolume->AddPlacedAssembly(theG4AssemblyChild,theG4Position);
      } else {
        std::optional<int> Qint =  av.getId();

        // Build the child
        theG4LogChild = Build(theGeoPhysChild);
        if(!theG4LogChild) {
          return nullptr;
        }
        // Get its transform
        G4Transform3D theG4Position(Amg::EigenTransformToCLHEP(av.getTransform()));
  
        int placedID = 0;
        if(Qint) placedID = *Qint;
  
        std::string placedName = nameChild=="ANON" ? "" : nameChild;

        assemblyVolume->AddPlacedVolume(theG4LogChild,theG4Position,placedID,placedName);
      }
      av.next();
  }
  return assemblyVolume;
}

void ExtParameterisedVolumeBuilder::PrintSTInfo(const std::string& volume) const
{
  ATH_MSG_INFO ( "**********************************************" );
  ATH_MSG_INFO ( "**  " );
  ATH_MSG_INFO ( "**  The Volume " << volume  );
  ATH_MSG_INFO ( "**  Has children of two different types" );
  ATH_MSG_INFO ( "**  PeoPhysVolume and GeoSerialTransformer" );
  ATH_MSG_INFO ( "**  In this case GeoSerialTransformer will be " );
  ATH_MSG_INFO ( "**  translated into G4 placement but not in " );
  ATH_MSG_INFO ( "**  G4Parameterisation" );
  ATH_MSG_INFO ( "**  " );
  ATH_MSG_INFO ( "********************************************** " );
}

void ExtParameterisedVolumeBuilder::getMatEther()
{
  // lorentzet: Athena reads these two materials from the detector store,
  // but the builder recognises them by name (special::Ether and
  // special::HyperUranium), so the pointers are not needed.
  m_getMatEther = false;
}
