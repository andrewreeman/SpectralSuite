#include "VersionCheck.h"

std::optional<PublishedVersion> parsePublishedVersion(const String& json)
{
	var parsed;
	if (JSON::parse(json, parsed).failed() || !parsed.isObject()) { return std::nullopt; }

	const var version = parsed.getProperty("version", var());
	const var code = parsed.getProperty("code", var());
	const var releaseUrl = parsed.getProperty("release_url", var());

	if (!version.isString() || version.toString().isEmpty()) { return std::nullopt; }
	if (!(code.isInt() || code.isInt64())) { return std::nullopt; }
	if (!releaseUrl.isString() || releaseUrl.toString().isEmpty()) { return std::nullopt; }

	const auto code64 = static_cast<int64>(code);
	if (code64 < 0 || code64 > std::numeric_limits<int>::max()) { return std::nullopt; }

	StringArray releaseNotes;
	if (const auto* notes = parsed.getProperty("release_notes", var()).getArray()) {
		for (const auto& note : *notes) {
			if (note.isString()) { releaseNotes.add(note.toString()); }
		}
	}

	return PublishedVersion { version.toString(), static_cast<int>(code64), releaseUrl.toString(), releaseNotes };
}

void VersionCheckThread::run()
{
    std::unique_ptr<InputStream> urlInput(URLInputSource(m_versionCheckUrl).createInputStream());
    if (urlInput == nullptr) { return; }

	const String jsonString = urlInput->readString();
    if (threadShouldExit()) { return; }

	handleResponse(jsonString);
}

void VersionCheckThread::handleResponse(const String& json)
{
	const auto published = parsePublishedVersion(json);
	if (!published.has_value()) {
		DBG("Invalid published version file");
		return;
	}

	if (published->code <= m_currentVersionCode) { return; }

	// The listener is read when the message is delivered, not now: the editor
	// can be closed, and this object destroyed, while the message is queued.
	WeakReference<VersionCheckThread> self(this);
	MessageManager::callAsync([self, info = *published]() {
		auto* thread = self.get();
		if (thread == nullptr || thread->m_listener == nullptr) { return; }

		VersionInfo versionInfo(info.versionName, info.releaseNotes, info.releaseUrl);
		thread->m_listener->onNewVersionAvailable(&versionInfo);
	});
}
