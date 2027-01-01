#include "locale_controller.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

namespace ventu {
namespace {

const QJsonObject& localeObjects()
{
    static const QJsonObject locales = [] {
        QFile embedded(QStringLiteral(":/ventusample/i18n/catalogs.v1.json"));
        if (embedded.open(QIODevice::ReadOnly)) {
            const QJsonDocument document = QJsonDocument::fromJson(embedded.readAll());
            if (document.isObject())
                return document.object().value(QStringLiteral("locales")).toObject();
        }

        QFile external(QCoreApplication::applicationDirPath()
            + QStringLiteral("/i18n/catalogs.v1.json"));
        if (external.open(QIODevice::ReadOnly)) {
            const QJsonDocument document = QJsonDocument::fromJson(external.readAll());
            if (document.isObject())
                return document.object().value(QStringLiteral("locales")).toObject();
        }
        return QJsonObject{};
    }();
    return locales;
}

} // namespace

LocaleController::LocaleController(
    QString requestedTag,
    QLocale locale,
    Qt::LayoutDirection direction)
    : requestedTag_(std::move(requestedTag)),
      locale_(std::move(locale)),
      direction_(direction)
{
}

QStringList LocaleController::supportedTags()
{
    return {
        QStringLiteral("en"), QStringLiteral("uk"), QStringLiteral("ru"),
        QStringLiteral("zh-Hans"), QStringLiteral("es"), QStringLiteral("fr"),
        QStringLiteral("de"), QStringLiteral("pt-BR"), QStringLiteral("ja"),
        QStringLiteral("ko"), QStringLiteral("ar"), QStringLiteral("hi"),
        QStringLiteral("tr"), QStringLiteral("it"), QStringLiteral("pl")
    };
}

QString LocaleController::normalizeTag(const QString& input)
{
    const QString requested = input.trimmed();
    if (requested.isEmpty()) return QStringLiteral("en");

    if (requested.compare(QStringLiteral("zh-CN"), Qt::CaseInsensitive) == 0
        || requested.compare(QStringLiteral("zh-SG"), Qt::CaseInsensitive) == 0
        || requested.compare(QStringLiteral("zh-CHS"), Qt::CaseInsensitive) == 0) {
        return QStringLiteral("zh-Hans");
    }
    if (requested.compare(QStringLiteral("uk-UA"), Qt::CaseInsensitive) == 0) {
        return QStringLiteral("uk");
    }
    if (requested.compare(QStringLiteral("ru-RU"), Qt::CaseInsensitive) == 0) {
        return QStringLiteral("ru");
    }

    const QStringList supported = supportedTags();
    for (const QString& tag : supported) {
        if (tag.compare(requested, Qt::CaseInsensitive) == 0) return tag;
    }

    const QLocale parsed = QLocale::fromLanguageTag(requested);
    const QString canonical = parsed.bcp47Name();
    if (canonical.isEmpty() || parsed.language() == QLocale::C) return QStringLiteral("en");

    const QStringList parts = canonical.split(QLatin1Char('-'), Qt::SkipEmptyParts);
    for (qsizetype count = parts.size(); count > 0; --count) {
        const QString candidate = parts.mid(0, count).join(QLatin1Char('-'));
        for (const QString& tag : supported) {
            if (tag.compare(candidate, Qt::CaseInsensitive) == 0) return tag;
        }
    }
    return QStringLiteral("en");
}

QString LocaleController::languageName(const QString& tag)
{
    const QString normalized = normalizeTag(tag);
    const QJsonObject bundle = localeObjects().value(normalized).toObject();
    const QString name = bundle.value(QStringLiteral("name")).toString();
    return name.isEmpty() ? normalized : name;
}

LocaleController LocaleController::fromEnvironment(const QString& preferredTag)
{
    QString requested = preferredTag.trimmed();
    if (requested.isEmpty()) requested = QLocale::system().bcp47Name();
    const QString normalized = normalizeTag(requested);
    QLocale locale = QLocale::fromLanguageTag(normalized);
    if (locale.language() == QLocale::C)
        locale = QLocale(QLocale::English, QLocale::UnitedStates);
    return LocaleController(normalized, locale, locale.textDirection());
}

const QString& LocaleController::requestedTag() const noexcept
{
    return requestedTag_;
}

const QLocale& LocaleController::locale() const noexcept
{
    return locale_;
}

Qt::LayoutDirection LocaleController::direction() const noexcept
{
    return direction_;
}

QString LocaleController::translate(const QString& messageId, const QString& fallback) const
{
    const QJsonObject selected = localeObjects().value(requestedTag_).toObject();
    const QJsonObject selectedMessages = selected.value(QStringLiteral("messages")).toObject();
    const QJsonValue translated = selectedMessages.value(messageId);
    if (translated.isString() && !translated.toString().trimmed().isEmpty())
        return translated.toString();

    const QJsonObject source = localeObjects().value(QStringLiteral("en")).toObject();
    const QJsonValue original = source.value(QStringLiteral("messages")).toObject().value(messageId);
    if (original.isString() && !original.toString().isEmpty()) return original.toString();
    return fallback;
}

} // namespace ventu
