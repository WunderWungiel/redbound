#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string>

namespace redbound {

// Incremental SHA-256: update() any number of times, then hexDigest().
// hexDigest() finishes the hash; later calls return the same digest and
// later update() calls are ignored.
class Sha256 {
public:
	Sha256();
	void update(const void* data, size_t size);
	std::string hexDigest();

private:
	void compress(const unsigned char* block);
	uint32_t h_[8];
	unsigned char buf_[64];
	size_t used_;
	uint64_t total_;
	bool done_;
	std::string digest_;
};

std::string sha256Hex(const unsigned char* data, size_t size);

}
