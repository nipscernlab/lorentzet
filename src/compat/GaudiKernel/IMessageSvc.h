// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Gaudi header of the same name. Athena components that build their message
// stream from the message service ask the service locator for it; lorentzet has no message service
// and AthMessaging writes to standard output, so the interface is empty.
#ifndef LORENTZET_COMPAT_IMESSAGESVC_H
#define LORENTZET_COMPAT_IMESSAGESVC_H

class IMessageSvc {};

#endif
