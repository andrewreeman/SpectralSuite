#include <JuceHeader.h>
#include "TestSupport.h"

#include "shared/PhaseBuffer.h"
#include "shared/PhaseVocoder.h"
#include "FrequencyShift/Source/FrequencyShiftFFTProcessor.h"

class FrequencyShiftTests : public UnitTest
{
public:
    FrequencyShiftTests() : UnitTest ("FrequencyShift processor", "SpectralSuite") {}

    void runTest() override
    {
        testUnityScalePassthrough();
        testScaleRemap();
        testPositiveBinShift();
        testNegativeBinShift();
        testScaleAndShiftTogether();
        testScaleBelowOneWithShift();
        testLargeScaleAndShiftStayInRange();
        testShiftAloneSoundsAsBefore();
    }

private:
    static constexpr int kSize = 1024;
    static constexpr int kHalf = kSize / 2;
    static constexpr int kRate = 8000;
    static constexpr int kShift = 100; // binWidth 0.128 -> binShift 12

    std::shared_ptr<PhaseBuffer> makeBuffer() const
    {
        return std::make_shared<PhaseBuffer> (4, kSize);
    }

    static PolarVector makeInput()
    {
        PolarVector in (kHalf);
        for (int i = 0; i < kHalf; ++i)
            in[i] = Polar<FftDecimal> (static_cast<float> (i + 1), static_cast<float> (i) * 0.01f);
        return in;
    }

    void testUnityScalePassthrough()
    {
        beginTest ("default scale of 1 passes the spectrum through unchanged");

        FrequencyShiftFFTProcessor shifter (kSize, kHalf, 0, kRate, makeBuffer());
        const auto in = makeInput();
        PolarVector out (kHalf);

        shifter.spectral_process (in, out, kHalf);

        for (int i = 0; i < kHalf; ++i)
            expectWithinAbsoluteError (out[i].m_mag, in[i].m_mag, sstest::kEpsilon);
    }

    void testScaleRemap()
    {
        beginTest ("scale of 2 maps bin i to bin 2i and leaves gaps silent");

        FrequencyShiftFFTProcessor shifter (kSize, kHalf, 0, kRate, makeBuffer());
        shifter.setScale (2.0f);

        const auto in = makeInput();
        PolarVector out (kHalf);
        shifter.spectral_process (in, out, kHalf);

        // every in-bin lands at double its index
        for (int i = 0; i < kHalf / 2; ++i)
            expectWithinAbsoluteError (out[i * 2].m_mag, in[i].m_mag, sstest::kEpsilon);

        // odd bins are not written by the mapping and stay silent
        expectWithinAbsoluteError (out[1].m_mag, 0.f, sstest::kEpsilon);
        expectWithinAbsoluteError (out[3].m_mag, 0.f, sstest::kEpsilon);
    }

    void testPositiveBinShift()
    {
        beginTest ("positive frequency shift moves bins upward and drops the tail");

        FrequencyShiftFFTProcessor shifter (kSize, kHalf, 0, kRate, makeBuffer());
        shifter.setShift (static_cast<float> (kShift));

        const auto in = makeInput();
        PolarVector out (kHalf);
        shifter.spectral_process (in, out, kHalf);

        // binShift = floor(100 * 1024 / 8000) = 12
        expectWithinAbsoluteError (out[12].m_mag, in[0].m_mag, sstest::kEpsilon);
        expectWithinAbsoluteError (out[13].m_mag, in[1].m_mag, sstest::kEpsilon);
        // input bins beyond halfSize - binShift are not shifted
        expectWithinAbsoluteError (out[kHalf - 1].m_mag, in[kHalf - 1 - 12].m_mag, sstest::kEpsilon);

        // the lowest bins keep the unshifted sound
        for (int i = 0; i < 12; ++i)
            expectWithinAbsoluteError (out[i].m_mag, in[i].m_mag, sstest::kEpsilon);
    }

    void testNegativeBinShift()
    {
        beginTest ("negative frequency shift moves bins downward");

        FrequencyShiftFFTProcessor shifter (kSize, kHalf, 0, kRate, makeBuffer());
        shifter.setShift (static_cast<float> (-kShift));

        const auto in = makeInput();
        PolarVector out (kHalf);
        shifter.spectral_process (in, out, kHalf);

        expectWithinAbsoluteError (out[0].m_mag, in[12].m_mag, sstest::kEpsilon);
        expectWithinAbsoluteError (out[1].m_mag, in[13].m_mag, sstest::kEpsilon);

        // the highest bins keep the unshifted sound
        for (int i = kHalf - 12; i < kHalf; ++i)
            expectWithinAbsoluteError (out[i].m_mag, in[i].m_mag, sstest::kEpsilon);
    }

    // #87: with a non-zero shift, the shift overwrote the scaled spectrum, so Scale
    // had no effect.
    void testScaleAndShiftTogether()
    {
        beginTest ("scale and shift apply together (#87)");

        FrequencyShiftFFTProcessor shifter (kSize, kHalf, 0, kRate, makeBuffer());
        shifter.setScale (2.0f);
        shifter.setShift (static_cast<float> (kShift));

        const auto in = makeInput();
        PolarVector out (kHalf);
        shifter.spectral_process (in, out, kHalf);

        // bin i lands at 2i + 12
        for (int i = 0; 2 * i + 12 < kHalf; ++i)
            expectWithinAbsoluteError (out[2 * i + 12].m_mag, in[i].m_mag, sstest::kEpsilon);

        expectWithinAbsoluteError (out[13].m_mag, 0.f, sstest::kEpsilon);

        // below the shift, the scaled but unshifted spectrum remains
        for (int i = 0; i < 12; i += 2)
            expectWithinAbsoluteError (out[i].m_mag, in[i / 2].m_mag, sstest::kEpsilon);
        expectWithinAbsoluteError (out[1].m_mag, 0.f, sstest::kEpsilon);
    }

    void testScaleBelowOneWithShift()
    {
        beginTest ("a scale below 1 compresses the spectrum before shifting");

        FrequencyShiftFFTProcessor shifter (kSize, kHalf, 0, kRate, makeBuffer());
        shifter.setScale (0.5f);
        shifter.setShift (static_cast<float> (-kShift));

        const auto in = makeInput();
        PolarVector out (kHalf);
        shifter.spectral_process (in, out, kHalf);

        // bins 2k and 2k+1 both map to k - 12; the higher one is written last
        expectWithinAbsoluteError (out[0].m_mag, in[25].m_mag, sstest::kEpsilon);
        expectWithinAbsoluteError (out[10].m_mag, in[45].m_mag, sstest::kEpsilon);
        // above the shifted range, the scaled but unshifted spectrum remains
        expectWithinAbsoluteError (out[250].m_mag, in[501].m_mag, sstest::kEpsilon);
        expectWithinAbsoluteError (out[kHalf / 2].m_mag, 0.f, sstest::kEpsilon);
    }

    void testLargeScaleAndShiftStayInRange()
    {
        beginTest ("the largest scale and shift only write inside the spectrum");

        FrequencyShiftFFTProcessor shifter (kSize, kHalf, 0, kRate, makeBuffer());
        shifter.setScale (3.0f);
        shifter.setShift (3000.f);

        const auto in = makeInput();
        PolarVector out (kHalf);
        shifter.spectral_process (in, out, kHalf);
        expect (out.size() == (size_t) kHalf);

        shifter.setShift (-3000.f);
        shifter.spectral_process (in, out, kHalf);
        expect (out.size() == (size_t) kHalf);
    }

    // The original algorithm with a scale of 1: copy, then shift over the copy.
    static PolarVector originalShift (const PolarVector& in, int binShift)
    {
        PolarVector out (in);
        const int start = binShift > 0 ? 0 : -binShift;
        const int end = binShift > 0 ? kHalf - binShift : kHalf;
        for (int i = start; i < end; ++i)
            out[(size_t) (i + binShift)] = in[(size_t) i];
        return out;
    }

    void testShiftAloneSoundsAsBefore()
    {
        beginTest ("shift alone gives exactly the original output");

        const auto in = makeInput();
        for (float shift : { 100.f, -100.f, 1000.f, -2500.f })
        {
            FrequencyShiftFFTProcessor shifter (kSize, kHalf, 0, kRate, makeBuffer());
            shifter.setShift (shift);
            PolarVector out (kHalf);
            shifter.spectral_process (in, out, kHalf);

            const auto expected = originalShift (in, (int) (shift * kSize / kRate));
            for (int i = 0; i < kHalf; ++i)
            {
                expectEquals (out[(size_t) i].m_mag, expected[(size_t) i].m_mag);
                expectEquals (out[(size_t) i].m_phase, expected[(size_t) i].m_phase);
            }
        }
    }
};

static FrequencyShiftTests frequencyShiftTests;
