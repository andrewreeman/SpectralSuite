---
name: spectral-suite-fix
description: Fix a Spectral Suite bug or make a small change end to end - branch from develop, write a regression test that fails on the original code, fix, prove it under sanitizers, build the plugin with full warnings, run pluginval, and take it through review, PR and CI to merge. Use when the user asks to fix an issue ("fix #87", "Morph crashes when..."), make a change to a plugin, or work through the fixes planned for the next version. For hunting the cause of a crash or memory error, use juce-dsp-debug first; for publishing, use spectral-suite-release.
---

# Fixing Spectral Suite

One fix per branch and per PR, into `develop`. Fixes found while testing a release go
into `release/X.Y.Z` instead (see `spectral-suite-release`). AGENTS.md has the build,
test and convention details; this is the order to do things in.

## 1. Understand it before changing it

- Read the issue and any linked user reports. Note which plugins, formats, hosts and
  OS versions are affected.
- Find the cause in the code and say it in one or two sentences before writing a
  fix. For crashes, memory errors, silence or extreme output, use `juce-dsp-debug`.
- **If the fix changes the sound**, say which settings will sound different and ask
  the user before going ahead. Users rely on the existing artefacts (see the sound
  rule in AGENTS.md). Prefer a fix that leaves every unaffected setting
  bit-identical.

## 2. Branch and test first

```bash
git fetch origin
git switch -c fix/<issue>-<short-name> origin/develop
```

- Add or extend a `juce::UnitTest` in `Tests/` that encodes the bug. Name the test
  method after the behaviour; the issue number goes only on that method's comment
  or test name, never on a file or class (AGENTS.md conventions).
- Drive the real interactor or plugin where the bug lives there, not just the kernel.
- New sources the test needs go in `Tests/CMakeLists.txt`.
- For DSP changes, also add a test that compares the settings the fix must *not*
  change, bin for bin, with the original algorithm.

## 3. Prove the test catches the bug

Build and run the suite against the **original** code, and check that the new test
fails and nothing else does:

```bash
git show origin/develop:<path> > <path>    # for each changed source file
cmake --build <build> --target SpectralSuiteTests && <test binary>
git checkout -- <path>                     # back to your fix
```

Don't use `git stash` for this: it only goes back to your last commit. Report which
tests fail on the original; if the new test passes there, it doesn't test the fix.

## 4. Check the fix

- Full suite under AddressSanitizer, and under ThreadSanitizer when threads are
  involved (`juce-dsp-debug` has the setup).
- Build the changed plugin with the full warning set: `cmake --build <build> --target
  <Target>_All`. No new warnings in repo code; JUCE's own may need the AGENTS.md
  local workaround.
- pluginval at strictness 5 on the built AU and VST3 (`juce-dsp-debug` §5).
- **Check every build's exit status** before trusting the results that follow it.

## 5. Let the user try it (when it's audible or host-specific)

For a change the user should hear or see in a DAW, offer a local build before
pushing. The installed suite is root-owned in `/Library/Audio/Plug-Ins`, so write a
small install script that backs up the installed copy and a restore script, and let
the user run them (they need `sudo`). Keep the build and backup outside the scratch
folder, which can be cleared. `Testing/make-test-loop.py` writes a fixed test loop
for listening.

## 6. Review, PR, CI, merge

1. Commit with a message that says what was wrong and what changed for users. End it
   with the attribution line the session gives.
2. Ask the user to review the commit (for example in tuicr), and wait for their
   approval before pushing.
3. Push and open a PR into `develop`: what users notice, the cause, the tests, and
   how it was checked.
4. CI takes about an hour (see `spectral-suite-release` §3 for the optional Apple
   Silicon checks and capacity cancellations). Poll in the background rather than
   `gh run watch`.
5. Merge only when the user says so, with a merge commit (`gh pr merge --merge`).
   Merging into `develop` doesn't close the issue; it's closed when the release ships.
