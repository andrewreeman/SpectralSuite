#include "MorphInteractor.h"
#include "MorphFFTProcessor.h"
#include "../../shared/utilities.h"

void MorphInteractor::prepareProcess(StandardFFTProcessor*)
{
    {
        const SpinLock::ScopedTryLockType lock(m_pendingLock);
        if (lock.isLocked() && m_hasPendingMap) {
            m_activeMap.swapWith(m_pendingMap);
            m_hasPendingMap = false;
        }
    }

    // A map built for another FFT size is ignored by the processors; ask the
    // message thread to rebuild it from the graph.
    if (m_activeMap.size() != getFftSize() / 2) {
        triggerAsyncUpdate();
    }
}

void MorphInteractor::handleAsyncUpdate()
{
    m_morphParams->triggerControlPointsChanged();
}

std::unique_ptr<StandardFFTProcessor> MorphInteractor::createSpectralProcess(int index, int fftSize, int hopSize, int sampleRate, int numOverlaps, int, int)
{
	return std::make_unique<MorphFFTProcessor>(fftSize, hopSize, hopSize * (index%numOverlaps), sampleRate, this->getPhaseBuffer(), &m_activeMap);
}

Array<int> MorphInteractor::mapControlPoints(const Array<float>& controlPoints, int bins)
{
    Array<int> map;
    const int count = controlPoints.size();
    if (bins <= 0 || count == 0) { return map; }

    map.ensureStorageAllocated(bins);
    const float indexScale = static_cast<float>(count) / static_cast<float>(bins);

    for (int i = 0; i < bins; ++i) {
        const float position = static_cast<float>(i) * indexScale;
        const int indexA = std::min(static_cast<int>(position), count - 1);
        const int indexB = indexA + 1;

        float value = controlPoints[indexA];
        if (indexB < count) {
            value = utilities::interp_lin(value, controlPoints[indexB], position);
        }

        const int bin = static_cast<int>(value * static_cast<float>(bins));
        map.add(jlimit(0, bins - 1, bin));
    }

    return map;
}

void MorphInteractor::controlPointsChanged(Array<float> controlPoints) {
    // only the real half of the spectrum is mapped
    auto map = mapControlPoints(controlPoints, getFftSize() / 2);
    if (map.isEmpty()) { return; }

    const SpinLock::ScopedLockType lock(m_pendingLock);
    m_pendingMap.swapWith(map);
    m_hasPendingMap = true;
}
