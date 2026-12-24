// Replacement for the Gaudi header of the same name. lorentzet runs one event at a time in one
// thread, so the event context carries nothing.
#ifndef LORENTZET_COMPAT_THREADLOCALCONTEXT_H
#define LORENTZET_COMPAT_THREADLOCALCONTEXT_H

class EventContext {};

namespace Gaudi::Hive {
inline const EventContext &currentContext() {
    static const EventContext context;
    return context;
}
} // namespace Gaudi::Hive

#endif
