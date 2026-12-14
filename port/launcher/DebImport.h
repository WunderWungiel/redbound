#pragma once
#include <string>
#include <vector>

namespace redbound {

struct DebImportResult {
	DebImportResult() : ok(false), files(0), bytes(0), knownVersion(false) {}
	bool ok;
	std::string error;
	int files;
	long long bytes;
	std::string sha256;
	bool knownVersion;
};

// Called from the thread that runs importDeb.
class DebImportProgress {
public:
	virtual ~DebImportProgress() {}
	virtual void onFile(const std::string& relativePath, int filesSoFar) = 0;
	virtual void onBytes(long long done, long long total) { (void)done; (void)total; }
	virtual bool cancelled() { return false; }
};

// Streams opt/bounce/data/ out of the .deb into destDir/data. The files go to
// destDir + ".partial" first and replace destDir/data only once the import
// succeeded; on a failure or cancel destDir is left as it was. Other files in
// destDir (config.ini, the log, scores) are kept. A cancel gives the error
// "cancelled".
DebImportResult importDeb(const std::string& debPath, const std::string& destDir, DebImportProgress* progress = 0);

// importDeb in two steps, so the caller can ask before replacing anything.
// extractDeb leaves the checked files in destDir + ".partial" and does not
// touch destDir (on a failure or cancel the partial folder is removed).
// commitDebImport then replaces destDir/data with them; discardDebImport
// throws them away.
DebImportResult extractDeb(const std::string& debPath, const std::string& destDir, DebImportProgress* progress = 0);
bool commitDebImport(const std::string& destDir, std::string& error);
void discardDebImport(const std::string& destDir);

bool gameDataPresent(const std::string& destDir);

const std::vector<std::string>& supportedPackageHashes();

std::string defaultGameDir();

// *.deb files (case-insensitive) in debSearchDirs(), names containing "ounce"
// first, otherwise in search order.
std::vector<std::string> findDebCandidates();

}
