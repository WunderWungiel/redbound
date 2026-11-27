#include "I18n.h"
#include "../launcher/Paths.h" // not "Paths.h": the Symbian SDK has stdapis/paths.h
#include <cstdio>
#include <cstdlib>
#ifdef QT_CORE_LIB
#include <QtCore/QCoreApplication>
#include <QtCore/QLocale>
#include <QtCore/QString>
#endif

namespace redbound {

Strings& Strings::get() {
	static Strings s;
	return s;
}

static std::string readAll(const std::string& path) {
	FILE* f = fopen(path.c_str(), "rb");
	if (!f) return "";
	std::string text;
	char buffer[4096];
	size_t n;
	while ((n = fread(buffer, 1, sizeof(buffer), f)) > 0) text.append(buffer, n);
	fclose(f);
	return text;
}

static std::vector<std::string> searchDirs() {
	std::vector<std::string> dirs;
	dirs.push_back(userConfigDir() + "/lang/");
#ifdef QT_CORE_LIB
	// The application's own directory (on Symbian its private directory).
	if (QCoreApplication::instance())
		dirs.push_back(std::string(QCoreApplication::applicationDirPath().toUtf8().constData()) + "/assets/lang/");
#endif
#ifdef REDBOUND_LANG_DIR
	dirs.push_back(std::string(REDBOUND_LANG_DIR) + "/");
#endif
	return dirs;
}

static std::string trim(const std::string& s) {
	const size_t a = s.find_first_not_of(" \t\r");
	if (a == std::string::npos) return "";
	return s.substr(a, s.find_last_not_of(" \t\r") - a + 1);
}

static std::string unescape(const std::string& s) {
	std::string out;
	for (size_t i = 0; i < s.size(); ++i) {
		if (s[i] == '\\' && i + 1 < s.size() && s[i + 1] == 'n') {
			out += '\n';
			++i;
		} else {
			out += s[i];
		}
	}
	return out;
}

bool Strings::readFile(const std::string& code, std::map<std::string, std::string>& out) {
	bool found = false;
	const std::vector<std::string> dirs = searchDirs();
	for (std::vector<std::string>::const_reverse_iterator it = dirs.rbegin(); it != dirs.rend(); ++it) {
		const std::string text = readAll(*it + code + ".lang");
		if (text.empty()) continue;
		found = true;
		size_t a = 0;
		while (a < text.size()) {
			const size_t e = text.find('\n', a);
			const std::string line = text.substr(a, e == std::string::npos ? std::string::npos : e - a);
			a = e == std::string::npos ? text.size() : e + 1;
			const std::string t = trim(line);
			if (t.empty() || t[0] == '#') continue;
			const size_t eq = t.find('=');
			if (eq == std::string::npos) continue;
			out[trim(t.substr(0, eq))] = unescape(trim(t.substr(eq + 1)));
		}
	}
	return found;
}

std::vector<std::string> Strings::codes() {
	std::vector<std::string> list;
	const std::vector<std::string> dirs = searchDirs();
	for (size_t d = 0; d < dirs.size(); ++d) {
		const std::string text = readAll(dirs[d] + "languages");
		size_t a = 0;
		while (a < text.size()) {
			const size_t e = text.find('\n', a);
			const std::string code = trim(text.substr(a, e == std::string::npos ? std::string::npos : e - a));
			a = e == std::string::npos ? text.size() : e + 1;
			bool known = false;
			for (size_t i = 0; i < list.size(); ++i) known = known || list[i] == code;
			if (!code.empty() && code[0] != '#' && !known) list.push_back(code);
		}
	}
	if (list.empty()) list.push_back("en");
	return list;
}

std::string Strings::systemLanguage() {
	std::string code = "en";
#ifdef QT_CORE_LIB
	// "pl_PL" -> "pl"
	const QString name = QLocale::system().name();
	const QString language = name.left(name.indexOf('_'));
	if (!language.isEmpty() && language != "C") code = language.toLatin1().constData();
#endif
	return code;
}

void Strings::load(const std::string& language) {
	m_fallback.clear();
	readFile("en", m_fallback);
	std::string code = language.empty() || language == "auto" ? systemLanguage() : language;
	m_strings.clear();
	if (!readFile(code, m_strings)) code = "en";
	m_code = code;
}

const char* Strings::tr(const char* key) const {
	std::map<std::string, std::string>::const_iterator it = m_strings.find(key);
	if (it != m_strings.end()) return it->second.c_str();
	it = m_fallback.find(key);
	return it != m_fallback.end() ? it->second.c_str() : key;
}

std::vector<std::pair<std::string, std::string> > Strings::available() const {
	std::vector<std::pair<std::string, std::string> > list;
	const std::vector<std::string> all = codes();
	for (size_t i = 0; i < all.size(); ++i) {
		const std::string& code = all[i];
		std::map<std::string, std::string> strings;
		if (!readFile(code, strings)) continue;
		const std::map<std::string, std::string>::const_iterator name = strings.find("language.name");
		list.push_back(std::make_pair(code, name != strings.end() ? name->second : code));
	}
	return list;
}

}
