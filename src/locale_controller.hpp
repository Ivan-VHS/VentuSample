#pragma once

#include <QLocale>
#include <QString>
#include <QStringList>
#include <Qt>

namespace ventu {

class LocaleController final {
public:
    static LocaleController fromEnvironment(const QString& preferredTag = {});
    static QStringList supportedTags();
    static QString normalizeTag(const QString& input);
    static QString languageName(const QString& tag);

    const QString& requestedTag() const noexcept;
    const QLocale& locale() const noexcept;
    Qt::LayoutDirection direction() const noexcept;
    QString translate(const QString& messageId, const QString& fallback = {}) const;

private:
    LocaleController(QString requestedTag, QLocale locale, Qt::LayoutDirection direction);

    QString requestedTag_;
    QLocale locale_;
    Qt::LayoutDirection direction_;
};

} // namespace ventu
