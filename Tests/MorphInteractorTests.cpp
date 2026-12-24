#include <JuceHeader.h>
#include "TestSupport.h"

#include "Morph/Source/MorphInteractor.h"
#include "Morph/Source/MorphPluginParameters.h"
#include "Morph/Source/MorphSlider.h"

#include <atomic>
#include <thread>

// Drives the real MorphInteractor the way the plugin does: the graph sends new
// control points from the message thread while audio is processed.
class MorphInteractorTests : public UnitTest
{
public:
    MorphInteractorTests() : UnitTest ("Morph interactor", "SpectralSuite") {}

    void runTest() override
    {
        testMapping();
        testTopOfGraphStaysInRange();
        testSmallFftSizeConverts();
        testControlPointsChangedDuringProcessing();
        testStateRestoredAfterGraphClosed();
    }

private:
    static constexpr int kSampleRate = 48000;
    static constexpr int kChannels = 2;
    static constexpr int kResolution = 128; // values per graph from SplineHelper

    struct Harness
    {
        explicit Harness (int fftSize)
            : params (std::make_shared<MorphPluginParameters> (&processor)),
              interactor (4, params)
        {
            interactor.prepareToPlay (fftSize, kSampleRate, kChannels);
            const auto hop = (size_t) interactor.getHopSize();
            input.assign ((size_t) kChannels, std::vector<float> (hop));
            output.assign ((size_t) kChannels, std::vector<float> (hop));
        }

        void processHops (int count)
        {
            for (int h = 0; h < count; ++h)
            {
                for (auto& channel : input)
                    for (size_t i = 0; i < channel.size(); ++i)
                        channel[i] = 0.5f * std::sin (0.07f * (float) (sample + (int) i));
                sample += (int) input[0].size();

                for (auto& channel : output)
                    std::fill (channel.begin(), channel.end(), 0.f);
                interactor.process (&input, &output);
            }
        }

        sstest::MockProcessor processor;
        std::shared_ptr<MorphPluginParameters> params;
        MorphInteractor interactor;
        std::vector<std::vector<float>> input, output;
        int sample = 0;
    };

    static Array<float> constantGraph (float value, int size = kResolution)
    {
        Array<float> points;
        for (int i = 0; i < size; ++i)
            points.add (value);
        return points;
    }

    static Array<float> rampGraph (int size = kResolution)
    {
        Array<float> points;
        for (int i = 0; i < size; ++i)
            points.add ((float) i / (float) (size - 1));
        return points;
    }

    void testMapping()
    {
        beginTest ("control points map to one in-range bin per bin");

        for (int bins : { 64, 128, 256, 1024 })
            for (int count : { 2, 64, kResolution, 300 })
            {
                const auto map = MorphInteractor::mapControlPoints (rampGraph (count), bins);
                bool inRange = map.size() == bins;
                for (int bin : map)
                    inRange = inRange && bin >= 0 && bin < bins;
                expect (inRange, String (count) + " points, " + String (bins) + " bins");
            }

        const auto identity = MorphInteractor::mapControlPoints (rampGraph (256), 256);
        expectEquals (identity.getFirst(), 0);
        expectEquals (identity.getLast(), 255, "the top of the graph maps to the last bin");

        expect (MorphInteractor::mapControlPoints ({}, 256).isEmpty(), "no points");
        expect (MorphInteractor::mapControlPoints (rampGraph(), 0).isEmpty(), "no bins");
    }

    void testTopOfGraphStaysInRange()
    {
        beginTest ("a graph point at the top maps inside the spectrum");

        for (int fftSize : { 256, 512, 2048 })
        {
            Harness harness (fftSize);
            harness.interactor.controlPointsChanged (constantGraph (1.f));
            harness.processHops (16);
            harness.interactor.controlPointsChanged (rampGraph());
            harness.processHops (16);
            expect (sstest::allFinite (harness.output), "fft " + String (fftSize));
        }
    }

    void testSmallFftSizeConverts()
    {
        beginTest ("control points convert at FFT sizes with fewer bins than graph values");

        std::atomic<bool> finished { false };
        std::thread worker ([&finished]
        {
            Harness harness (128);
            harness.interactor.controlPointsChanged (rampGraph());
            harness.processHops (16);
            finished = true;
        });

        for (int waited = 0; waited < 5000 && ! finished; waited += 10)
            Thread::sleep (10);

        expect (finished, "converting the graph for FFT size 128 did not finish");
        if (finished)
            worker.join();
        else
            worker.detach(); // stuck in the conversion; nothing else can be done
    }

    void testControlPointsChangedDuringProcessing()
    {
        beginTest ("the graph can change while audio is processed");

        Harness harness (1024);
        harness.interactor.controlPointsChanged (rampGraph());

        std::atomic<bool> stop { false };
        std::thread audio ([&]
        {
            while (! stop)
                harness.processHops (1);
        });

        Random random (1);
        for (int i = 0; i < 3000; ++i)
        {
            Array<float> points;
            const int size = 2 + random.nextInt (kResolution * 2);
            for (int p = 0; p < size; ++p)
                points.add (random.nextFloat());
            harness.interactor.controlPointsChanged (points);
        }

        stop = true;
        audio.join();
        expect (sstest::allFinite (harness.output));
    }

    static ValueTree stateWithGraph()
    {
        ValueTree state ("MorphState");
        ValueTree pointTree ("pointTree");
        pointTree.setProperty ("ylimit", 100, nullptr);
        for (auto [x, y] : { std::pair { 0, 100 }, std::pair { 50, 20 }, std::pair { 100, 0 } })
        {
            ValueTree point ("point");
            point.setProperty ("x", x, nullptr);
            point.setProperty ("y", y, nullptr);
            pointTree.appendChild (point, nullptr);
        }
        state.appendChild (pointTree, nullptr);
        return state;
    }

    void testStateRestoredAfterGraphClosed()
    {
        beginTest ("state can be restored after the Morph window is closed");

        // The graph registered itself with the parameters and was not cleared when
        // the window closed, so restoring state called into the destroyed graph.

        Harness harness (1024);
        auto graph = std::make_unique<MorphSlider> (harness.params, Colours::black, 20);
        graph->setSize (300, 120);
        harness.params->replaceState (stateWithGraph());
        graph.reset(); // window closed

        // A project load or preset change after the window has gone.
        harness.params->replaceState (stateWithGraph());
        harness.params->triggerControlPointsChanged();
        harness.processHops (8);
        expect (sstest::allFinite (harness.output));
    }
};

static MorphInteractorTests morphInteractorTests;
