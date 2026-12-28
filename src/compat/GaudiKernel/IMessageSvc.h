// Replacement for the Gaudi header of the same name. Athena components that build their message
// stream from the message service ask the service locator for it; lorentzet has no message service
// and AthMessaging writes to standard output, so the interface is empty.
#ifndef LORENTZET_COMPAT_IMESSAGESVC_H
#define LORENTZET_COMPAT_IMESSAGESVC_H

class IMessageSvc {};

#endif
