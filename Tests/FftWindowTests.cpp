#include <JuceHeader.h>
#include "TestSupport.h"

#include "shared/StandardFFTProcessor.h"

class FftWindowTests : public UnitTest
{
public:
    FftWindowTests() : UnitTest ("FFT window", "SpectralSuite") {}

    void runTest() override
    {
        testSwitchingWindowRebuildsIt();
        testSwitchingAfterResize();
    }

private:
    class InspectableProcessor : public StandardFFTProcessor
    {
    public:
        explicit InspectableProcessor (int size) : StandardFFTProcessor (size, size / 4, 0, 48000) {}

        void spectral_process (const PolarVector& in, PolarVector& out, int) override { out = in; }

        const std::vector<FftDecimal>& window() const { return m_window; }

        std::vector<FftDecimal> expectedWindow (FftWindowType type)
        {
            std::vector<FftDecimal> table ((size_t) getFFTSize());
            switch (type)
            {
                case FftWindowType::HANN:            fillHann (table, getFFTSize()); break;
                case FftWindowType::BLACKMAN:        fillBlackman (table, getFFTSize()); break;
                case FftWindowType::HAMMING:         fillHamming (table, getFFTSize()); break;
                case FftWindowType::BLACKMAN_HARRIS: fillBlackmanHarris (table, getFFTSize()); break;
            }
            return table;
        }
    };

    static constexpr FftWindowType kTypes[] = {
        FftWindowType::BLACKMAN, FftWindowType::HAMMING, FftWindowType::BLACKMAN_HARRIS, FftWindowType::HANN
    };

    void expectWindow (InspectableProcessor& processor, FftWindowType type)
    {
        const auto& window = processor.window();
        expectEquals ((int) window.size(), processor.getFFTSize(), "window holds one value per sample");

        const auto expected = processor.expectedWindow (type);
        bool matches = window.size() == expected.size();
        for (size_t i = 0; matches && i < window.size(); ++i)
            matches = sstest::almostEqual (window[i], expected[i]);
        expect (matches, "window values match the selected type");
    }

    void testSwitchingWindowRebuildsIt()
    {
        beginTest ("changing the window type rebuilds the whole window");

        InspectableProcessor processor (512);
        for (auto type : kTypes)
        {
            processor.setWindowType (type);
            expectWindow (processor, type);
        }
    }

    void testSwitchingAfterResize()
    {
        beginTest ("changing the window type after an FFT size change covers the new size");

        InspectableProcessor processor (512);
        processor.setFFTSize (2048);
        processor.setWindowType (FftWindowType::BLACKMAN);
        expectWindow (processor, FftWindowType::BLACKMAN);

        std::vector<float> in (512, 0.25f), out (512, 0.f);
        for (int block = 0; block < 8; ++block)
            processor.process (in.data(), out.data(), (int) in.size());
        expect (sstest::allFinite (std::vector<std::vector<float>> { out }), "processing stays finite");
    }
};

static FftWindowTests fftWindowTests;
