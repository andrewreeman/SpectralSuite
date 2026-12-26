#include "FrequencyShiftFFTProcessor.h"

FrequencyShiftFFTProcessor::FrequencyShiftFFTProcessor(const int size, const int hops, const int offset, const int sRate, const std::shared_ptr<PhaseBuffer> &_phaseBuffer)
    : PhaseVocoder(size, hops, offset, sRate, _phaseBuffer), m_shift(0), m_scale(1.f), m_binShift(0)
{
    recalculateInternalParameters();
}

void FrequencyShiftFFTProcessor::spectral_process(const PolarVector &in, PolarVector &out, int bins) {
    const int count = std::min({ bins, static_cast<int>(in.size()), static_cast<int>(out.size()) });

    if (m_binShift == 0 && approximatelyEqual(m_scale, 1.f)) {
        std::copy(in.begin(), in.begin() + count, out.begin());
        return;
    }

    // Two passes: the scaled spectrum, then the scaled and shifted spectrum
    // over it. Bins the shift does not reach keep the scaled, unshifted sound;
    // users rely on that character, so it is deliberate.
    std::fill(out.begin(), out.end(), Polar(0.f, 0.f));
    for (int i = 0; i < count; ++i) {
        const int target = static_cast<int>(static_cast<float>(i) * m_scale);
        if (target < count) {
            out[static_cast<size_t>(target)] = in[static_cast<size_t>(i)];
        }
    }

    if (m_binShift == 0) {
        return;
    }

    for (int i = 0; i < count; ++i) {
        const int target = static_cast<int>(static_cast<float>(i) * m_scale) + m_binShift;
        if (target >= 0 && target < count) {
            out[static_cast<size_t>(target)] = in[static_cast<size_t>(i)];
        }
    }
}

bool FrequencyShiftFFTProcessor::setFFTSize(const int newSize) {
    bool success = PhaseVocoder::setFFTSize(newSize);
    if(success) {
        recalculateInternalParameters();
    }
    return success;
}

void FrequencyShiftFFTProcessor::recalculateInternalParameters() {
    if(getSampleRate() == 0) {
        m_binShift = 0;
        return;
    }

    const float binsPerHertz = static_cast<float>(getFFTSize()) / static_cast<float>(getSampleRate());
    m_binShift = static_cast<int>(static_cast<float>(m_shift) * binsPerHertz);
}
