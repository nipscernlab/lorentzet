// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// Adapted from Athena 25.0.62, Copyright CERN for the benefit of the ATLAS collaboration
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the base classes of the converters between
// the transient hits and their persistent classes. In Athena they come from TPTools
// (TPTools/TPConverter.h), with the machinery that POOL needs to find a converter for each class;
// lorentzet calls the converters directly and keeps only the conversion functions. The functions of
// T_AtlasHitsVectorCnv are those of TPTools/TPConverter.icc in Athena 25.0.62.
#ifndef LORENTZET_COMPAT_T_ATHENAPOOLTPCONVERTER_H
#define LORENTZET_COMPAT_T_ATHENAPOOLTPCONVERTER_H

#include <cstddef>

#include "GaudiKernel/MsgStream.h"

template <class TRANS, class PERS> class T_AthenaPoolTPCnvBase {
  public:
    T_AthenaPoolTPCnvBase() = default;
    virtual ~T_AthenaPoolTPCnvBase() = default;
    T_AthenaPoolTPCnvBase(const T_AthenaPoolTPCnvBase &) = default;
    T_AthenaPoolTPCnvBase &operator=(const T_AthenaPoolTPCnvBase &) = default;
    T_AthenaPoolTPCnvBase(T_AthenaPoolTPCnvBase &&) noexcept = default;
    T_AthenaPoolTPCnvBase &operator=(T_AthenaPoolTPCnvBase &&) noexcept = default;

    virtual void persToTrans(const PERS *persObj, TRANS *transObj, MsgStream &log) = 0;
    virtual void transToPers(const TRANS *transObj, PERS *persObj, MsgStream &log) = 0;
};

template <class TRANS, class PERS> class T_AthenaPoolTPCnvConstBase {
  public:
    using base_class = T_AthenaPoolTPCnvConstBase;

    T_AthenaPoolTPCnvConstBase() = default;
    virtual ~T_AthenaPoolTPCnvConstBase() = default;
    T_AthenaPoolTPCnvConstBase(const T_AthenaPoolTPCnvConstBase &) = default;
    T_AthenaPoolTPCnvConstBase &operator=(const T_AthenaPoolTPCnvConstBase &) = default;
    T_AthenaPoolTPCnvConstBase(T_AthenaPoolTPCnvConstBase &&) noexcept = default;
    T_AthenaPoolTPCnvConstBase &operator=(T_AthenaPoolTPCnvConstBase &&) noexcept = default;

    virtual void persToTrans(const PERS *persObj, TRANS *transObj, MsgStream &log) const = 0;
    virtual void transToPers(const TRANS *transObj, PERS *persObj, MsgStream &log) const = 0;
};

// The converter between a transient AtlasHitsVector of T and a persistent vector of T_p, element
// by element with the converter CONV.
template <class TRANS, class PERS, class CONV>
class T_AtlasHitsVectorCnv : public T_AthenaPoolTPCnvBase<TRANS, PERS> {
  public:
    void persToTrans(const PERS *persCont, TRANS *transCont, MsgStream &log) override {
        CONV elementCnv;
        const typename PERS::HitVector &pvec = persCont->getVector();
        transCont->clear();
        transCont->resize(pvec.size());
        auto it = transCont->begin();
        for (auto ip = pvec.begin(); ip != pvec.end(); ++ip, ++it) {
            elementCnv.persToTrans(&*ip, &*it, log);
        }
        transCont->setName(persCont->name());
    }

    void transToPers(const TRANS *transCont, PERS *persCont, MsgStream &log) override {
        typename PERS::HitVector &pvec = persCont->m_cont;
        pvec.resize(transCont->size());
        CONV elementCnv;
        auto it = transCont->begin();
        auto pit = pvec.begin();
        for (std::size_t size = transCont->size(); size > 0; --size, ++it, ++pit) {
            elementCnv.transToPers(&*it, &*pit, log);
        }
        persCont->m_name = transCont->Name();
    }
};

#endif
