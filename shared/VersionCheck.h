#pragma once

#include "JuceHeader.h"
#include "VersionInfo.h"

#include <optional>

// The published-version file read by the in-app update check. Every installed
// plugin downloads it, so parsing rejects anything malformed instead of
// trusting it.
struct PublishedVersion {
    String versionName;
    int code;
    String releaseUrl;
    StringArray releaseNotes;
};

// Returns nothing unless "version" and "release_url" are non-empty strings and
// "code" is an integer. A missing or non-list "release_notes" means no notes;
// notes that are not strings are skipped.
std::optional<PublishedVersion> parsePublishedVersion(const String& json);

class VersionCheckThread : public Thread {
public:
	class Listener {
	public:
		virtual void onNewVersionAvailable(VersionInfo* versionInfo) = 0;
        virtual ~Listener(){}
	};

	VersionCheckThread(int currentVersionCode, String versionCheckUrl) : Thread("versionCheckThread", 0),  m_currentVersionCode(currentVersionCode), m_versionCheckUrl(versionCheckUrl), m_listener(nullptr) {}

	// Message thread only. A listener must be cleared before it is destroyed:
	// a result can be queued for delivery after the check finishes.
	void setListener(Listener* listener) { m_listener = listener; }
	void clearListener(Listener* listener) { if (m_listener == listener) { m_listener = nullptr; } }

	void run() override;

	// Parses a downloaded file and, if it names a newer version, queues the
	// listener notification on the message thread.
	void handleResponse(const String& json);

private:
	const int m_currentVersionCode;
	const String m_versionCheckUrl;
	Listener* m_listener;

	JUCE_DECLARE_WEAK_REFERENCEABLE(VersionCheckThread)
};
