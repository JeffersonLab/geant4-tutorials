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
// $Id: RunAction.cc 74204 2013-10-01 07:04:43Z ihrivnac $
//
/// \file RunAction.cc
/// \brief Implementation of the RunAction class

#include "RunAction.hh"
#include "Run.hh"
#include "G4AnalysisManager.hh"
#include "G4Threading.hh"
#include "G4UnitsTable.hh"
#include "G4SystemOfUnits.hh"

RunAction::RunAction() : G4UserRunAction()
{
    // Exercise 3 Step 1: book four histograms and one ntuple.
    auto* analysisManager = G4AnalysisManager::Instance();
    analysisManager->SetDefaultFileType("root");
    analysisManager->SetFileName("Tutorial");
    analysisManager->SetVerboseLevel(1);
    analysisManager->CreateH1("Chamber1", "Drift Chamber 1 # Hits", 50, 0., 50.);
    analysisManager->CreateH1("Chamber2", "Drift Chamber 2 # Hits", 50, 0., 50.);
    analysisManager->CreateH2("Chamber1_XY", "Drift Chamber 1 X vs Y [mm]",
                              50, -1000., 1000., 50, -300., 300.);
    analysisManager->CreateH2("Chamber2_XY", "Drift Chamber 2 X vs Y [mm]",
                              50, -1500., 1500., 50, -300., 300.);
    analysisManager->CreateNtuple("Tutorial", "Hits");
    analysisManager->CreateNtupleIColumn("Dc1Hits");
    analysisManager->CreateNtupleIColumn("Dc2Hits");
    analysisManager->CreateNtupleDColumn("ECEnergy"); // MeV
    analysisManager->CreateNtupleDColumn("HCEnergy"); // MeV, active scintillator only
    analysisManager->CreateNtupleDColumn("Time1");    // ns, -1 when no hit
    analysisManager->CreateNtupleDColumn("Time2");    // ns, -1 when no hit
    analysisManager->CreateNtupleIColumn("EventID");  // unique within this run
    analysisManager->FinishNtuple();
}

RunAction::~RunAction() = default;

void RunAction::BeginOfRunAction(const G4Run*)
{
    // Exercise 3 Step 2: configure merging before the first OpenFile().
    auto* analysisManager = G4AnalysisManager::Instance();
    if (!fAnalysisConfigured)
    {
        auto type = analysisManager->GetDefaultFileType();
        const auto name = analysisManager->GetFileName();
        const auto dot = name.find_last_of('.');
        if (dot != G4String::npos) type = name.substr(dot+1);
        analysisManager->SetNtupleMerging(type == "root" && G4Threading::IsMultithreadedApplication());
        fAnalysisConfigured = true;
    }
    if (!analysisManager->OpenFile())
        G4Exception("RunAction::BeginOfRunAction()", "Analysis001", FatalException,
                    "Cannot open the analysis output file.");
}

void RunAction::EndOfRunAction(const G4Run* run)
{
    // Exercise 2: print the combined run summary once.
    if (IsMaster())
    {
        const auto* myrun = dynamic_cast<const Run*>(run);
        if (myrun)
        {
            const auto nEvents = myrun->GetNumberOfEvent();
            G4cout << "Run[" << myrun->GetRunID() << "] With: " << nEvents << " Events" << G4endl;
            if (nEvents > 0)
            {
                G4cout << " <E_em>=" << G4BestUnit(myrun->GetEmEnergy()/nEvents, "Energy") << G4endl
                       << " <E_had>=" << G4BestUnit(myrun->GetHadEnergy()/nEvents, "Energy") << G4endl
                       << " <E>=" << G4BestUnit((myrun->GetEmEnergy()+myrun->GetHadEnergy())/nEvents,
                                               "Energy") << G4endl;
            }
            const auto nSignal = myrun->GetSignalEvents();
            G4cout << " Events with positive recorded energy: " << nSignal << G4endl;
            if (nSignal > 0)
                G4cout << " <EM signal fraction>=" << myrun->GetShowerShape()/nSignal << G4endl;
            else
                G4cout << " <EM signal fraction>=undefined (no positive recorded energy)" << G4endl;
        }
        else
            G4Exception("RunAction::EndOfRunAction()", "Run001", JustWarning,
                        "Run is not of the expected type; skipping the summary.");
    }

    // Exercise 3 Step 3: every thread must write and close its analysis output.
    auto* analysisManager = G4AnalysisManager::Instance();
    analysisManager->Write();
    analysisManager->CloseFile(); // resets data for the next run; bookings are retained
}

// Exercise 1 Step 4: use our run class on the master and workers.
G4Run* RunAction::GenerateRun()
{
    return new Run;
}
