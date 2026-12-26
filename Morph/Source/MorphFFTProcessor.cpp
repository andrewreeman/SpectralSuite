#include "MorphFFTProcessor.h"
#include "../../shared/Polar.h"

MorphFFTProcessor::MorphFFTProcessor(int size, int hops, int offset, int sRate, std::shared_ptr<PhaseBuffer> _phaseBuffer, const Array<int>* pMorphPoints)
    : PhaseVocoder(size, hops, offset, sRate, _phaseBuffer), m_pMorphPoints(pMorphPoints)
{}

void MorphFFTProcessor::spectral_process(const PolarVector &in, PolarVector &out, int halfSize) {
    for (unsigned int i = 0; i < in.size(); ++i) {
        out[i].m_mag = 0.0;
        out[i].m_phase = 0.0;
    }    
        
    const Array<int>& morphPoints = *m_pMorphPoints;
    if(morphPoints.size() != halfSize) {
        return;
    }

    const int outSize = static_cast<int>(out.size());
    for(int i=0; i < halfSize; ++i) {
        const int mappedIndex = morphPoints[i];
        if (mappedIndex >= 0 && mappedIndex < outSize) {
            out[static_cast<size_t>(mappedIndex)] = in[static_cast<size_t>(i)];
        }
    }
}
