//
// ********************************************************************
// * License and Disclaimer                                           *
// *                                                                  *
// * The  Geant4 software  is  copyright of the Copyright Holders  of *
// * the Geant4 Collaboration.  It is provided  under  the terms  and *
// * conditions of the Geant4 Software License,  included in the file *
// * LICENSE and available at  http://cern.ch/geant4/license .  These *
// * include a list of copyright holders.                             *
// *                                                                  *
// * Neither the authors of this software system, nor their employing *
// * institutes,nor the agencies providing financial support for this *
// * work  make  any representation or  warranty, express or implied, *
// * regarding  this  software system or assume any liability for its *
// * use.  Please see the license in the file  LICENSE  and URL above *
// * for the full disclaimer and the limitation of liability.         *
// *                                                                  *
// * This  code  implementation is the result of  the  scientific and *
// * technical work of the GEANT4 collaboration.                      *
// * By using,  copying,  modifying or  distributing the software (or *
// * any work based  on the software)  you  agree  to acknowledge its *
// * use  in  resulting  scientific  publications,  and indicate your *
// * acceptance of all terms of the Geant4 Software license.          *
// ********************************************************************
//
/// \file PhysicsList.cc
/// \brief Implementation of the PhysicsList class
//
// gpaterno, August 2026
//
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

//header of the class
#include "PhysicsList.hh"
#include "EmStandardPhysics.hh"

//other classes
#include "G4UnitsTable.hh"
#include "G4SystemOfUnits.hh"
#include "globals.hh"

#include "G4ProcessManager.hh"
#include "G4Threading.hh"

//Particles
#include "G4ParticleDefinition.hh"
#include "G4ParticleTypes.hh"
#include "G4ParticleTable.hh"
#include "G4ParticleTableIterator.hh"

//EM Physics Lists
#include "G4EmStandardPhysics.hh"
#include "G4EmLivermorePhysics.hh"
#include "G4EmPenelopePhysics.hh"
//#include "G4EmPenelopePhysicsMI.hh"
#include "G4EmLowEPPhysics.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "G4PairProductionRelModel.hh"

//EM options
#include "G4EmConfigurator.hh"
#include "G4EmSaturation.hh"
#include "G4LossTableManager.hh"
#include "G4UAtomicDeexcitation.hh"

//Hadronic and Extra Physics Lists
#include "G4EmExtraPhysics.hh"
#include "G4HadronPhysicsQGSP_BIC_HP.hh"
#include "G4HadronElasticPhysicsHP.hh"
#include "G4IonPhysics.hh"
#include "G4StoppingPhysics.hh"
#include "G4IonPhysics.hh"
#include "G4NeutronTrackingCut.hh"
#include "G4HadronPhysicsFTFP_BERT.hh"
#include "FTFP_BERT.hh"

//Optical processes
#include "G4Cerenkov.hh"
#include "G4Scintillation.hh"
#include "G4OpAbsorption.hh"
#include "G4OpRayleigh.hh"
#include "G4OpMieHG.hh"
#include "G4OpBoundaryProcess.hh"

//Decays
#include "G4Decay.hh"
#include "G4DecayPhysics.hh"
#include "G4RadioactiveDecayPhysics.hh"
#include "G4PhysicsListHelper.hh"
#include "G4RadioactiveDecay.hh"
#include "G4NuclideTable.hh"

//Messenger
#include "G4GenericMessenger.hh"

//for OC physics
#include "G4RegionStore.hh"
#include "G4Region.hh"
#include "G4FastSimulationPhysics.hh"
#include "G4CoherentPairProductionPhysics.hh"

//dummymodel for thresholds
#include "G4DummyModel.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

PhysicsList::PhysicsList(G4int verb)
{
    G4cout << G4endl << "### PhysicsList instantiated ###" << G4endl; 
    G4cout << "Physics verbosity: " << verboseLevel << G4endl; 

    //Set verbosity
    SetVerboseLevel(verb);  

    //Define commands for this class
    DefineCommands();

    //Set defualt physics
    fDefaultPhysicsList = new FTFP_BERT(verboseLevel);
    //fDefaultPhysicsList->ReplacePhysics(new G4EmLivermorePhysics());
    G4cout << "FTFP_BERT activated in all volumes" << G4endl; 
    //G4cout << "replace EM physics with G4EmLivermorePhysics" << G4endl;

    //set OC Physics with FS model
    //ActivateOCprocessesWithFSmodel();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

PhysicsList::~PhysicsList()
{ 
    delete fMessenger;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void PhysicsList::ConstructParticle()
{
    G4cout << "PhysicsList::ConstructParticle()" << G4endl;

    //Construct the particle of the default physics list.
    //There is no need to do the same for fStrongFieldPhysics.
    fDefaultPhysicsList->ConstructParticle();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void PhysicsList::ConstructProcess()
{     
    G4cout << "PhysicsList::ConstructProcess()" << G4endl;

    //Set Default physics from a ModularPhysicsList (it includes transportation)
    fDefaultPhysicsList->ConstructProcess();

    if (fDummyLowEnergyLimit > 0.){
    G4EmConfigurator* conf = G4LossTableManager::Instance()->EmConfigurator();
    conf->SetExtraEmModel("gamma", "conv", new G4DummyModel("NoConv"),
                          "Crystal", fDummyLowEnergyLimit, 100.*TeV);
    conf->SetExtraEmModel("gamma", "conv", new G4PairProductionRelModel(),
                          "Crystal", 0., fDummyLowEnergyLimit);
    G4cout << "conv in Crystal: standard below " << fDummyLowEnergyLimit/GeV
           << " GeV, off above" << G4endl;
    }
    
    //Coherent pair production: needs the G4ChannelingFastSimModel ("ChannelingModel")
    //in the region "Crystal", i.e. /crystal/setOCeffects true
    if (fCoherentPairProduction) {
        G4Region* region = G4RegionStore::GetInstance()->GetRegion("Crystal", false);
        if (region != nullptr && region->GetFastSimulationManager() != nullptr) {
            auto* cpp = new G4CoherentPairProductionPhysics();
            cpp->SetNameG4Region("Crystal");
            cpp->SetLowEnergyLimit(fCPPLowEnergyLimit);
            cpp->SetHighAngleLimit(fCPPHighAngleLimit);
            if(fIncoherentScattering){
                cpp->ActivateIncoherentScattering();
            }
            cpp->ConstructProcess();
            G4cout << "CPP LowEnergyLimit: " << fCPPLowEnergyLimit/GeV << " GeV" << G4endl;
            G4cout << "CPP HighAngleLimit: " << fCPPHighAngleLimit/mrad << " mrad" << G4endl;
            G4cout << "G4CoherentPairProduction attached to gamma in region Crystal" << G4endl;
        } else {
            G4Exception("PhysicsList::ConstructProcess()", "OREO_CPP01", JustWarning,
                        "Coherent pair production requires /crystal/setOCeffects true "
                        "(no ChannelingModel in region Crystal): NOT activated.");
        }
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void PhysicsList::SetCuts() //called automatically
{
    defaultCutValue = 0.1*CLHEP::mm;

    if (verboseLevel > 0) {
        G4cout << "called PhysicsList::SetCuts()" << G4endl;  
        G4cout << "Cuts set in the whole world: " 
               << defaultCutValue/mm << " mm" << G4endl << G4endl;
    }

    G4VUserPhysicsList::SetCuts();

    DumpCutValuesTable();
}  

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void PhysicsList::ActivateOCprocessesWithModCS()
{
    if (fOCprocessesWithFSmodel) {
        G4Exception("PhysicsList::ActivateOCprocessesWithModCS()", "OREO002", 
                    FatalException, "FSmodel already activated, cannot use ModCS too. Exiting.");
        return;
    }
    
     
    //EmStandardPhysics contains OC physics obtained with modification of CS
    fDefaultPhysicsList->ReplacePhysics(new EmStandardPhysics(verboseLevel, 
                                                              "", fMatID));
    fOCprocessesWithModCS = true;                                                          
}  

void PhysicsList::ActivateCoherentPairProduction()
{
    //the process is built in ConstructProcess(), only if the ChannelingModel exists
    fCoherentPairProduction = true;
    G4cout << "Coherent pair production requested (region Crystal)" << G4endl;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void PhysicsList::ActivateOCprocessesWithFSmodel()
{
    if (fOCprocessesWithModCS) {
        G4Exception("PhysicsList::ActivateOCprocessesWithFSmodel()", "OREO003", 
                    FatalException, "ModCS already activated, cannot use FSmodel too. Exiting.");
        return;
    }
    //Create a helper tool used to activate the FastSimulation
    G4FastSimulationPhysics* fastSimulationPhysics = new G4FastSimulationPhysics();
    fastSimulationPhysics->BeVerbose();
    //Activate FastSimulation for particles having FastSimulation models
    fastSimulationPhysics->ActivateFastSimulation("e-");
    fastSimulationPhysics->ActivateFastSimulation("e+");
    //fastSimulationPhysics->ActivateFastSimulation("pi-");
    //fastSimulationPhysics->ActivateFastSimulation("pi+");
    //fastSimulationPhysics->ActivateFastSimulation("mu-");
    //fastSimulationPhysics->ActivateFastSimulation("mu+");
    //fastSimulationPhysics->ActivateFastSimulation("proton");
    //fastSimulationPhysics->ActivateFastSimulation("anti_proton");
    //fastSimulationPhysics->ActivateFastSimulation("GenericIon");

    //Attach the FastSimulation constructor to the physics list
    fDefaultPhysicsList->RegisterPhysics(fastSimulationPhysics);

    G4cout << "PhysicsList::ActivateOCprocessesWithFSmodel()" << G4endl;
    fOCprocessesWithFSmodel = true;

}

void PhysicsList::ActivateCPPIncoherentScattering()
{
    //the process is built in ConstructProcess(), only if the ChannelingModel exists
    fIncoherentScattering = true;
    G4cout << "Activated Incoherent Scattering for COherent Pair Production, remember to switch off standard CPP" << G4endl;
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void PhysicsList::DefineCommands()
{
    //Directory
    fMessenger = new G4GenericMessenger(this,
                                        "/phys/",
                                        "PhysicsList control");

    //Commands
    fMessenger->DeclareMethod("setOCprocessesWithModCS",
                              &PhysicsList::ActivateOCprocessesWithModCS,
                              "Set physics of Oriented Crystals (OC) through modified CS.");                               

    fMessenger->DeclareMethod("setMatAxis4SFCorections",
                                      &PhysicsList::SetMatAxis4SFCorrections,
                                      "Set index of material/axis for SF corrections.");
    
    fMessenger->DeclareMethod("setOCprocessesWithFSmodel",
                              &PhysicsList::ActivateOCprocessesWithFSmodel,
                              "Activate physics of Oriented Crystals (OC) through FasSimModel.");

    fMessenger->DeclareMethod("setCoherentPairProduction",
                              &PhysicsList::ActivateCoherentPairProduction,
                              "Activate Coherent pair production. It require FasSimModel.");

    fMessenger->DeclarePropertyWithUnit("setCPPHighAngleLimit", "mrad", fCPPHighAngleLimit,
                                        "Angular cut of coherent pair production (default 50 mrad).");

    fMessenger->DeclarePropertyWithUnit("setCPPLowEnergyLimit", "GeV", fCPPLowEnergyLimit,
                                        "Energy cut of coherent pair production (default 1 GeV).");

    fMessenger->DeclareMethod("setCPPIncoherentScattering",
                              &PhysicsList::ActivateCPPIncoherentScattering,
                              "Activate Incoherent Scattering of Coherent Pair Production.");

    fMessenger->DeclarePropertyWithUnit("setNoGammaConversionLowEnergyLimit", "GeV", fDummyLowEnergyLimit,
                                        "Standard gamma conversion switched off in region Crystal above this energy (default 0 = not active).");
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

