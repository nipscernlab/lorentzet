// lorentzet-read-evnt: reads an EVNT file of the ATLAS event generation with the Athena converter
// of the generator events and prints, for each event, the event information and the content of the
// generator events. With --round-trip it also writes each event back to the persistent class with
// the same converter, reads it again and checks that the particles and vertices come back (issue
// #8).
//
// With --beam-effects it applies the beam effects of the reference simulation first (BeamEffects),
// and with --truth it reads the truth record of a HITS file instead of the generator events. Either
// way, --vertices prints the position of the first vertex of each event, and --particles the
// barcode, PDG code, status and momentum of each particle of the generator.
//
// Usage: lorentzet-read-evnt [--round-trip] [--beam-effects] [--truth] [--vertices] [--particles]
// FILE
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "AtlasHepMC/GenEvent.h"
#include "AtlasHepMC/GenParticle.h"
#include "AtlasHepMC/GenVertex.h"
#include "GaudiKernel/MsgStream.h"
#include "GeneratorObjects/McEventCollection.h"
#include "GeneratorObjectsTPCnv/McEventCollectionCnv_p6.h"
#include "GeneratorObjectsTPCnv/McEventCollection_p6.h"
#include "GaudiKernel/ThreadLocalContext.h"
#include "TruthUtils/MagicNumbers.h"
#include "lorentzet/input/BeamEffects.h"
#include "lorentzet/io/EvntFile.h"

namespace {

struct Options {
    bool roundTrip = false;
    bool beamEffects = false;
    bool truth = false;
    bool vertices = false;
    bool particles = false;
    std::string file;
};

Options parse(const std::vector<std::string> &arguments) {
    Options options;
    for (const std::string &argument : arguments) {
        if (argument == "--round-trip") {
            options.roundTrip = true;
        } else if (argument == "--beam-effects") {
            options.beamEffects = true;
        } else if (argument == "--truth") {
            options.truth = true;
        } else if (argument == "--vertices") {
            options.vertices = true;
        } else if (argument == "--particles") {
            options.particles = true;
        } else if (!argument.empty() && argument.front() == '-') {
            throw std::invalid_argument("unknown option " + argument);
        } else if (options.file.empty()) {
            options.file = argument;
        } else {
            throw std::invalid_argument("more than one file given");
        }
    }
    if (options.file.empty()) {
        throw std::invalid_argument("no file given");
    }
    return options;
}

// Whether two transient generator event collections hold the same particles and vertices: the same
// identities, statuses, barcodes, momenta and vertex positions, and the same connections. The
// converter writes the mass of a particle as the mass of its four-momentum in single precision, so
// the energy and mass of a particle that is written and read back move by that rounding.
bool same(const McEventCollection &first, const McEventCollection &second) {
    constexpr double rounding = 1e-6;
    if (first.size() != second.size()) {
        return false;
    }
    for (std::size_t i = 0; i < first.size(); ++i) {
        const auto &a = *first[i];
        const auto &b = *second[i];
        if (a.particles().size() != b.particles().size() ||
            a.vertices().size() != b.vertices().size()) {
            return false;
        }
        for (std::size_t j = 0; j < a.particles().size(); ++j) {
            const auto &p = a.particles().at(j);
            const auto &q = b.particles().at(j);
            const auto &pm = p->momentum();
            const auto &qm = q->momentum();
            if (p->pdg_id() != q->pdg_id() || p->status() != q->status() ||
                HepMC::barcode(p) != HepMC::barcode(q) || pm.px() != qm.px() ||
                pm.py() != qm.py() || pm.pz() != qm.pz() ||
                std::abs(pm.e() - qm.e()) > rounding * pm.e() ||
                HepMC::barcode(p->production_vertex()) != HepMC::barcode(q->production_vertex()) ||
                HepMC::barcode(p->end_vertex()) != HepMC::barcode(q->end_vertex())) {
                return false;
            }
        }
        for (std::size_t j = 0; j < a.vertices().size(); ++j) {
            const auto &v = a.vertices().at(j)->position();
            const auto &w = b.vertices().at(j)->position();
            if (v.x() != w.x() || v.y() != w.y() || v.z() != w.z() || v.t() != w.t()) {
                return false;
            }
        }
    }
    return true;
}

int run(const Options &options) {
    lorentzet::io::EvntFileReader reader(options.file, options.truth ? "TruthEvent" : "GEN_EVENT");
    std::unique_ptr<lorentzet::input::BeamEffects> beamEffects;
    if (options.beamEffects) {
        lorentzet::input::setReferenceBeamSpot();
        beamEffects = std::make_unique<lorentzet::input::BeamEffects>();
    }
    McEventCollection genEvents;
    lorentzet::io::EventInfo info;
    MsgStream log("lorentzet-read-evnt ");
    std::size_t failed = 0;
    for (std::size_t event = 0; event < reader.events(); ++event) {
        reader.read(event, genEvents, info);
        if (beamEffects) {
            lorentzet::athena::setCurrentEvent(event, lorentzet::input::referenceRunNumber,
                                               info.eventNumber);
            beamEffects->apply(genEvents);
        }
        if (options.vertices) {
            for (const HepMC::GenEvent *genEvent : genEvents) {
                if (!genEvent->vertices().empty()) {
                    const auto &position = genEvent->vertices().front()->position();
                    std::cout << "event " << event << ": first vertex " << std::setprecision(9)
                              << position.x() << ' ' << position.y() << ' ' << position.z() << ' '
                              << position.t() << std::defaultfloat << '\n';
                }
            }
            continue;
        }
        std::cout << "event " << event << ": run " << info.runNumber << ", event "
                  << info.eventNumber << ", channel " << info.mcChannelNumber << ", "
                  << genEvents.size() << " generator events, "
                  << lorentzet::io::describe(lorentzet::io::summarise(genEvents)) << '\n';
        if (options.particles) {
            for (const HepMC::GenEvent *genEvent : genEvents) {
                for (const auto &particle : genEvent->particles()) {
                    if (HepMC::is_simulation_particle(particle)) {
                        continue;
                    }
                    const auto &momentum = particle->momentum();
                    std::cout << "particle " << event << ' ' << HepMC::barcode(particle) << ' '
                              << particle->pdg_id() << ' ' << particle->status() << ' '
                              << std::setprecision(9) << static_cast<float>(momentum.px()) << ' '
                              << static_cast<float>(momentum.py()) << ' '
                              << static_cast<float>(momentum.pz()) << std::defaultfloat << '\n';
                }
            }
        }
        if (options.roundTrip) {
            McEventCollectionCnv_p6 converter;
            converter.setPileup();
            McEventCollection_p6 persistent;
            converter.transToPers(&genEvents, &persistent, log);
            McEventCollection again;
            converter.persToTrans(&persistent, &again, log);
            if (!same(genEvents, again)) {
                std::cout << "event " << event << ": the round trip differs from the file\n";
                ++failed;
            }
        }
    }
    if (options.roundTrip) {
        std::cout << (failed == 0 ? "round trip: identical\n" : "round trip: FAILED\n");
    }
    return failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

} // namespace

int main(int argc, char **argv) {
    try {
        const std::span<char *> args(argv, static_cast<std::size_t>(argc));
        return run(parse({args.begin() + 1, args.end()}));
    } catch (const std::exception &error) {
        std::cerr << "lorentzet-read-evnt: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
