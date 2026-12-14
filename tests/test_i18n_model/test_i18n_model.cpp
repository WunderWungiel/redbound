// I18nModel over the real .lang files in assets/lang: English fallback for
// keys missing in another language, tf formatting, languages() and switching.
#include "I18nModel.h"
#include "Config.h"
#include <QtCore/QCoreApplication>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QVariant>
#include <QtCore/QVariantList>
#include <QtCore/QVariantMap>
#include <cstdio>

using namespace redbound;

class SignalCounter : public QObject {
	Q_OBJECT
public:
	SignalCounter() : count(0) {}
	int count;
public slots:
	void bump() { ++count; }
};

static int failures = 0;

static void expect(bool ok, const char* what) {
	printf("%s %s\n", ok ? "ok  " : "FAIL", what);
	if (!ok) ++failures;
}

static void expectStr(const QString& got, const QString& want, const char* what) {
	const bool ok = got == want;
	printf("%s %s (got \"%s\", want \"%s\")\n", ok ? "ok  " : "FAIL", what, got.toUtf8().constData(), want.toUtf8().constData());
	if (!ok) ++failures;
}

static void missing_key_falls_back_to_english() {
	printf("-- missing_key_falls_back_to_english\n");
	Config config;
	I18nModel model(config);
	model.setLanguage("en");
	const QString english = model.t("import.explain");
	model.setLanguage("fr");
	expectStr(model.t("import.explain"), english, "key missing in French falls back to English");
	expectStr(model.t("no.such.key"), QString::fromUtf8("no.such.key"), "unknown key returns the key name");
}

static void tf_replaces_the_placeholder() {
	printf("-- tf_replaces_the_placeholder\n");
	Config config;
	config.set("general.language", "en");
	I18nModel model(config);
	expectStr(model.tf("about.version", "1.2.0"), QString::fromUtf8("Version 1.2.0"), "tf replaces %s");
	expectStr(model.tf("game.imported", "7"), QString::fromUtf8("Imported: 7 files."), "tf replaces %d");
}

static void languages_start_with_auto() {
	printf("-- languages_start_with_auto\n");
	Config config;
	config.set("general.language", "en");
	I18nModel model(config);
	const QVariantList list = model.languages();
	expect(list.size() == 6, "auto plus the five languages in languages");
	if (list.size() < 6) return;
	const QVariantMap first = list[0].toMap();
	expectStr(first.value("code").toString(), QString::fromUtf8("auto"), "first code is auto");
	expectStr(first.value("name").toString(), model.t("game.language_auto"), "auto name is game.language_auto");
	const char* codes[] = { "en", "es", "pt", "fr", "it" };
	const char* names[] = { "English", "Espa\xc3\xb1ol", "Portugu\xc3\xaas", "Fran\xc3\xa7" "ais", "Italiano" };
	for (int i = 0; i < 5; ++i) {
		const QVariantMap entry = list[i + 1].toMap();
		expectStr(entry.value("code").toString(), QString::fromUtf8(codes[i]), "language code follows languages");
		expectStr(entry.value("name").toString(), QString::fromUtf8(names[i]), "language name comes from its .lang file");
	}
}

static void set_language_switches_and_emits_rev_changed() {
	printf("-- set_language_switches_and_emits_rev_changed\n");
	Config config;
	I18nModel model(config);
	SignalCounter counter;
	QObject::connect(&model, SIGNAL(revChanged()), &counter, SLOT(bump()));
	expect(model.rev().isEmpty(), "rev is the empty string so + i18n.rev adds no visible text");
	model.setLanguage("es");
	expect(counter.count == 1, "setLanguage emits revChanged once");
	expect(model.rev().isEmpty(), "rev stays empty after a language change");
	expectStr(model.language(), QString::fromUtf8("es"), "language() returns es");
	expectStr(model.t("button.continue"), QString::fromUtf8("Continuar"), "text switches to Spanish");
	model.setLanguage("xx");
	expect(counter.count == 1, "unknown code does not emit revChanged");
	expectStr(model.language(), QString::fromUtf8("es"), "unknown code leaves language unchanged");
	expectStr(model.t("button.continue"), QString::fromUtf8("Continuar"), "unknown code leaves text unchanged");
}

int main(int argc, char** argv) {
	QCoreApplication app(argc, argv);
	missing_key_falls_back_to_english();
	tf_replaces_the_placeholder();
	languages_start_with_auto();
	set_language_switches_and_emits_rev_changed();
	printf("%d failures\n", failures);
	return failures ? 1 : 0;
}

#include "test_i18n_model.moc"
