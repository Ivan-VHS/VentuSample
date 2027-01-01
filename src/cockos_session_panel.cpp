#include "cockos_session_panel.hpp"
#include <QAbstractItemView>
#include <QDesktopServices>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QHBoxLayout>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QUrl>
#include <QVBoxLayout>
namespace {
constexpr qint64 kMaxBytes=32*1024*1024;
constexpr int kMaxLines=500000, kMaxTracks=4096, kMaxItems=100000, kMaxMarkers=10000, kMaxSources=10000;
QFrame *metric(const QString &label,QLabel **value,QWidget *parent){
    auto *frame=new QFrame(parent); frame->setObjectName(QStringLiteral("cockosMetric"));
    auto *box=new QVBoxLayout(frame); box->setContentsMargins(14,10,14,10);
    auto *caption=new QLabel(label,frame); caption->setObjectName(QStringLiteral("cockosCaption"));
    *value=new QLabel(QStringLiteral("—"),frame); (*value)->setObjectName(QStringLiteral("cockosValue"));
    box->addWidget(caption); box->addWidget(*value); return frame;
}
QString quotedName(const QString &line){
    const qsizetype first=line.indexOf(QLatin1Char('"')), last=line.lastIndexOf(QLatin1Char('"'));
    if(first<0 || last<=first) return {};
    QString value=line.mid(first+1,last-first-1);
    value.replace(QStringLiteral("\\\""),QStringLiteral("\""));
    value.replace(QStringLiteral("\\\\"),QStringLiteral("\\"));
    return value.trimmed().left(256);
}
}
CockosSessionPanel::CockosSessionPanel(QWidget *parent):QWidget(parent){
    setObjectName(QStringLiteral("cockosSessionPanel"));
    setStyleSheet(QStringLiteral(
      "QWidget#cockosSessionPanel{background:transparent;color:#fff;}"
      "QFrame#cockosHero{background:rgba(18,18,18,235);border:1px solid rgba(255,212,0,100);border-radius:18px;}"
      "QFrame#cockosMetric{background:rgba(25,25,25,225);border:1px solid rgba(255,255,255,32);border-radius:14px;}"
      "QLabel#cockosKicker{color:#ffd400;font-size:10px;font-weight:900;letter-spacing:2px;}"
      "QLabel#cockosCaption,QLabel#cockosMuted{color:#b8b8b8;font-size:11px;}"
      "QLabel#cockosValue{color:#fff;font-size:26px;font-weight:900;}"
      "QTableWidget{background:#101010;color:#f3f3f3;gridline-color:#303030;border:1px solid #404040;border-radius:12px;selection-background-color:#403600;}"
      "QHeaderView::section{background:#202020;color:#ffd400;border:0;padding:9px;font-weight:800;}"
      "QPushButton{background:#ffd400;color:#080808;border:1px solid #ffe45c;border-radius:9px;padding:10px 16px;font-weight:900;}"
      "QPushButton:hover{background:#ffe45c;}"));
    auto *root=new QVBoxLayout(this); root->setContentsMargins(18,18,18,18); root->setSpacing(14);
    auto *hero=new QFrame(this); hero->setObjectName(QStringLiteral("cockosHero"));
    auto *heroBox=new QVBoxLayout(hero); heroBox->setContentsMargins(22,18,22,18);
    auto *kicker=new QLabel(QStringLiteral("COCKOS / PROJECT DESK"),hero); kicker->setObjectName(QStringLiteral("cockosKicker"));
    auto *title=new QLabel(QStringLiteral("Session Inspector"),hero); QFont font=title->font(); font.setPixelSize(25); font.setWeight(QFont::Bold); title->setFont(font);
    auto *desc=new QLabel(QStringLiteral("Read-only обзор REAPER/Cockos: дорожки, media items, маркеры и источники. Проект не меняется; воспроизведение и DSP остаются внутри VentuSample Workstation."),hero);
    desc->setObjectName(QStringLiteral("cockosMuted")); desc->setWordWrap(true);
    heroBox->addWidget(kicker); heroBox->addWidget(title); heroBox->addWidget(desc); root->addWidget(hero);
    auto *metrics=new QGridLayout; metrics->setSpacing(10);
    metrics->addWidget(metric(QStringLiteral("TRACKS"),&tracksMetric_,this),0,0);
    metrics->addWidget(metric(QStringLiteral("MEDIA ITEMS"),&itemsMetric_,this),0,1);
    metrics->addWidget(metric(QStringLiteral("MARKERS"),&markersMetric_,this),0,2);
    metrics->addWidget(metric(QStringLiteral("SOURCE FILES"),&sourcesMetric_,this),0,3); root->addLayout(metrics);
    auto *bar=new QHBoxLayout; auto *open=new QPushButton(QStringLiteral("Открыть .RPP…"),this);
    auto *external=new QPushButton(QStringLiteral("Открыть в Cockos / REAPER"),this);
    pathLabel_=new QLabel(QStringLiteral("Проект не выбран"),this); pathLabel_->setObjectName(QStringLiteral("cockosMuted"));
    pathLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse); pathLabel_->setWordWrap(true);
    bar->addWidget(open); bar->addWidget(external); bar->addWidget(pathLabel_,1); root->addLayout(bar);
    tracksTable_=new QTableWidget(this); tracksTable_->setColumnCount(2);
    tracksTable_->setHorizontalHeaderLabels({QStringLiteral("ДОРОЖКА"),QStringLiteral("MEDIA ITEMS")});
    tracksTable_->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);
    tracksTable_->horizontalHeader()->setSectionResizeMode(1,QHeaderView::ResizeToContents);
    tracksTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tracksTable_->setEditTriggers(QAbstractItemView::NoEditTriggers); tracksTable_->setAlternatingRowColors(true);
    root->addWidget(tracksTable_,1);
    statusLabel_=new QLabel(QStringLiteral("READ-ONLY · локальный анализ · без записи в проект и сетевых запросов"),this);
    statusLabel_->setObjectName(QStringLiteral("cockosMuted")); root->addWidget(statusLabel_);
    QObject::connect(open,&QPushButton::clicked,this,[this]{chooseProject();});
    QObject::connect(external,&QPushButton::clicked,this,[this]{
        const QFileInfo info(currentPath_);
        if(!info.exists() || !info.isFile()){statusLabel_->setText(QStringLiteral("Сначала выберите существующий проект."));return;}
        if(!QDesktopServices::openUrl(QUrl::fromLocalFile(info.canonicalFilePath())))
            statusLabel_->setText(QStringLiteral("Не удалось передать проект системному обработчику."));
    });
}
bool CockosSessionPanel::inspectProject(const QByteArray &payload,CockosProjectReport *report,QString *error){
    if(!report || !error) return false; *report=CockosProjectReport{}; error->clear();
    if(payload.isEmpty() || payload.size()>kMaxBytes){*error=QStringLiteral("Project is empty or larger than 32 MiB.");return false;}
    QString text=QString::fromUtf8(payload.constData(),payload.size());
    if(!text.isEmpty() && text.front()==QChar(0xfeff)) text.remove(0,1);
    const QStringList lines=text.split(QLatin1Char('\n'));
    if(lines.size()>kMaxLines){*error=QStringLiteral("Project exceeds 500000 lines.");return false;}
    if(!lines.value(0).trimmed().startsWith(QStringLiteral("<REAPER_PROJECT"))){
        *error=QStringLiteral("Missing REAPER_PROJECT root record."); return false;
    }
    int currentTrack=-1; bool expectingName=false;
    for(const QString &raw:lines){
        const QString line=raw.trimmed();
        if((line == QStringLiteral("<TRACK") || line.startsWith(QStringLiteral("<TRACK ")))){
            if(report->trackCount>=kMaxTracks){*error=QStringLiteral("Project exceeds 4096 tracks.");return false;}
            ++report->trackCount; report->trackNames.append(QStringLiteral("Track %1").arg(report->trackCount));
            report->trackItemCounts.append(0); currentTrack=report->trackCount-1; expectingName=true; continue;
        }
        if(expectingName && line.startsWith(QStringLiteral("NAME "))){
            const QString name=quotedName(line); if(!name.isEmpty()) report->trackNames[currentTrack]=name;
            expectingName=false;
        }
        if(line.startsWith(QStringLiteral("<ITEM"))){
            if(report->itemCount>=kMaxItems){*error=QStringLiteral("Project exceeds 100000 items.");return false;}
            ++report->itemCount; if(currentTrack>=0) ++report->trackItemCounts[currentTrack];
        }else if(line.startsWith(QStringLiteral("MARKER "))){
            if(report->markerCount>=kMaxMarkers){*error=QStringLiteral("Project exceeds 10000 markers.");return false;}
            ++report->markerCount;
        }else if(line.startsWith(QStringLiteral("<SOURCE "))){
            if(report->mediaSourceCount>=kMaxSources){*error=QStringLiteral("Project exceeds 10000 sources.");return false;}
            ++report->mediaSourceCount;
        }
    }
    return true;
}
void CockosSessionPanel::chooseProject(){
    const QString path=QFileDialog::getOpenFileName(this,QStringLiteral("Выбрать проект Cockos / REAPER"),
        QDir::homePath(),QStringLiteral("REAPER projects (*.rpp);;All files (*)"));
    if(path.isEmpty()) return;
    const QFileInfo info(path);
    if(!info.exists() || !info.isFile() || info.size()<1 || info.size()>kMaxBytes){
        statusLabel_->setText(QStringLiteral("Проект недоступен или превышает лимит 32 MiB.")); return;
    }
    QFile file(path); if(!file.open(QIODevice::ReadOnly)){
        statusLabel_->setText(QStringLiteral("Не удалось прочитать проект: %1").arg(file.errorString()));return;
    }
    const QByteArray payload=file.read(kMaxBytes+1);
    if(file.error()!=QFileDevice::NoError || payload.size()>kMaxBytes){
        statusLabel_->setText(QStringLiteral("Чтение прервано или превышен лимит."));return;
    }
    CockosProjectReport report; QString error;
    if(!inspectProject(payload,&report,&error)){statusLabel_->setText(QStringLiteral("Проверка отклонена: %1").arg(error));return;}
    showProject(report,info.canonicalFilePath());
}
void CockosSessionPanel::showProject(const CockosProjectReport &report,const QString &path){
    currentPath_=path; pathLabel_->setText(path);
    tracksMetric_->setText(QString::number(report.trackCount)); itemsMetric_->setText(QString::number(report.itemCount));
    markersMetric_->setText(QString::number(report.markerCount)); sourcesMetric_->setText(QString::number(report.mediaSourceCount));
    tracksTable_->setRowCount(0);
    for(int i=0;i<report.trackNames.size();++i){
        const int row=tracksTable_->rowCount(); tracksTable_->insertRow(row);
        tracksTable_->setItem(row,0,new QTableWidgetItem(report.trackNames.at(i)));
        tracksTable_->setItem(row,1,new QTableWidgetItem(QString::number(report.trackItemCounts.value(i))));
    }
    const QFileInfo info(path);
    statusLabel_->setText(QStringLiteral("READ-ONLY · %1 bytes · modified %2 · source files are not opened automatically")
        .arg(info.size()).arg(info.lastModified().toLocalTime().toString(Qt::ISODate)));
}
