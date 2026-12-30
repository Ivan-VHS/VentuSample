#include "cockos_session_panel.hpp"
#include <QCoreApplication>
#include <iostream>

namespace {
bool check(bool condition, const char *message)
{
    if (condition) return true;
    std::cerr << "FAIL: " << message << '\n';
    return false;
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    Q_UNUSED(app);

    const QByteArray payload =
        "<REAPER_PROJECT 0.1 \"7.0/test\"\n"
        "<TRACK\n"
        "NAME \"Drums\"\n"
        "<ITEM\n"
        ">\n"
        "<SOURCE WAVE\n"
        "FILE \"drums.wav\"\n"
        ">\n"
        ">\n"
        "<TRACK\n"
        "NAME \"Bass\"\n"
        "<ITEM\n"
        ">\n"
        ">\n"
        "MARKER 1 0 \"Intro\"\n"
        ">\n";

    CockosProjectReport report;
    QString error;
    if (!check(CockosSessionPanel::inspectProject(payload, &report, &error),
               "valid RPP fixture must parse")) return 1;
    if (!check(report.trackCount == 2, "track count")) return 2;
    if (!check(report.itemCount == 2, "media-item count")) return 3;
    if (!check(report.markerCount == 1, "marker count")) return 4;
    if (!check(report.mediaSourceCount == 1, "media-source count")) return 5;
    if (!check(report.trackNames.size() == 2
               && report.trackNames.at(0) == QStringLiteral("Drums")
               && report.trackNames.at(1) == QStringLiteral("Bass"),
               "track names")) return 6;
    if (!check(report.trackItemCounts.size() == 2
               && report.trackItemCounts.at(0) == 1
               && report.trackItemCounts.at(1) == 1,
               "per-track item counts")) return 7;

    if (!check(!CockosSessionPanel::inspectProject(QByteArray("not a project"),
                                                    &report, &error),
               "malformed root must be rejected")) return 8;
    if (!check(!error.isEmpty(), "parser must explain rejected input")) return 9;
    if (!check(!CockosSessionPanel::inspectProject(payload, nullptr, &error),
               "null report must be rejected")) return 10;
    if (!check(!CockosSessionPanel::inspectProject(payload, &report, nullptr),
               "null error output must be rejected")) return 11;

    std::cout << "Cockos project inspector contracts passed\n";
    return 0;
}
