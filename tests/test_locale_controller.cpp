#include "locale_controller.hpp"

#include <QCoreApplication>

#include <cassert>

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    const QStringList supported = ventu::LocaleController::supportedTags();
    assert(supported.size() == 15);
    assert(supported.contains(QStringLiteral("pt-BR")));
    assert(ventu::LocaleController::normalizeTag(QStringLiteral("zh-CN")) == QStringLiteral("zh-Hans"));
    assert(ventu::LocaleController::normalizeTag(QStringLiteral("uk-UA")) == QStringLiteral("uk"));
    assert(ventu::LocaleController::normalizeTag(QStringLiteral("fr-CA")) == QStringLiteral("fr"));
    assert(ventu::LocaleController::normalizeTag(QStringLiteral("not_a_locale")) == QStringLiteral("en"));

    const auto english = ventu::LocaleController::fromEnvironment(QStringLiteral("en"));
    const auto french = ventu::LocaleController::fromEnvironment(QStringLiteral("fr"));
    const auto arabic = ventu::LocaleController::fromEnvironment(QStringLiteral("ar"));

    assert(english.translate(QStringLiteral("ventu.menu.file")) == QStringLiteral("File"));
    assert(french.translate(QStringLiteral("ventu.menu.file")) == QStringLiteral("Fichier"));
    assert(arabic.translate(QStringLiteral("ventu.menu.file")) == QStringLiteral("ملف"));
    assert(arabic.direction() == Qt::RightToLeft);
    assert(french.direction() == Qt::LeftToRight);
    assert(ventu::LocaleController::languageName(QStringLiteral("ja")) == QStringLiteral("日本語"));

    const auto unknown = ventu::LocaleController::fromEnvironment(QStringLiteral("es"));
    assert(unknown.translate(QStringLiteral("message.not.in.catalog"), QStringLiteral("fallback"))
        == QStringLiteral("fallback"));
    return 0;
}
