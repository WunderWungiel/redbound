// .deb import tests. Builds its own test packages with writeTestDeb (no
// dpkg-deb), so it runs on the desktop harness and needs nothing installed.
// Usage: test_deb_import [work dir]   (default: the current directory)
#include "../DebImport.h"
#include "../Paths.h"
#include "../Sha256.h"
#include "../../../tests/support/MakeDeb.h"
#include <cstdio>
#include <cstdlib>
#include <string>
#include <sys/stat.h>
#include <utility>
#include <vector>
using namespace redbound;
static int g_checks = 0, g_fail = 0;
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

typedef std::vector<std::pair<std::string, std::string> > Files;

static bool exists(const std::string& p) {
	struct stat st;
	return stat(p.c_str(), &st) == 0;
}

static bool readFile(const std::string& p, std::string& out) {
	FILE* f = fopen(p.c_str(), "rb");
	if (!f) return false;
	out.clear();
	char buf[4096];
	size_t n;
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
	fclose(f);
	return true;
}

static bool writeFile(const std::string& p, const std::string& data) {
	FILE* f = fopen(p.c_str(), "wb");
	if (!f) return false;
	const bool ok = data.empty() || fwrite(data.data(), 1, data.size(), f) == data.size();
	return fclose(f) == 0 && ok;
}

static const char* kLongDir = "opt/bounce/data/resources/a_folder_with_a_name_long_enough_to_exceed_the_one_hundred_character_tar_limit";

static Files gameFiles() {
	Files files;
	files.push_back(std::make_pair(std::string("opt/bounce/data/bundles/original/level01.hgr"), std::string("level\n")));
	files.push_back(std::make_pair(std::string("opt/bounce/data/resources/models/bounce.hgr"), std::string("model\n")));
	files.push_back(std::make_pair(std::string("opt/bounce/data/resources/images/MENU.dat"), std::string("menu\n")));
	files.push_back(std::make_pair(std::string(kLongDir) + "/file_with_an_equally_long_name.pvr", std::string("long\n")));
	files.push_back(std::make_pair(std::string("opt/bounce/bin/bounce"), std::string("binary\n")));
	return files;
}

class Recorder : public DebImportProgress {
public:
	explicit Recorder(int cancelAfter) : cancelAfter_(cancelAfter), lastDone_(-1), lastTotal_(-1) {}
	virtual void onFile(const std::string&, int filesSoFar) { calls_.push_back(filesSoFar); }
	virtual void onBytes(long long done, long long total) { lastDone_ = done; lastTotal_ = total; }
	virtual bool cancelled() { return cancelAfter_ > 0 && (int)calls_.size() >= cancelAfter_; }
	std::vector<int> calls_;
	int cancelAfter_;
	long long lastDone_, lastTotal_;
};

int main(int argc, char** argv) {
	const std::string work = std::string(argc > 1 ? argv[1] : ".") + "/debtest";
	removeDirectoryTree(work);
	makeDirectories(work);
	if (!exists(work)) { printf("could not create %s\n", work.c_str()); return 1; }

	printf("sha256 matches the standard test vectors\n");
	CHECK(sha256Hex((const unsigned char*)"abc", 3) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
	CHECK(sha256Hex((const unsigned char*)"", 0) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
	const std::string million(1000000, 'a');
	CHECK(sha256Hex((const unsigned char*)million.data(), million.size()) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");

	printf("incremental_sha256_matches_one_shot\n");
	{
		Sha256 h;
		for (size_t i = 0; i < million.size(); i += 997) h.update(million.data() + i, i + 997 <= million.size() ? 997 : million.size() - i);
		CHECK(h.hexDigest() == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
		Sha256 e;
		CHECK(e.hexDigest() == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
	}

	printf("imports opt/bounce/data from a .deb with data.tar.gz\n");
	const std::string deb = work + "/bounce.deb";
	CHECK(writeTestDeb(deb, gameFiles()));
	{
		Recorder rec(0);
		DebImportResult r = importDeb(deb, work + "/game", &rec);
		CHECK(r.ok);
		if (!r.ok) printf("  error: %s\n", r.error.c_str());
		CHECK(r.files == 4);
		CHECK(gameDataPresent(work + "/game"));
		CHECK(r.sha256.size() == 64 && !r.knownVersion);
		std::string whole;
		CHECK(readFile(deb, whole) && r.sha256 == sha256Hex((const unsigned char*)whole.data(), whole.size()));
		std::string body;
		CHECK(readFile(work + "/game/data/resources/a_folder_with_a_name_long_enough_to_exceed_the_one_hundred_character_tar_limit/file_with_an_equally_long_name.pvr", body) && body == "long\n");
		CHECK(readFile(work + "/game/data/bundles/original/level01.hgr", body) && body == "level\n");
		CHECK(!exists(work + "/game/bin/bounce") && !exists(work + "/game/bin"));
		CHECK(!exists(work + "/game.partial"));

		printf("progress_reports_every_file\n");
		CHECK(rec.calls_.size() == 4);
		for (size_t i = 0; i < rec.calls_.size(); ++i) CHECK(rec.calls_[i] == (int)i + 1);
		CHECK(rec.lastTotal_ == (long long)whole.size() && rec.lastDone_ == rec.lastTotal_);
	}

	printf("re-import replaces data/ and keeps other files in the destination\n");
	{
		CHECK(writeFile(work + "/game/config.ini", "x=1\n"));
		CHECK(writeFile(work + "/game/data/stale.txt", "old\n"));
		DebImportResult r = importDeb(deb, work + "/game", 0);
		CHECK(r.ok);
		CHECK(exists(work + "/game/config.ini"));
		CHECK(!exists(work + "/game/data/stale.txt"));
		CHECK(gameDataPresent(work + "/game"));
	}

	printf("large_member_streams\n");
	{
		std::string big(6 * 1024 * 1024, '\0');
		for (size_t i = 0; i < big.size(); ++i) big[i] = (char)(i * 31 % 251);
		Files files = gameFiles();
		files.push_back(std::make_pair(std::string("opt/bounce/data/resources/models/big.bin"), big));
		const std::string bigDeb = work + "/big.deb";
		CHECK(writeTestDeb(bigDeb, files));
		DebImportResult r = importDeb(bigDeb, work + "/big", 0);
		CHECK(r.ok);
		if (!r.ok) printf("  error: %s\n", r.error.c_str());
		CHECK(r.files == 5);
		std::string body;
		CHECK(readFile(work + "/big/data/resources/models/big.bin", body) && body == big);

		printf("truncated_deb_fails_cleanly\n");
		std::string whole;
		CHECK(readFile(bigDeb, whole));
		const std::string cutDeb = work + "/cut.deb";
		CHECK(writeFile(cutDeb, whole.substr(0, whole.size() * 6 / 10)));
		const std::string cutDest = work + "/cut";
		DebImportResult c = importDeb(cutDeb, cutDest, 0);
		CHECK(!c.ok && !c.error.empty());
		printf("  error: %s\n", c.error.c_str());
		CHECK(!gameDataPresent(cutDest));
		CHECK(!exists(cutDest));
		CHECK(!exists(cutDest + ".partial"));
	}

	printf("cancel_stops_import\n");
	{
		Recorder rec(2);
		const std::string dest = work + "/cancel";
		DebImportResult r = importDeb(deb, dest, &rec);
		CHECK(!r.ok && r.error == "cancelled");
		CHECK(rec.calls_.size() == 2);
		CHECK(!exists(dest));
		CHECK(!exists(dest + ".partial"));
	}

	printf("staged import keeps the old data until committed, and discard keeps it\n");
	{
		const std::string dest = work + "/staged";
		CHECK(importDeb(deb, dest, 0).ok);
		CHECK(writeFile(dest + "/data/old.txt", "old\n"));
		DebImportResult r = extractDeb(deb, dest, 0);
		CHECK(r.ok);
		CHECK(exists(dest + "/data/old.txt"));
		CHECK(gameDataPresent(dest + ".partial"));
		discardDebImport(dest);
		CHECK(!exists(dest + ".partial"));
		CHECK(exists(dest + "/data/old.txt") && gameDataPresent(dest));

		CHECK(extractDeb(deb, dest, 0).ok);
		std::string error;
		CHECK(commitDebImport(dest, error));
		CHECK(error.empty());
		CHECK(!exists(dest + "/data/old.txt") && gameDataPresent(dest));
		CHECK(!exists(dest + ".partial"));

		std::string missing;
		CHECK(!commitDebImport(dest, missing) && !missing.empty());
		CHECK(gameDataPresent(dest));
	}

	printf("rejects non-.deb files and packages without the game\n");
	{
		DebImportResult r = importDeb(work + "/game/data/bundles/original/level01.hgr", work + "/x", 0);
		CHECK(!r.ok && !r.error.empty() && !exists(work + "/x"));
		CHECK(!importDeb(work + "/missing.deb", work + "/x", 0).ok);
		Files files;
		files.push_back(std::make_pair(std::string("opt/bounce/data/bundles/original/level01.hgr"), std::string("level\n")));
		files.push_back(std::make_pair(std::string("opt/bounce/bin/bounce"), std::string("binary\n")));
		CHECK(writeTestDeb(work + "/other.deb", files));
		DebImportResult r2 = importDeb(work + "/other.deb", work + "/other", 0);
		CHECK(!r2.ok && !r2.error.empty());
		CHECK(!exists(work + "/other"));
	}

	removeDirectoryTree(work);
	printf("%d checks, %d failures\n", g_checks, g_fail);
	return g_fail ? 1 : 0;
}
