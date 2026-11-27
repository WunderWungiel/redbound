#include "MakeDeb.h"
#include "../../third_party/zlib/zlib.h"
#include <set>
#include <stdio.h>
#include <string.h>

namespace redbound {

namespace {

void octalField(char* dst, size_t width, unsigned long long v) {
	// width - 1 octal digits, then a NUL (by hand: MinGW's printf has no %llo).
	for (size_t i = width - 1; i-- > 0; v >>= 3) dst[i] = (char)('0' + (v & 7));
	dst[width - 1] = 0;
}

void tarHeader(std::string& tar, const std::string& name, char type, unsigned long long size, const char* mode) {
	char h[512];
	memset(h, 0, sizeof(h));
	memcpy(h, name.data(), name.size() < 100 ? name.size() : 100);
	memcpy(h + 100, mode, 8);
	octalField(h + 108, 8, 0);
	octalField(h + 116, 8, 0);
	octalField(h + 124, 12, size);
	octalField(h + 136, 12, 1300000000ULL);
	h[156] = type;
	memcpy(h + 257, "ustar  ", 8);  // GNU magic + version, as dpkg-deb writes
	memcpy(h + 265, "root", 4);
	memcpy(h + 297, "root", 4);
	memset(h + 148, ' ', 8);
	unsigned long sum = 0;
	for (int i = 0; i < 512; ++i) sum += (unsigned char)h[i];
	sprintf(h + 148, "%06lo", sum);
	h[155] = ' ';
	tar.append(h, 512);
}

void pad(std::string& tar) {
	if (tar.size() % 512) tar.append(512 - tar.size() % 512, '\0');
}

void tarEntry(std::string& tar, const std::string& name, char type, const std::string& body) {
	const char* mode = type == '5' ? "0000755" : "0000644";
	if (name.size() > 100) {
		tarHeader(tar, "././@LongLink", 'L', name.size() + 1, "0000644");
		tar.append(name);
		tar.push_back('\0');
		pad(tar);
	}
	tarHeader(tar, name, type, body.size(), mode);
	tar.append(body);
	pad(tar);
}

void tarEnd(std::string& tar) { tar.append(1024, '\0'); }

bool gzip(const std::string& in, std::string& out) {
	z_stream zs;
	memset(&zs, 0, sizeof(zs));
	if (deflateInit2(&zs, 6, Z_DEFLATED, 16 + MAX_WBITS, 8, Z_DEFAULT_STRATEGY) != Z_OK) return false;
	out.clear();
	zs.next_in = (Bytef*)in.data();
	zs.avail_in = (uInt)in.size();
	unsigned char buf[4096];
	int r;
	do {
		zs.next_out = buf;
		zs.avail_out = sizeof(buf);
		r = deflate(&zs, Z_FINISH);
		if (r == Z_STREAM_ERROR) {
			deflateEnd(&zs);
			return false;
		}
		out.append((const char*)buf, sizeof(buf) - zs.avail_out);
	} while (r != Z_STREAM_END);
	deflateEnd(&zs);
	return true;
}

void arMember(std::string& ar, const std::string& name, const std::string& body) {
	char h[61];
	sprintf(h, "%-16s%-12s%-6s%-6s%-8s%-10lu`\n", name.c_str(), "1300000000", "0", "0", "100644", (unsigned long)body.size());
	ar.append(h, 60);
	ar.append(body);
	if (body.size() & 1) ar.push_back('\n');
}

}  // namespace

bool writeTestDeb(const std::string& path, const std::vector<std::pair<std::string, std::string> >& files) {
	std::string control;
	tarEntry(control, "./", '5', "");
	tarEntry(control, "./control", '0', "Package: bounce\nVersion: 1.0\nArchitecture: armel\nMaintainer: x\nDescription: x\n");
	tarEnd(control);

	std::string data;
	std::set<std::string> dirs;
	tarEntry(data, "./", '5', "");
	for (size_t i = 0; i < files.size(); ++i) {
		const std::string& name = files[i].first;
		for (size_t s = name.find('/'); s != std::string::npos; s = name.find('/', s + 1)) {
			const std::string dir = name.substr(0, s + 1);
			if (dirs.insert(dir).second) tarEntry(data, "./" + dir, '5', "");
		}
		tarEntry(data, "./" + name, '0', files[i].second);
	}
	tarEnd(data);

	std::string controlGz, dataGz;
	if (!gzip(control, controlGz) || !gzip(data, dataGz)) return false;
	std::string ar = "!<arch>\n";
	arMember(ar, "debian-binary", "2.0\n");
	arMember(ar, "control.tar.gz", controlGz);
	arMember(ar, "data.tar.gz", dataGz);

	FILE* f = fopen(path.c_str(), "wb");
	if (!f) return false;
	const bool ok = fwrite(ar.data(), 1, ar.size(), f) == ar.size();
	return fclose(f) == 0 && ok;
}

}
