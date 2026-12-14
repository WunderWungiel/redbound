#include "DebImport.h"
#include "Paths.h"
#include "Sha256.h"
#include "../../third_party/zlib/zlib.h"
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

namespace redbound {

namespace {

const size_t kChunk = 64 * 1024;
const long long kMaxLongName = 4096;
const char* const kRoot = "opt/bounce/data/";
const char* const kIncomplete = "The package is incomplete or damaged.";

bool isDir(const std::string& p) {
	struct stat st;
	return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

std::string cstr(const char* p, size_t n) {
	size_t len = 0;
	while (len < n && p[len]) ++len;
	return std::string(p, len);
}

long long octal(const char* p, size_t n) {
	long long v = 0;
	size_t i = 0;
	while (i < n && p[i] == ' ') ++i;
	for (; i < n && p[i] >= '0' && p[i] <= '7'; ++i) v = v * 8 + (p[i] - '0');
	return v;
}

bool tarChecksumOk(const unsigned char* h) {
	long long sum = 0;
	for (int i = 0; i < 512; ++i) sum += (i >= 148 && i < 156) ? ' ' : h[i];
	return sum == octal((const char*)h + 148, 8);
}

bool isCancelled(DebImportProgress* progress, DebImportResult& res) {
	if (progress && progress->cancelled()) {
		res.error = "cancelled";
		return true;
	}
	return false;
}

// The .deb, read front to back; every byte read is hashed, skipped members too.
class DebReader {
public:
	DebReader(FILE* f, long long size, DebImportProgress* progress) : f_(f), size_(size), done_(0), progress_(progress) {}
	size_t read(unsigned char* buf, size_t n) {
		const size_t got = fread(buf, 1, n, f_);
		hash_.update(buf, got);
		done_ += (long long)got;
		if (progress_) progress_->onBytes(done_, size_);
		return got;
	}
	long long remaining() const { return size_ - done_; }
	std::string hexDigest() { return hash_.hexDigest(); }

private:
	FILE* f_;
	long long size_, done_;
	DebImportProgress* progress_;
	Sha256 hash_;
};

// Parses a tar stream fed in chunks of any size (header, GNU long name,
// file body, padding) and writes the files under opt/bounce/data/ to
// outDir/data/...; everything else is skipped.
class TarExtractor {
public:
	TarExtractor(const std::string& outDir, DebImportResult& res, DebImportProgress* progress)
	    : outDir_(outDir), res_(res), progress_(progress), state_(Header), have_(0), left_(0), pad_(0), size_(0), file_(0), finished_(false) {}
	~TarExtractor() { closeFile(); }

	// False on an error (res_.error is set) or a cancel.
	bool feed(const unsigned char* p, size_t n) {
		while (n > 0 && !finished_) {
			size_t take = 0;
			switch (state_) {
			case Header:
				take = n < 512 - have_ ? n : 512 - have_;
				memcpy(header_ + have_, p, take);
				have_ += take;
				if (have_ == 512) {
					have_ = 0;
					if (!startEntry()) return false;
				}
				break;
			case LongName:
				take = n < (size_t)left_ ? n : (size_t)left_;
				longName_.append((const char*)p, take);
				left_ -= (long long)take;
				if (left_ == 0) {
					longName_ = cstr(longName_.data(), longName_.size());
					state_ = pad_ ? Padding : Header;
				}
				break;
			case Body:
				take = n < (size_t)left_ ? n : (size_t)left_;
				if (file_ && fwrite(p, 1, take, file_) != take) return writeFailed();
				left_ -= (long long)take;
				if (left_ == 0 && !endFile()) return false;
				break;
			case Padding:
				take = n < (size_t)pad_ ? n : (size_t)pad_;
				pad_ -= (long long)take;
				if (pad_ == 0) state_ = Header;
				break;
			}
			p += take;
			n -= take;
		}
		return true;
	}

	// True once the end-of-archive block was seen, or the stream stopped
	// exactly between two entries.
	bool complete() const { return finished_ || (state_ == Header && have_ == 0); }

private:
	enum State { Header, LongName, Body, Padding };

	bool startEntry() {
		if (header_[0] == 0) {
			finished_ = true;
			return true;
		}
		if (!tarChecksumOk(header_)) {
			res_.error = kIncomplete;
			return false;
		}
		const char* h = (const char*)header_;
		const char type = h[156];
		size_ = octal(h + 124, 12);
		left_ = size_;
		pad_ = (512 - size_ % 512) % 512;
		if (type == 'L') {
			if (size_ <= 0 || size_ > kMaxLongName) {
				res_.error = kIncomplete;
				return false;
			}
			longName_.clear();
			state_ = LongName;
			return true;
		}
		std::string name = cstr(h, 100);
		// POSIX ustar has a name prefix; GNU tar ("ustar  ") uses that space for other fields.
		if (memcmp(h + 257, "ustar\0", 6) == 0) {
			const std::string prefix = cstr(h + 345, 155);
			if (!prefix.empty()) name = prefix + "/" + name;
		}
		if (!longName_.empty()) {
			name = longName_;
			longName_.clear();
		}
		while (name.compare(0, 2, "./") == 0) name.erase(0, 2);
		const size_t rootLen = strlen(kRoot);
		const bool wanted = name.size() > rootLen && name.compare(0, rootLen, kRoot) == 0 &&
		                    name.find("..") == std::string::npos && name.find('\\') == std::string::npos;
		if (wanted) {
			std::string rel = name.substr(strlen("opt/bounce/"));
			if (type == '5') {
				while (!rel.empty() && rel[rel.size() - 1] == '/') rel.erase(rel.size() - 1);
				makeDirectories(outDir_ + "/" + rel);
			} else if ((type == '0' || type == 0) && rel[rel.size() - 1] != '/') {
				if (!openFile(rel)) return false;
			}
		}
		state_ = Body;
		if (left_ == 0) return endFile();
		return true;
	}

	bool openFile(const std::string& rel) {
		const std::string out = outDir_ + "/" + rel;
		const std::string parent = out.substr(0, out.find_last_of('/'));
		if (parent != lastDir_) {
			makeDirectories(parent);
			lastDir_ = parent;
		}
		path_ = out;
		rel_ = rel;
		file_ = fopen(out.c_str(), "wb");
		if (!file_) {
			res_.error = "Could not write " + out + ".";
			return false;
		}
		return true;
	}

	bool endFile() {
		state_ = pad_ ? Padding : Header;
		if (!file_) return true;
		const bool ok = fclose(file_) == 0;
		file_ = 0;
		if (!ok) return writeFailed();
		++res_.files;
		res_.bytes += size_;
		if (progress_) progress_->onFile(rel_, res_.files);
		return !isCancelled(progress_, res_);
	}

	bool writeFailed() {
		closeFile();
		res_.error = "Could not write " + path_ + " (is the drive full?).";
		return false;
	}

	void closeFile() {
		if (file_) fclose(file_);
		file_ = 0;
	}

	std::string outDir_;
	DebImportResult& res_;
	DebImportProgress* progress_;
	State state_;
	unsigned char header_[512];
	size_t have_;
	long long left_, pad_, size_;
	std::string longName_, lastDir_, path_, rel_;
	FILE* file_;
	bool finished_;
};

// Reads `size` bytes of one .deb member and feeds them through `tar`,
// inflating them first for data.tar.gz. Two 64 KB heap buffers.
bool extractMember(DebReader& in, long long size, bool gz, TarExtractor& tar, DebImportProgress* progress, DebImportResult& res) {
	unsigned char* inBuf = (unsigned char*)malloc(kChunk);
	unsigned char* outBuf = gz ? (unsigned char*)malloc(kChunk) : 0;
	if (!inBuf || (gz && !outBuf)) {
		free(inBuf);
		free(outBuf);
		res.error = "Not enough memory.";
		return false;
	}
	z_stream zs;
	memset(&zs, 0, sizeof(zs));
	bool ok = true, streamEnd = false;
	if (gz && inflateInit2(&zs, 16 + MAX_WBITS) != Z_OK) {
		res.error = "zlib could not be initialized.";
		gz = false;
		ok = false;
	}
	long long left = size;
	while (ok && left > 0) {
		if (isCancelled(progress, res)) {
			ok = false;
			break;
		}
		const size_t want = left < (long long)kChunk ? (size_t)left : kChunk;
		const size_t got = in.read(inBuf, want);
		left -= (long long)got;
		if (got < want) {
			res.error = kIncomplete;
			ok = false;
			break;
		}
		if (!gz) {
			ok = tar.feed(inBuf, got);
			continue;
		}
		if (streamEnd) continue;  // bytes after the gzip stream are only hashed
		zs.next_in = inBuf;
		zs.avail_in = (uInt)got;
		while (ok && zs.avail_in > 0 && !streamEnd) {
			zs.next_out = outBuf;
			zs.avail_out = (uInt)kChunk;
			const int r = inflate(&zs, Z_NO_FLUSH);
			if (r != Z_OK && r != Z_STREAM_END) {
				res.error = kIncomplete;
				ok = false;
				break;
			}
			streamEnd = r == Z_STREAM_END;
			ok = tar.feed(outBuf, kChunk - zs.avail_out);
		}
	}
	if (gz) inflateEnd(&zs);
	if (ok && gz && !streamEnd) {
		res.error = kIncomplete;
		ok = false;
	}
	if (ok && !tar.complete()) {
		res.error = kIncomplete;
		ok = false;
	}
	free(inBuf);
	free(outBuf);
	return ok;
}

bool skip(DebReader& in, long long n, DebImportResult& res) {
	unsigned char buf[4096];
	while (n > 0) {
		const size_t want = n < (long long)sizeof(buf) ? (size_t)n : sizeof(buf);
		if (in.read(buf, want) != want) {
			res.error = kIncomplete;
			return false;
		}
		n -= (long long)want;
	}
	return true;
}

// Reads the whole .deb, extracting data.tar(.gz) into outDir.
bool readDeb(FILE* f, long long fileSize, const std::string& outDir, DebImportProgress* progress, DebImportResult& res) {
	DebReader in(f, fileSize, progress);
	unsigned char magic[8];
	if (in.read(magic, 8) != 8 || memcmp(magic, "!<arch>\n", 8) != 0) {
		res.error = "The file is not a .deb package.";
		return false;
	}
	bool found = false;
	for (;;) {
		unsigned char hdr[60];
		const size_t got = in.read(hdr, 60);
		if (got == 0) break;
		if (got < 60 || hdr[58] != '`' || hdr[59] != '\n') {
			res.error = kIncomplete;
			return false;
		}
		std::string name = cstr((const char*)hdr, 16);
		while (!name.empty() && (name[name.size() - 1] == ' ' || name[name.size() - 1] == '/')) name.erase(name.size() - 1);
		const long long size = atoll(cstr((const char*)hdr + 48, 10).c_str());
		if (size < 0 || size > in.remaining()) {
			res.error = kIncomplete;
			return false;
		}
		if (!found && name.compare(0, 8, "data.tar") == 0) {
			if (name != "data.tar" && name != "data.tar.gz") {
				res.error = "Unsupported compression (" + name + "); expected data.tar.gz.";
				return false;
			}
			found = true;
			TarExtractor tar(outDir, res, progress);
			if (!extractMember(in, size, name == "data.tar.gz", tar, progress, res)) return false;
		} else if (!skip(in, size, res)) {
			return false;
		}
		if ((size & 1) && !skip(in, 1, res)) return false;
		if (isCancelled(progress, res)) return false;
	}
	if (!found) {
		res.error = "The package contains no data (data.tar).";
		return false;
	}
	res.sha256 = in.hexDigest();
	const std::vector<std::string>& known = supportedPackageHashes();
	for (size_t i = 0; i < known.size(); ++i) res.knownVersion = res.knownVersion || known[i] == res.sha256;
	return true;
}

}  // namespace

DebImportResult importDeb(const std::string& debPath, const std::string& destDir, DebImportProgress* progress) {
	DebImportResult res = extractDeb(debPath, destDir, progress);
	if (res.ok && !commitDebImport(destDir, res.error)) {
		res.ok = false;
		res.files = 0;
		res.bytes = 0;
	}
	return res;
}

bool commitDebImport(const std::string& destDir, std::string& error) {
	const std::string partial = destDir + ".partial";
	if (!gameDataPresent(partial)) {
		error = "No extracted data in " + partial + ".";
		return false;
	}
	makeDirectories(destDir);
	const std::string data = destDir + "/data";
	const bool ok = removeDirectoryTree(data) && rename((partial + "/data").c_str(), data.c_str()) == 0;
	if (!ok) error = "Could not move the imported data to " + data + ".";
	removeDirectoryTree(partial);
	return ok;
}

void discardDebImport(const std::string& destDir) {
	removeDirectoryTree(destDir + ".partial");
}

DebImportResult extractDeb(const std::string& debPath, const std::string& destDir, DebImportProgress* progress) {
	DebImportResult res;
	FILE* f = fopen(debPath.c_str(), "rb");
	if (!f) {
		res.error = "Could not read the file.";
		return res;
	}
	fseek(f, 0, SEEK_END);
	const long long size = (long long)ftell(f);
	fseek(f, 0, SEEK_SET);
	if (size < 0) {
		fclose(f);
		res.error = "Could not read the file.";
		return res;
	}
	const std::string partial = destDir + ".partial";
	removeDirectoryTree(partial);
	makeDirectories(partial);
	bool ok = isDir(partial);
	if (!ok) res.error = "Could not create the folder " + partial + ".";
	if (ok) ok = readDeb(f, size, partial, progress, res);
	fclose(f);
	if (ok && !gameDataPresent(partial)) {
		res.error = "The package does not look like Bounce Evolution (game data missing).";
		ok = false;
	}
	if (!ok) removeDirectoryTree(partial);
	res.ok = ok;
	if (!ok) {
		res.files = 0;
		res.bytes = 0;
	}
	return res;
}

const std::vector<std::string>& supportedPackageHashes() {
	static std::vector<std::string> hashes;
	if (hashes.empty()) hashes.push_back("09e0b3abc8c422ffaa3a2fca7e796749d6ad6797137b840d84e28938c6401ab4");
	return hashes;
}

bool gameDataPresent(const std::string& destDir) {
	static const char* const need[] = { "/data/bundles/original/level01.hgr", "/data/resources/models/bounce.hgr", "/data/resources/images/MENU.dat" };
	for (size_t i = 0; i < sizeof(need) / sizeof(need[0]); ++i) {
		struct stat st;
		if (stat((destDir + need[i]).c_str(), &st) != 0 || !S_ISREG(st.st_mode)) return false;
	}
	return true;
}

std::string defaultGameDir() { return userDataDir(); }

std::vector<std::string> findDebCandidates() {
	std::vector<std::string> first, rest;
	const std::vector<std::string> dirs = debSearchDirs();
	for (size_t i = 0; i < dirs.size(); ++i) {
		DIR* d = opendir(dirs[i].c_str());
		if (!d) continue;
		while (struct dirent* e = readdir(d)) {
			const std::string name = e->d_name;
			if (name.size() < 5) continue;
			std::string ext = name.substr(name.size() - 4);
			for (size_t k = 0; k < ext.size(); ++k) ext[k] = (char)tolower((unsigned char)ext[k]);
			if (ext != ".deb") continue;
			const std::string path = dirs[i] + name;
			struct stat st;
			if (stat(path.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) continue;
			(name.find("ounce") != std::string::npos ? first : rest).push_back(path);
		}
		closedir(d);
	}
	first.insert(first.end(), rest.begin(), rest.end());
	return first;
}

}
