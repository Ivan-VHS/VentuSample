#include "cockos_session_panel.hpp"
#include <QCoreApplication>
#include <cassert>
#include <iostream>
int main(int argc,char **argv){
    QCoreApplication app(argc,argv); Q_UNUSED(app);
    const QByteArray payload=
      "<REAPER_PROJECT 0.1 \"7.0/test\"\n<TRACK\nNAME \"Drums\"\n<ITEM\n>\n<SOURCE WAVE\nFILE \"drums.wav\"\n>\n>\n"
      "<TRACK\nNAME \"Bass\"\n<ITEM\n>\n>\nMARKER 1 0 \"Intro\"\n>\n";
    CockosProjectReport report; QString error;
    assert(CockosSessionPanel::inspectProject(payload,&report,&error));
    assert(report.trackCount==2 && report.itemCount==2 && report.markerCount==1 && report.mediaSourceCount==1);
    assert(report.trackNames.size()==2 && report.trackNames.at(0)==QStringLiteral("Drums"));
    assert(report.trackNames.at(1)==QStringLiteral("Bass"));
    assert(report.trackItemCounts.at(0)==1 && report.trackItemCounts.at(1)==1);
    assert(!CockosSessionPanel::inspectProject(QByteArray("not a project"),&report,&error));
    assert(!error.isEmpty());
    assert(!CockosSessionPanel::inspectProject(payload,nullptr,&error));
    assert(!CockosSessionPanel::inspectProject(payload,&report,nullptr));
    std::cout << "Cockos project inspector contracts passed\n";
    return 0;
}
