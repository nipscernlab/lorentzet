// Replacement for the Athena header of the same name. CLASS_DEF registers a class identifier for
// StoreGate and POOL; lorentzet has neither, so the macro declares nothing.
#ifndef LORENTZET_COMPAT_CLASS_DEF_H
#define LORENTZET_COMPAT_CLASS_DEF_H

// Athena writes CLASS_DEF(...) without a semicolon, so the macro expands to nothing.
#define CLASS_DEF(name, id, version)

#endif
