#pragma once

#include "JuceHeader.h"
#include "../../shared/StandardFFTProcessor.h"
#include "../../shared/SpectralAudioProcessorInteractor.h"
#include "MorphPluginParameters.h"

// Turns the graph's control points into a bin map for MorphFFTProcessor.
//
// The graph sends new points on the message thread while the audio thread
// reads the map. The audio thread owns m_activeMap and is the only thread that
// touches it; a new map is built off the audio thread, left in m_pendingMap,
// and swapped in by the audio thread between FFT frames.
class MorphInteractor : public SpectralAudioProcessorInteractor, MorphPluginParameters::Listener, private AsyncUpdater {
public:
	MorphInteractor(int numOverlaps, std::shared_ptr<MorphPluginParameters> params) : SpectralAudioProcessorInteractor(numOverlaps), m_morphParams(params) {
        params->setListener(this);
	}

    ~MorphInteractor() override { cancelPendingUpdate(); }

	void prepareProcess(StandardFFTProcessor* spectralProcessor) override;
	std::unique_ptr<StandardFFTProcessor> createSpectralProcess(int index, int fftSize, int hopSize, int sampleRate, int numOverlaps, int chan, int numChans) override;
    void controlPointsChanged(Array<float> controlPoints) override;

    // Maps graph values (0 to 1) to one bin index per bin, each in [0, bins).
    static Array<int> mapControlPoints(const Array<float>& controlPoints, int bins);

private:
    void handleAsyncUpdate() override;

    Array<int> m_activeMap;

    SpinLock m_pendingLock;
    Array<int> m_pendingMap;
    bool m_hasPendingMap = false;

    std::shared_ptr<MorphPluginParameters> m_morphParams;
};
