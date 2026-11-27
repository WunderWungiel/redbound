#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace redbound {

class World;
class Trigger;

struct ActionContext {
	World& world;
	Trigger& trigger;
	float dt;
};

class Action {
public:
	virtual ~Action() {}
	virtual bool update(ActionContext& ctx) = 0;
	virtual void reset() {}
	const std::string& name() const { return m_name; }
	void setName(const std::string& n) { m_name = n; }

private:
	std::string m_name;
};

struct ActionArgs {
	std::vector<std::string> args;
	int listSize;
	ActionArgs() : listSize(0) {}
};

// Creates one kind of action from its arguments. The returned action is owned by the caller.
class ActionFactory {
public:
	virtual ~ActionFactory() {}
	virtual Action* create(const ActionArgs& a) const = 0;
};

class ActionRegistry {
public:
	static ActionRegistry& instance();
	~ActionRegistry();
	// Takes ownership of f; replaces (and deletes) any factory already registered under name.
	void add(const std::string& name, ActionFactory* f);
	bool has(const std::string& name) const { return m_factories.count(name) != 0; }
	std::auto_ptr<Action> create(const std::string& name, const ActionArgs& a) const;
	static const std::vector<std::string>& originalNames();

private:
	ActionRegistry();
	ActionRegistry(const ActionRegistry&);
	ActionRegistry& operator=(const ActionRegistry&);
	std::map<std::string, ActionFactory*> m_factories;
};

}
