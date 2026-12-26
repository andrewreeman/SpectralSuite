#include <JuceHeader.h>
#include "TestSupport.h"

#include "shared/VersionCheck.h"

// The update check reads a file published on the website, so these tests cover
// malformed files and delivery after the listener or checker is gone.
class VersionCheckTests : public UnitTest
{
public:
    VersionCheckTests() : UnitTest ("Version check", "SpectralSuite") {}

    void runTest() override
    {
        testValidFile();
        testReleaseNotes();
        testRejectsInvalidFiles();
        testNotifiesOnlyForNewerVersions();
        testListenerClearedBeforeDelivery();
        testCheckerDestroyedBeforeDelivery();
    }

private:
    static constexpr int kCurrentCode = 20;

    struct CountingListener : VersionCheckThread::Listener
    {
        void onNewVersionAvailable (VersionInfo* info) override
        {
            ++calls;
            lastVersion = info->getVersionName();
            lastUrl = info->getDownloadUrl();
            lastNotes = info->getReleaseNotes();
        }

        int calls = 0;
        String lastVersion, lastUrl;
        StringArray lastNotes;
    };

    static String file (const String& code, const String& notes = R"(["Fixed a crash"])")
    {
        return R"({"version":"2.3.1","code":)" + code
             + R"(,"release_url":"https://example.com/release","release_notes":)" + notes + "}";
    }

    static void deliverQueuedMessages()
    {
        MessageManager::getInstance()->runDispatchLoopUntil (100);
    }

    void testValidFile()
    {
        beginTest ("a valid file is parsed");

        const auto parsed = parsePublishedVersion (file ("21"));
        expect (parsed.has_value());
        if (! parsed.has_value()) return;

        expectEquals (parsed->versionName, String ("2.3.1"));
        expectEquals (parsed->code, 21);
        expectEquals (parsed->releaseUrl, String ("https://example.com/release"));
        expectEquals (parsed->releaseNotes.size(), 1);
        expectEquals (parsed->releaseNotes[0], String ("Fixed a crash"));
    }

    void testReleaseNotes()
    {
        beginTest ("release notes are optional and only strings are kept");

        const auto missing = parsePublishedVersion (R"({"version":"2.3.1","code":21,"release_url":"https://example.com"})");
        expect (missing.has_value() && missing->releaseNotes.isEmpty(), "missing notes");

        const auto asString = parsePublishedVersion (file ("21", R"("not a list")"));
        expect (asString.has_value() && asString->releaseNotes.isEmpty(), "notes given as a string");

        const auto asNull = parsePublishedVersion (file ("21", "null"));
        expect (asNull.has_value() && asNull->releaseNotes.isEmpty(), "notes given as null");

        const auto mixed = parsePublishedVersion (file ("21", R"(["one", 2, null, {"a":1}, "two"])"));
        expect (mixed.has_value() && mixed->releaseNotes == StringArray ("one", "two"), "non-string notes skipped");
    }

    void testRejectsInvalidFiles()
    {
        beginTest ("malformed files are rejected");

        const std::pair<const char*, String> invalid[] = {
            { "not JSON",            "<html>404</html>" },
            { "empty",               "" },
            { "a list",              "[1, 2]" },
            { "missing code",        R"({"version":"2.3.1","release_url":"https://example.com"})" },
            { "code as a string",    file (R"("21")") },
            { "code as a float",     file ("21.5") },
            { "code negative",       file ("-1") },
            { "code too large",      file ("99999999999") },
            { "code as null",        file ("null") },
            { "missing version",     R"({"code":21,"release_url":"https://example.com"})" },
            { "empty version",       R"({"version":"","code":21,"release_url":"https://example.com"})" },
            { "version as a number", R"({"version":231,"code":21,"release_url":"https://example.com"})" },
            { "missing release_url", R"({"version":"2.3.1","code":21})" },
            { "empty release_url",   R"({"version":"2.3.1","code":21,"release_url":""})" },
        };

        for (const auto& [name, json] : invalid)
            expect (! parsePublishedVersion (json).has_value(), name);
    }

    void testNotifiesOnlyForNewerVersions()
    {
        beginTest ("the listener is told only about a newer version");

        for (const auto& [code, expectedCalls] : { std::pair { 19, 0 }, std::pair { 20, 0 }, std::pair { 21, 1 } })
        {
            VersionCheckThread checker (kCurrentCode, {});
            CountingListener listener;
            checker.setListener (&listener);

            checker.handleResponse (file (String (code)));
            deliverQueuedMessages();

            expectEquals (listener.calls, expectedCalls, "code " + String (code));
            checker.clearListener (&listener);
        }

        VersionCheckThread checker (kCurrentCode, {});
        CountingListener listener;
        checker.setListener (&listener);
        checker.handleResponse (file ("21"));
        deliverQueuedMessages();
        expectEquals (listener.lastVersion, String ("2.3.1"));
        expectEquals (listener.lastUrl, String ("https://example.com/release"));
        expect (listener.lastNotes == StringArray ("Fixed a crash"));
        checker.clearListener (&listener);

        CountingListener invalidListener;
        checker.setListener (&invalidListener);
        checker.handleResponse ("<html>404</html>");
        deliverQueuedMessages();
        expectEquals (invalidListener.calls, 0, "invalid file");
        checker.clearListener (&invalidListener);
    }

    // #117: an editor closed while the update message was queued was called after
    // it had been destroyed.
    void testListenerClearedBeforeDelivery()
    {
        beginTest ("a listener cleared before delivery is not called (#117)");

        VersionCheckThread checker (kCurrentCode, {});
        auto listener = std::make_unique<CountingListener>();
        checker.setListener (listener.get());

        checker.handleResponse (file ("21"));
        checker.clearListener (listener.get());
        listener.reset();

        deliverQueuedMessages(); // must not touch the destroyed listener

        CountingListener other;
        checker.setListener (&other);
        checker.clearListener (listener.get());
        expect (other.calls == 0, "clearing a different listener leaves the current one");
        checker.handleResponse (file ("21"));
        deliverQueuedMessages();
        expectEquals (other.calls, 1);
        checker.clearListener (&other);
    }

    void testCheckerDestroyedBeforeDelivery()
    {
        beginTest ("a checker destroyed before delivery sends nothing");

        CountingListener listener;
        {
            VersionCheckThread checker (kCurrentCode, {});
            checker.setListener (&listener);
            checker.handleResponse (file ("21"));
        }

        deliverQueuedMessages();
        expectEquals (listener.calls, 0);
    }
};

static VersionCheckTests versionCheckTests;
