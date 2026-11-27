#pragma once
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace redbound {

struct Vec3 {
	float x, y, z;
	Vec3() : x(0), y(0), z(0) {}
	Vec3(float a, float b, float c) : x(a), y(b), z(c) {}
	Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
	Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
	Vec3 operator*(float k) const { return Vec3(x * k, y * k, z * k); }
	Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
	Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
	float dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
	Vec3 cross(const Vec3& o) const { return Vec3(y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x); }
	float length() const { return std::sqrt(dot(*this)); }
	Vec3 normalized() const { const float l = length(); return l > 1e-9f ? *this * (1.f / l) : Vec3(0, 0, 0); }
};

struct CollisionTriangle {
	Vec3 a, b, c, n;
	int owner;
};

struct CollisionMesh {
	std::string name;
	int group;
	std::string executeTrigger;
	bool solid;
	bool cameraPassThrough;
	CollisionMesh() : group(0), solid(true), cameraPassThrough(false) {}
};

struct Contact {
	Vec3 normal;
	float depth;
	int owner;
	Contact() : depth(0), owner(-1) {}
};

class CollisionWorld {
public:
	explicit CollisionWorld(float cellSize = 200.f) : m_cell(cellSize) {}

	int addMesh(const CollisionMesh& m) { m_meshes.push_back(m); return (int)m_meshes.size() - 1; }
	void addTriangle(int owner, const Vec3& a, const Vec3& b, const Vec3& c);
	const CollisionMesh& mesh(int i) const { return m_meshes[i]; }
	size_t meshCount() const { return m_meshes.size(); }
	size_t triangleCount() const { return m_tris.size(); }

	void sphereContacts(const Vec3& center, float radius, std::vector<Contact>& out) const;

	bool rayDown(const Vec3& from, float maxDist, float& hitY) const;
	bool rayDown(const Vec3& from, float maxDist, float& hitY, Vec3& normal) const;
	bool ray(const Vec3& from, const Vec3& dir, float maxDist, Vec3& hit, Vec3& normal, bool forCamera = false, int* owner = 0) const;

private:
	typedef std::map<long long, std::vector<int> > Grid;
	float m_cell;
	std::vector<CollisionMesh> m_meshes;
	std::vector<CollisionTriangle> m_tris;
	Grid m_grid;
	long long key(int x, int y, int z) const { return ((long long)(x & 0x1FFFFF) << 42) | ((long long)(y & 0x1FFFFF) << 21) | (long long)(z & 0x1FFFFF); }
	int cellOf(float v) const { return (int)std::floor(v / m_cell); }
};

struct BallInput {
	Vec3 move;
	bool jump;
	BallInput() : jump(false) {}
};

struct BallParams {
	float radius;
	float mass;
	float gravity;
	float movementForce;
	float jumpForce;
	float friction;
	float frictionSlide;
	float maxSpeed;
	float terminalSpeed;
	float jumpMultiplier;
	float rebound;
	float airControl;
	float killY;
	BallParams()
		: radius(50.f), mass(1.f), gravity(2000.f), movementForce(1750.f), jumpForce(800.f), friction(350.f),
		  frictionSlide(0.4f), maxSpeed(800.f), terminalSpeed(10000.f), jumpMultiplier(0.85f), rebound(0.1f),
		  airControl(0.f), killY(-2000.f) {}
};

class Ball {
public:
	BallParams params;
	Vec3 position, velocity;
	bool onGround;
	Vec3 groundNormal;
	float sinceContact;
	float rollAngle;
	Vec3 rollAxis;
	std::vector<int> touched;
	bool jumped;
	Vec3 up;
	float impactSpeed;
	Vec3 impactNormal;

	Ball()
		: onGround(false), groundNormal(0, 1, 0), sinceContact(1e9f), rollAngle(0.f), rollAxis(1, 0, 0),
		  jumped(false), up(0, 1, 0), impactSpeed(0.f) {}

	void reset(const Vec3& p) { position = p; velocity = Vec3(); onGround = false; touched.clear(); }
	void update(float dt, const BallInput& in, const CollisionWorld& world);

private:
	void step(float dt, const BallInput& in, const CollisionWorld& world);
};

}
