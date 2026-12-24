#pragma once

#include "JuceHeader.h"
#include "../../shared/PhaseVocoder.h"

class MorphFFTProcessor : public PhaseVocoder {
public:
    MorphFFTProcessor(int size, int hops, int offset, int sRate, std::shared_ptr<PhaseBuffer> _phaseBuffer, const Array<int>* pMorphPoints);    
    
    virtual void spectral_process(const PolarVector &in, PolarVector &out, int bins) override;            
private:
    // Owned by MorphInteractor and only changed on the audio thread.
    const Array<int>* m_pMorphPoints;
};
