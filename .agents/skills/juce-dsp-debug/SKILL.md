---
name: juce-dsp-debug
description: Hunt memory bugs in the SpectralSuite DSP core (shared/ processors, PhaseBuffer, interactors). Use when output is silent, extreme, NaN, or crashy (including a host crash report pointing into a plugin), or when a resize/prepare/project-reload sequence is suspected. Workflow is ASan-first with production-faithful harnesses.
---

# JUCE DSP memory debugging

## 0. Start from the crash report

If a host crashed, read its report before theorising: macOS writes
`~/Library/Logs/DiagnosticReports/<Host>-<date>.ips` (a JSON header line, then a JSON
body with `threads`, `faultingThread` and `usedImages`). Decode the faulting thread's
frames and note which plugin image (AU or VST3, which path) they're in.

- `std::terminate` / `abort` under `JuceAU::Render` or the VST3 process call means an
  **uncaught C++ exception on the audio thread**, not a memory error. Look for
  throwing calls in the process path: bounds-checked `.at(` **and** `->at(` (search
  for both), `std::vector` resizes with a size that can go negative, `std::sto*`.
- `EXC_BAD_ACCESS` / `SIGSEGV` points at a memory error; go to the ASan harness.

## 1. Suspect shared state first, not the kernel

Per-plugin `spectral_process` kernels are usually innocent. The repeat offenders live in `shared/`:

- `PhaseBuffer::prevPhase` must **always be ≥ the largest `fftSize/2` in use**. Resizing is grow-only; `SpectralAudioProcessorInteractor::prepareToPlay` sizes it before the first block. Any change to the FFT lifecycle must preserve this invariant.
- `StandardFFTProcessor::m_offset` (STFT write cursor) must be valid for the *current* buffer sizes after any resize.
- `prepareToPlay` can run directly at a non-default FFT size (project load), in which case the plugin's `setFftSize` **early-returns** and per-processor resize code never runs. Always test this path, not just runtime switches.
- After `prepareToPlay`, every processor's FFT size and the interactor's hop size must match the requested FFT size. Hosts can prepare **again** at a different size with the processor bank already built; `SpectralAudioProcessorInteractor::prepareToPlay` rebuilds a bank built for another size, because `setNumOverlaps` would otherwise keep it and `setFftSize` sees no change. Plugin-side state sized from the FFT size (e.g. Bin Scrambler's index lists) goes out of step with stale processors: that crashed REAPER below the default size and silenced it above.

## 2. Build the ASan harness

Configure a separate build dir with sanitizers (never the release dir):

```bash
cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address -fno-omit-frame-pointer -g" \
  -DCMAKE_C_FLAGS="-fsanitize=address -fno-omit-frame-pointer -g" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address" [+ repo toolchain flags]
cmake --build build-asan --target SpectralSuiteTests
ASAN_OPTIONS=detect_leaks=0 ./build-asan/Tests/SpectralSuiteTests_artefacts/Debug/SpectralSuiteTests
```

On an SDK newer than CI's, apply the local toolchain workarounds in AGENTS.md (a
`-Wno-error` compiler wrapper, and `CPLUS_INCLUDE_PATH` if the toolchain lacks libc++
headers). Set the include path for **every** `cmake --build`, not only the configure:
a source change can trigger CMake's regenerate-during-build, which rebuilds `juceaide`,
and without it that fails with `'algorithm' file not found`.

For races between the audio, message and background threads, build a second tree the
same way with `-fsanitize=thread` and run the suite with `TSAN_OPTIONS=halt_on_error=0`;
the pass bar is zero `WARNING: ThreadSanitizer` lines. Check the binary really links
the TSan runtime (`otool -L`), or a clean run proves nothing.

Scratch build folders can be cleared between runs. Check each build's exit status
before trusting a test or pluginval result: a failed build leaves the old binary in
place, and the run then tests code you didn't change.

## 3. Write a production-faithful reproduction

- Drive the **real `*Interactor`** (`prepareToPlay` → `process` blocks → `setFftSize`), not the processor in isolation. Isolated `setFFTSize` calls skip the `setOffset` / buffer-sizing calls the interactor makes and can prove a bug that production never hits (or miss the real one).
- Cover both FFT styles: `DEFAULT` and PVOC (`usePvoc(true)`). The phase-vocoder path reads `prevPhase`; the default path does not.
- Cover the load path: `prepareToPlay` **directly at a non-default size** (e.g. 4096), not only runtime switches from 2048.
- Cover **both host orders** for a project reload, through the real `SpectralAudioPlugin` with saved state: `setStateInformation` → `prepareToPlay`, and `prepareToPlay` (default) → `setStateInformation` → `prepareToPlay` (REAPER does the second). `Tests/ProjectReloadTests.cpp` is the model. Interactor-only tests that prepare once at the restored size miss the second order.
- Assert the interactor's hop size equals `fftSize / overlaps` after the reload. Output-level checks alone (peak, non-silence) can pass while the processors run at the wrong size.
- The plugin owns its `DependencyFactory` (`new` it, keep a raw pointer for inspection); a stack-allocated factory is a test bug ASan reports as a bad free.
- Assert finiteness of output and buffer-size invariants, not exact samples.

Plugin UI state is a repeat offender too. A component that registers itself with the
parameters or the processor (a graph handing over a pointer, a listener) must
unregister in its destructor. Hosts restore state after the window has closed (project
load, preset change), and the parameters then call into the destroyed component. Test
it by creating the real component, destroying it, then calling `replaceState` with a
state that has the component's data in it; a state without that data skips the code
path and passes falsely.

## 4. Prove causality both directions

- Pre-fix code must **crash under ASan** with the exact overflow location (file:line, e.g. `PhaseVocoder.cpp:50` reading `prevPhase[n]`).
- Post-fix code must run **clean** (zero ASan errors, all tests pass).
- Revert *only* the fix and re-run: the exact overflow must return. If it doesn't, the test doesn't isolate the fix.
  Get the original code with `git show <base>:<path> > <path>` for the files you
  changed, not `git stash`: stash only goes back to your last commit, which may already
  contain part of the fix.
- Note: an OOB *read* manifests variably in release (silence vs +300 dB vs crash) depending on heap contents — don't require a specific symptom, require the ASan report.

## 5. Run pluginval on the built plugin

pluginval loads the AU or VST3 the way a host does: opening and closing the editor
while processing, sample rate and block size changes, and saving and restoring state.
It catches crashes the unit tests miss. CI pins v1.0.4 by SHA-256 (see
`.github/actions/validate-plugins`); use the same version locally:

```bash
pluginval --strictness-level 5 --validate-in-process <plugin.component|plugin.vst3>
```

Exit code 0 is a pass. An abort that doesn't reproduce every run is still a bug: run it
several times and on both formats before calling a crash fixed.

## 6. End-to-end confirmation (optional)

For user-facing proof, run the crash scenario in a scripted REAPER session, if a
REAPER scripting skill is available:
playback + rapid parameter toggling + FFT switching + save/reload, with no
crash/hang and a responsive API as the pass bar. The distant API cannot
always automate renders, so output sanity rests on the unit-test finiteness
assertions; leave an explicit manual-listen item in the local host-validation record
(`.vibe/testing/`, gitignored, because release test records aren't committed; historical
`Testing/*.md` files from earlier releases remain in the repo).
Unit+ASan proof is the acceptance bar; REAPER is corroboration.
