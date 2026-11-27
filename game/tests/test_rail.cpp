#include "redbound/Rail.h"
#include <cmath>
#include <cstdio>
#include <utility>
#include <vector>
using namespace redbound;
typedef std::vector<std::pair<Vec3, Vec3> > Segments;

static Segments segments(const Vec3* ends, size_t pairs) {
	Segments s;
	for (size_t i = 0; i < pairs; ++i) s.push_back(std::make_pair(ends[2 * i], ends[2 * i + 1]));
	return s;
}

static std::vector<Vec3> lifted(const std::vector<Vec3>& pts) {
	std::vector<Vec3> out;
	for (size_t i = 0; i < pts.size(); ++i) out.push_back(pts[i] + Vec3(0, 10, 0));
	return out;
}
static int g_checks = 0, g_fail = 0;
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

int main() {
	printf("segment chain and length\n");
	const Vec3 segEnds[] = { Vec3(0, 0, 0), Vec3(0, 0, 100), Vec3(0, 0, 100), Vec3(100, 0, 100) };
	Segments segs = segments(segEnds, 2);
	std::vector<Vec3> pts = RailTrack::chain(segs);
	CHECK(pts.size() == 3);
	std::vector<Vec3> np = lifted(pts);
	RailTrack r;
	r.build(pts, np);
	CHECK(std::fabs(r.length() - 200.f) < 1e-3f);

	printf("closest point, forward, up and travelled distance\n");
	RailSample s = r.closest(Vec3(5, 30, 50));
	CHECK(std::fabs(s.pos.z - 50.f) < 1e-3f && std::fabs(s.pos.x) < 1e-3f);
	CHECK(std::fabs(s.forward.z - 1.f) < 1e-3f);
	CHECK(std::fabs(s.up.y - 1.f) < 1e-3f);
	CHECK(std::fabs(s.s - 50.f) < 1e-3f);
	s = r.closest(Vec3(150, 0, 110));
	CHECK(std::fabs(s.s - 200.f) < 1e-3f);
	CHECK(std::fabs(r.at(150.f).pos.x - 50.f) < 1e-3f);

	printf("twisted track: up follows tracknormal\n");
	const Vec3 tubePts[] = { Vec3(0, 0, 0), Vec3(0, 0, 100) };
	const Vec3 sidePts[] = { Vec3(10, 0, 0), Vec3(10, 0, 100) };
	std::vector<Vec3> tube(tubePts, tubePts + 2);
	std::vector<Vec3> side(sidePts, sidePts + 2);
	RailTrack t;
	t.build(tube, side);
	CHECK(std::fabs(t.closest(Vec3(0, 0, 40)).up.x - 1.f) < 1e-3f);

	printf("loop: local search does not jump to the other side of the loop\n");
	{
		const Vec3 loopPts[] = { Vec3(0, 0, 0), Vec3(0, 0, 1000), Vec3(0, 60, 1000), Vec3(0, 60, 0) };
		std::vector<Vec3> lp(loopPts, loopPts + 4);
		std::vector<Vec3> ln = lifted(lp);
		RailTrack l;
		l.build(lp, ln);
		const Vec3 ball(0, 35, 500);
		const RailSample near = l.closestNear(ball, 500.f, 300.f, 300.f);
		CHECK(std::fabs(near.s - 500.f) < 1.f);
		CHECK(near.forward.z > 0.9f);
		const RailSample later = l.closestNear(ball, 1560.f, 300.f, 300.f);
		CHECK(later.forward.z < -0.9f);
	}

	printf("unordered and reversed segments are chained by connectivity\n");
	{
		const Vec3 messyEnds[] = {
			Vec3(0, 0, 200), Vec3(0, 0, 300),
			Vec3(0, 0, 0), Vec3(0, 0, 100),
			Vec3(0, 0, 200), Vec3(0, 0, 100),
		};
		Segments messy = segments(messyEnds, 3);
		std::vector<Vec3> c = RailTrack::chain(messy);
		CHECK(c.size() == 4);
		bool increasing = true;
		for (size_t k = 1; k < c.size(); ++k) if (c[k].z <= c[k - 1].z) increasing = false;
		CHECK(increasing);
	}

	printf("track in two pieces: no imaginary segment between them\n");
	{
		const Vec3 twoEnds[] = {
			Vec3(0, 0, 0), Vec3(0, 0, 1000),
			Vec3(0, 0, 21000), Vec3(0, 0, 22000),
		};
		Segments two = segments(twoEnds, 2);
		std::vector<size_t> br;
		std::vector<Vec3> c = RailTrack::chain(two, &br);
		CHECK(br.size() == 1);
		std::vector<Vec3> nrm = lifted(c);
		RailTrack r2;
		r2.build(c, nrm);
		r2.setBreaks(br);
		CHECK(std::fabs(r2.length() - 2000.f) < 1.f);
		const RailSample q = r2.closestNear(Vec3(0, 50, 21100), 990.f, 600.f, 3000.f);
		CHECK(q.distance < 60.f);
		CHECK(std::fabs(q.s - 1100.f) < 1.f);
	}

	printf("%d checks, %d failures\n", g_checks, g_fail);
	return g_fail ? 1 : 0;
}
