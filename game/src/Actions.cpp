#include "redbound/Action.h"
#include "redbound/Trigger.h"
#include "redbound/World.h"
#include "Random.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace redbound {

namespace {

// strtof is C99 and not in C++03's <cstdlib> on every target.
float toFloat(const char* s, char** end) { return (float)std::strtod(s, end); }

struct Operand {
	std::string var;
	float value;
	Operand() : value(0.f) {}
	static Operand parse(const std::string& s) {
		Operand o;
		char* end = 0;
		const float v = toFloat(s.c_str(), &end);
		if (!s.empty() && end && *end == '\0') o.value = v; else o.var = s;
		return o;
	}
	float get(const World& w) const { return var.empty() ? value : w.getVariable(var); }
};

Mt19937& rng() { static Mt19937 r(12345u); return r; }

const std::string& arg(const ActionArgs& a, size_t i) {
	static const std::string empty;
	return i < a.args.size() ? a.args[i] : empty;
}

float argf(const ActionArgs& a, size_t i, float def = 0.f) {
	return i < a.args.size() ? toFloat(a.args[i].c_str(), 0) : def;
}

class Nop : public Action {
public:
	bool update(ActionContext&) { return true; }
};

class Delay : public Action {
public:
	explicit Delay(Operand total) : m_total(total), m_duration(0.f), m_t(0.f), m_started(false) {}
	bool update(ActionContext& c) {
		if (!m_started) {
			m_duration = m_total.get(c.world);
			m_started = true;
		}
		m_t += c.dt;
		if (m_t < m_duration) return false;
		m_t = 0.f;
		m_started = false;
		return true;
	}
	void reset() {
		m_t = 0.f;
		m_started = false;
	}
private:
	Operand m_total;
	float m_duration, m_t;
	bool m_started;
};

class RandomValue : public Action {
public:
	RandomValue(std::string var, Operand low, Operand high) : m_var(var), m_low(low), m_high(high) {}
	bool update(ActionContext& c) {
		const float low = m_low.get(c.world), high = m_high.get(c.world);
		c.world.setVariable(m_var, low + (high - low) * (float)std::rand() / (float)RAND_MAX);
		return true;
	}
private:
	std::string m_var;
	Operand m_low, m_high;
};

class RandomDelay : public Action {
public:
	RandomDelay(float a, float b) : m_min(a), m_max(b), m_t(0.f), m_target(-1.f) {}
	bool update(ActionContext& c) {
		if (m_target < 0.f) m_target = uniformReal(rng(), m_min, m_max);
		m_t += c.dt;
		if (m_t < m_target) return false;
		reset();
		return true;
	}
	void reset() { m_t = 0.f; m_target = -1.f; }
private:
	float m_min, m_max, m_t, m_target;
};

class JumpToAction : public Action {
public:
	explicit JumpToAction(int target) : m_target(target) {}
	bool update(ActionContext& c) { c.trigger.jumpTo(m_target); return false; }
private:
	int m_target;
};

class JumpToRandomAction : public Action {
public:
	explicit JumpToRandomAction(const std::vector<int>& t) : m_targets(t) {}
	bool update(ActionContext& c) {
		if (m_targets.empty()) return true;
		c.trigger.jumpTo(m_targets[uniformIndex(rng(), m_targets.size())]);
		return false;
	}
private:
	std::vector<int> m_targets;
};

class Test : public Action {
public:
	enum Op { LESS, EQUAL, GREATER, NOTEQUAL };
	Test(Op op, Operand a, Operand b, int target) : m_op(op), m_a(a), m_b(b), m_target(target) {}
	bool update(ActionContext& c) {
		const float a = m_a.get(c.world), b = m_b.get(c.world);
		bool ok = false;
		switch (m_op) {
		case LESS: ok = a < b; break;
		case EQUAL: ok = std::fabs(a - b) < 1e-4f; break;
		case GREATER: ok = a > b; break;
		case NOTEQUAL: ok = std::fabs(a - b) >= 1e-4f; break;
		}
		if (ok) return true;
		c.trigger.jumpTo(m_target);
		return false;
	}
private:
	Op m_op;
	Operand m_a, m_b;
	int m_target;
};

class SetVariable : public Action {
public:
	SetVariable(const std::string& var, Operand v, bool persistent) : m_var(var), m_v(v), m_persistent(persistent) {}
	bool update(ActionContext& c) {
		const float v = m_v.get(c.world);
		if (m_persistent) c.world.setPersistentVariable(m_var, v); else c.world.setVariable(m_var, v);
		return true;
	}
private:
	std::string m_var;
	Operand m_v;
	bool m_persistent;
};

class ModifyVariable : public Action {
public:
	enum Op { ADD, SUB, MUL, DIV };
	ModifyVariable(Op op, const std::string& var, Operand v) : m_op(op), m_var(var), m_v(v) {}
	bool update(ActionContext& c) {
		float x = c.world.getVariable(m_var);
		const float v = m_v.get(c.world);
		switch (m_op) {
		case ADD: x += v; break;
		case SUB: x -= v; break;
		case MUL: x *= v; break;
		case DIV: if (v != 0.f) x /= v; break;
		}
		c.world.setVariable(m_var, x);
		return true;
	}
private:
	Op m_op;
	std::string m_var;
	Operand m_v;
};

class TriggerState : public Action {
public:
	enum Kind { ENABLE, DISABLE, ACTIVATE };
	TriggerState(Kind k, const std::vector<std::string>& t) : m_kind(k), m_triggers(t) {}
	bool update(ActionContext& c) {
		for (size_t i = 0; i < m_triggers.size(); ++i) {
			const std::string& t = m_triggers[i];
			if (m_kind == ACTIVATE) c.world.activateTrigger(t);
			else c.world.setTriggerEnabled(t, m_kind == ENABLE);
		}
		return true;
	}
private:
	Kind m_kind;
	std::vector<std::string> m_triggers;
};

class ActivateRandomTrigger : public Action {
public:
	explicit ActivateRandomTrigger(const std::vector<std::string>& t) : m_triggers(t) {}
	bool update(ActionContext& c) {
		if (!m_triggers.empty())
			c.world.activateTrigger(m_triggers[uniformIndex(rng(), m_triggers.size())]);
		return true;
	}
private:
	std::vector<std::string> m_triggers;
};

class Link : public Action {
public:
	explicit Link(const std::vector<std::string>& a) : m_args(a) {}
	bool update(ActionContext& c) {
		if (m_args.empty()) return true;
		c.world.link(m_args[0], std::vector<std::string>(m_args.begin() + 1, m_args.end()));
		return true;
	}
private:
	std::vector<std::string> m_args;
};

class Unlink : public Action {
public:
	explicit Unlink(const std::vector<std::string>& a) : m_nodes(a) {}
	bool update(ActionContext& c) { c.world.unlink(m_nodes); return true; }
private:
	std::vector<std::string> m_nodes;
};

class Timer : public Action {
public:
	explicit Timer(const std::string& var) : m_var(var) {}
	bool update(ActionContext& c) {
		float v = c.world.getVariable(m_var) - c.dt;
		if (v <= 0.f) { c.world.setVariable(m_var, 0.f); return true; }
		c.world.setVariable(m_var, v);
		return false;
	}
private:
	std::string m_var;
};

class WaitForKeyPress : public Action {
public:
	explicit WaitForKeyPress(const std::string& key) : m_key(key), m_wasDown(true) {}
	bool update(ActionContext& c) {
		const bool down = c.world.isKeyDown(m_key);
		const bool pressed = down && !m_wasDown;
		m_wasDown = down;
		return pressed;
	}
	void reset() { m_wasDown = true; }
private:
	std::string m_key;
	bool m_wasDown;
};

class PlayAnimation : public Action {
public:
	PlayAnimation(const std::string& node, const std::string& anim, float start, float end, bool wait)
		: m_node(node), m_anim(anim), m_start(start), m_end(end), m_wait(wait), m_id(-1) {}
	bool update(ActionContext& c) {
		if (m_id < 0) {
			m_id = c.world.playAnimation(m_node, m_anim, m_start, m_end, false);
			if (m_id < 0) return true;
		}
		if (!m_wait || c.world.animationDone(m_id)) { m_id = -1; return true; }
		return false;
	}
	void reset() { m_id = -1; }
private:
	std::string m_node, m_anim;
	float m_start, m_end;
	bool m_wait;
	int m_id;
};

class Transform : public Action {
public:
	Transform(World::TransformKind k, const std::string& obj, const std::string& sub, float x, float y, float z, float dur, bool wait)
		: m_kind(k), m_obj(obj), m_sub(sub), m_x(x), m_y(y), m_z(z), m_dur(dur), m_wait(wait), m_id(-1) {}
	bool update(ActionContext& c) {
		if (m_id < 0) {
			m_id = c.world.startTransform(m_kind, m_obj, m_sub, m_x, m_y, m_z, m_dur);
			if (m_id < 0) return true;
		}
		if (!m_wait || c.world.transformDone(m_id)) { m_id = -1; return true; }
		return false;
	}
	void reset() { m_id = -1; }
private:
	World::TransformKind m_kind;
	std::string m_obj, m_sub;
	float m_x, m_y, m_z, m_dur;
	bool m_wait;
	int m_id;
};

class Fade : public Action {
public:
	Fade(float d, bool in, int color) : m_dur(d > 0.f ? d : 0.001f), m_t(0.f), m_in(in), m_color(color) {}
	bool update(ActionContext& c) {
		m_t += c.dt;
		const float k = m_t >= m_dur ? 1.f : m_t / m_dur;
		c.world.setFade(m_in ? 1.f - k : k, m_color);
		if (m_t < m_dur) return false;
		m_t = 0.f;
		return true;
	}
	void reset() { m_t = 0.f; }
private:
	float m_dur, m_t;
	bool m_in;
	int m_color;
};

class Generic : public Action {
public:
	explicit Generic(const std::vector<std::string>& a) : m_args(a) {}
	bool update(ActionContext& c) { return c.world.genericAction(name(), m_args); }
private:
	std::vector<std::string> m_args;
};

int target(const ActionArgs& a, size_t i) {
	const int t = i < a.args.size() && !a.args[i].empty() ? std::atoi(a.args[i].c_str()) : a.listSize + 1;
	return t - 1;
}

// Factories. The ones without parameters are plain functions wrapped in FnFactory.

typedef Action* (*MakeFn)(const ActionArgs&);

class FnFactory : public ActionFactory {
public:
	explicit FnFactory(MakeFn f) : m_fn(f) {}
	Action* create(const ActionArgs& a) const { return m_fn(a); }
private:
	MakeFn m_fn;
};

Action* makeGeneric(const ActionArgs& a) { return new Generic(a.args); }
Action* makeNop(const ActionArgs&) { return new Nop; }
Action* makeDelay(const ActionArgs& a) { return new Delay(Operand::parse(arg(a, 0))); }
Action* makeRandom(const ActionArgs& a) {
	return new RandomValue(arg(a, 0), Operand::parse(arg(a, 1)), Operand::parse(a.args.size() > 2 ? arg(a, 2) : std::string("1")));
}
Action* makeRandomDelay(const ActionArgs& a) { return new RandomDelay(argf(a, 0), argf(a, 1, argf(a, 0))); }
Action* makeJumpToAction(const ActionArgs& a) { return new JumpToAction(target(a, 0)); }
Action* makeJumpToRandomAction(const ActionArgs& a) {
	std::vector<int> t;
	for (size_t i = 0; i < a.args.size(); ++i) t.push_back(std::atoi(a.args[i].c_str()) - 1);
	return new JumpToRandomAction(t);
}
Action* makeSet(const ActionArgs& a) { return new SetVariable(arg(a, 0), Operand::parse(arg(a, 1)), false); }
Action* makeSetPersistent(const ActionArgs& a) { return new SetVariable(arg(a, 0), Operand::parse(arg(a, 1)), true); }
Action* makeEnableTrigger(const ActionArgs& a) { return new TriggerState(TriggerState::ENABLE, a.args); }
Action* makeDisableTrigger(const ActionArgs& a) { return new TriggerState(TriggerState::DISABLE, a.args); }
Action* makeActivateTrigger(const ActionArgs& a) { return new TriggerState(TriggerState::ACTIVATE, a.args); }
Action* makeActivateRandomTrigger(const ActionArgs& a) { return new ActivateRandomTrigger(a.args); }
Action* makeLink(const ActionArgs& a) { return new Link(a.args); }
Action* makeUnlink(const ActionArgs& a) { return new Unlink(a.args); }
Action* makeAnimate(const ActionArgs& a) { return new PlayAnimation(arg(a, 0), arg(a, 0), 0.f, -1.f, argf(a, 1) != 0.f); }
Action* makePlayAnimation(const ActionArgs& a) {
	const float fps = 1.f / 30.f;
	const std::string anim = a.args.size() > 2 && !arg(a, 2).empty() ? arg(a, 2) : arg(a, 1);
	return new PlayAnimation(arg(a, 0), anim, argf(a, 3) * fps, a.args.size() > 4 ? argf(a, 4) * fps : -1.f, false);
}
Action* makeMoveUv(const ActionArgs& a) {
	return new Transform(World::UV, arg(a, 0), arg(a, 1), argf(a, 2), argf(a, 3), 0.f, argf(a, 4, 1.f), false);
}
Action* makeFade(const ActionArgs& a) { return new Fade(argf(a, 0, 1.f), argf(a, 1) != 0.f, (int)argf(a, 2)); }
Action* makeWaitForKeyPress(const ActionArgs& a) { return new WaitForKeyPress(arg(a, 0)); }
Action* makeTimer(const ActionArgs& a) { return new Timer(arg(a, 0)); }

class TestFactory : public ActionFactory {
public:
	explicit TestFactory(Test::Op op) : m_op(op) {}
	Action* create(const ActionArgs& a) const {
		return new Test(m_op, Operand::parse(arg(a, 0)), Operand::parse(arg(a, 1)), target(a, 2));
	}
private:
	Test::Op m_op;
};

class ModifyFactory : public ActionFactory {
public:
	explicit ModifyFactory(ModifyVariable::Op op) : m_op(op) {}
	Action* create(const ActionArgs& a) const { return new ModifyVariable(m_op, arg(a, 0), Operand::parse(arg(a, 1))); }
private:
	ModifyVariable::Op m_op;
};

class TransformFactory : public ActionFactory {
public:
	explicit TransformFactory(World::TransformKind k) : m_kind(k) {}
	Action* create(const ActionArgs& a) const {
		return new Transform(m_kind, arg(a, 0), arg(a, 1), argf(a, 2), argf(a, 3), argf(a, 4), argf(a, 5, 1.f), argf(a, 6) != 0.f);
	}
private:
	World::TransformKind m_kind;
};

const char* const kOriginalNames[] = {
	"activaterandomtrigger", "activatetrigger", "addimpulse", "addlife", "addscore", "addspeed",
	"animatetransform", "attachtorail", "break", "changeball", "checkpoint", "checkcollision", "delay",
	"disabletrigger", "enabletrigger", "fade", "finalizetrigger", "getobjectpos", "iskeypressed", "jump",
	"jumptoaction", "jumptorandomaction", "keypress", "levelcomplete", "levelend", "levelfailed", "link",
	"loadlevel", "maxspeed", "vecdist", "veclen", "vecangle", "moveobject", "moveuv", "nop", "particlefx",
	"pausetrigger", "playanimation", "animate", "playsound", "pressure", "random", "randomdelay",
	"recordsound", "resetballvalues", "rotateobject", "rotateto", "scaleobject", "setballdirection",
	"setcamera", "setcameraview", "setcamprops", "setgamemode", "setgravity", "setguidingobject",
	"setobjectpos", "setobjectscale", "setobjectstate", "setrail", "setLineSpeed", "setrenderstate",
	"settexture", "showtext", "speedmul", "stopsound", "switchobjectstate", "switchrenderstate", "timer",
	"unlink", "updateballvalues", "set", "setpersistent", "add", "sub", "mul", "div", "less", "equal",
	"greater", "notequal", "waitforidle", "waitforkey", "waitforkeyhold", "waitforkeypress",
	"waitforkeyrelease", "minigamebubbleinit", "minigamemazeinit", "minigamesbtinit"
};

}

const std::vector<std::string>& ActionRegistry::originalNames() {
	static const std::vector<std::string> names(kOriginalNames, kOriginalNames + sizeof(kOriginalNames) / sizeof(kOriginalNames[0]));
	return names;
}

ActionRegistry& ActionRegistry::instance() {
	static ActionRegistry r;
	return r;
}

ActionRegistry::~ActionRegistry() {
	for (std::map<std::string, ActionFactory*>::iterator it = m_factories.begin(); it != m_factories.end(); ++it)
		delete it->second;
}

void ActionRegistry::add(const std::string& name, ActionFactory* f) {
	std::map<std::string, ActionFactory*>::iterator it = m_factories.find(name);
	if (it != m_factories.end()) {
		delete it->second;
		it->second = f;
	} else {
		m_factories[name] = f;
	}
}

ActionRegistry::ActionRegistry() {
	const std::vector<std::string>& names = originalNames();
	for (size_t i = 0; i < names.size(); ++i)
		add(names[i], new FnFactory(makeGeneric));

	add("nop", new FnFactory(makeNop));
	add("delay", new FnFactory(makeDelay));
	add("random", new FnFactory(makeRandom));
	add("randomdelay", new FnFactory(makeRandomDelay));
	add("jumptoaction", new FnFactory(makeJumpToAction));
	add("jumptorandomaction", new FnFactory(makeJumpToRandomAction));
	const char* tests[] = { "less", "equal", "greater", "notequal" };
	for (int i = 0; i < 4; ++i) add(tests[i], new TestFactory((Test::Op)i));
	add("set", new FnFactory(makeSet));
	add("setpersistent", new FnFactory(makeSetPersistent));
	const char* mods[] = { "add", "sub", "mul", "div" };
	for (int i = 0; i < 4; ++i) add(mods[i], new ModifyFactory((ModifyVariable::Op)i));
	add("enabletrigger", new FnFactory(makeEnableTrigger));
	add("disabletrigger", new FnFactory(makeDisableTrigger));
	add("activatetrigger", new FnFactory(makeActivateTrigger));
	add("activaterandomtrigger", new FnFactory(makeActivateRandomTrigger));
	add("link", new FnFactory(makeLink));
	add("unlink", new FnFactory(makeUnlink));
	add("animate", new FnFactory(makeAnimate));
	add("playanimation", new FnFactory(makePlayAnimation));
	add("moveuv", new FnFactory(makeMoveUv));
	struct T3 { const char* name; World::TransformKind kind; };
	const T3 t3[] = { { "moveobject", World::MOVE }, { "rotateobject", World::ROTATE }, { "rotateto", World::ROTATE }, { "scaleobject", World::SCALE } };
	for (size_t i = 0; i < sizeof(t3) / sizeof(t3[0]); ++i) add(t3[i].name, new TransformFactory(t3[i].kind));
	add("fade", new FnFactory(makeFade));
	add("waitforkeypress", new FnFactory(makeWaitForKeyPress));
	add("timer", new FnFactory(makeTimer));
}

std::auto_ptr<Action> ActionRegistry::create(const std::string& name, const ActionArgs& a) const {
	std::map<std::string, ActionFactory*>::const_iterator it = m_factories.find(name);
	if (it == m_factories.end()) return std::auto_ptr<Action>();
	std::auto_ptr<Action> act(it->second->create(a));
	act->setName(name);
	return act;
}

}
