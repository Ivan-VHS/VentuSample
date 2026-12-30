#pragma once
#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>
class QLabel;
class QTableWidget;
struct CockosProjectReport final {
    int trackCount{0}, itemCount{0}, markerCount{0}, mediaSourceCount{0};
    QStringList trackNames;
    QVector<int> trackItemCounts;
};
class CockosSessionPanel final : public QWidget {
public:
    explicit CockosSessionPanel(QWidget *parent = nullptr);
    static bool inspectProject(const QByteArray &payload, CockosProjectReport *report, QString *error);
private:
    void chooseProject();
    void showProject(const CockosProjectReport &report, const QString &path);
    QString currentPath_;
    QLabel *pathLabel_{nullptr}, *statusLabel_{nullptr};
    QLabel *tracksMetric_{nullptr}, *itemsMetric_{nullptr};
    QLabel *markersMetric_{nullptr}, *sourcesMetric_{nullptr};
    QTableWidget *tracksTable_{nullptr};
};
