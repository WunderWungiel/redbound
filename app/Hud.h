#pragma once
#include <vector>

namespace redbound {

class Ui;
class SceneWorld;
class BallController;

class Hud {
public:
	Hud() : m_collectTotal(0), m_lastScore(0), m_showTime(0.f), m_slide(0.f), m_resultsTime(0.f), m_logoTime(-1.f), m_arcadeRank(-2) {}
	void setCollectableTotal(int total) { m_collectTotal = total; }
	int collectableTotal() const { return m_collectTotal; }
	void startLogo() { m_logoTime = 0.f; }
	void startResults() { m_resultsTime = 0.f; }
	void draw(Ui& ui, SceneWorld& world, BallController* player, bool paused, bool results, bool menuOpen, float dt);
	void drawLogo(Ui& ui, bool paused, float dt);
private:
	int m_collectTotal;
	int m_lastScore;
	float m_showTime;
	float m_slide;
	float m_resultsTime;
	float m_logoTime;
	int m_arcadeRank;
	std::vector<int> m_arcadeScores;
	void drawArcade(Ui& ui, SceneWorld& world, BallController& player);
	void drawArcadeResults(Ui& ui, BallController& player, float alpha);
};


}
