#ifndef REDBOUND_RANDOM_H
#define REDBOUND_RANDOM_H
#include <cstddef>

namespace redbound {

// C++03 stand-ins for the C++11 <random> pieces the actions used. They give
// the same values as libstdc++'s std::mt19937, uniform_real_distribution<float>
// and uniform_int_distribution<size_t> (GCC 11+, Lemire's method), so trigger
// scripts see the same random sequence as in 1.2.0.
class Mt19937 {
public:
	explicit Mt19937(unsigned long seed = 5489ul) : m_i(N) {
		m_x[0] = seed & 0xFFFFFFFFul;
		for (int i = 1; i < N; ++i)
			m_x[i] = (1812433253ul * (m_x[i - 1] ^ (m_x[i - 1] >> 30)) + (unsigned long)i) & 0xFFFFFFFFul;
	}

	unsigned long operator()() {
		if (m_i >= N) twist();
		unsigned long y = m_x[m_i++];
		y ^= y >> 11;
		y ^= (y << 7) & 0x9D2C5680ul;
		y ^= (y << 15) & 0xEFC60000ul;
		y ^= y >> 18;
		return y & 0xFFFFFFFFul;
	}

private:
	enum { N = 624, M = 397 };
	unsigned long m_x[N];
	int m_i;

	void twist() {
		for (int i = 0; i < N; ++i) {
			const unsigned long y = (m_x[i] & 0x80000000ul) | (m_x[(i + 1) % N] & 0x7FFFFFFFul);
			m_x[i] = m_x[(i + M) % N] ^ (y >> 1) ^ ((y & 1ul) ? 0x9908B0DFul : 0ul);
		}
		m_i = 0;
	}
};

// uniform_real_distribution<float>(a, b): generate_canonical<float, 24> with one
// 32-bit draw, then x * (b - a) + a.
inline float uniformReal(Mt19937& r, float a, float b) {
	float x = (float)r() / 4294967296.f;
	if (x >= 1.f) x = 1.f - 5.9604645e-8f;  // nextafter(1.f, 0.f)
	return x * (b - a) + a;
}

// uniform_int_distribution<size_t>(0, n - 1) for n >= 1.
inline size_t uniformIndex(Mt19937& r, size_t n) {
	typedef unsigned long long u64;
	const unsigned long range = (unsigned long)n;
	u64 product = (u64)r() * (u64)range;
	unsigned long low = (unsigned long)(product & 0xFFFFFFFFull);
	if (low < range) {
		const unsigned long threshold = ((0x100000000ull - range) & 0xFFFFFFFFull) % range;
		while (low < threshold) {
			product = (u64)r() * (u64)range;
			low = (unsigned long)(product & 0xFFFFFFFFull);
		}
	}
	return (size_t)(product >> 32);
}

}

#endif
