#include "music_style_catalog_dialog.hpp"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFile>
#include <QGridLayout>
#include <QHash>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QSignalBlocker>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

constexpr qint64 MaxCatalogBytes = 4 * 1024 * 1024;

QString objectString(const QJsonObject& object, const char* key) {
    const QJsonValue value = object.value(QLatin1String(key));
    return value.isString() ? value.toString().trimmed() : QString{};
}

QStringList stringArray(const QJsonValue& value) {
    QStringList result;
    if (!value.isArray()) return result;

    for (const QJsonValue& item : value.toArray()) {
        if (item.isString()) {
            const QString text = item.toString().trimmed();
            if (!text.isEmpty()) result.push_back(text);
        }
    }
    return result;
}

} // namespace

MusicStyleCatalogDialog::MusicStyleCatalogDialog(QWidget* parent)
    : QDialog(parent) {
    setWindowTitle(QStringLiteral("VentuSample — каталог музыкальных стилей"));
    setMinimumSize(960, 640);
    resize(1240, 820);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(10);

    auto* heading = new QLabel(
        QStringLiteral("МУЗЫКАЛЬНАЯ ТАКСОНОМИЯ · FAMILY → GENRE → STYLE"), this);
    heading->setObjectName(QStringLiteral("sectionTitle"));
    layout->addWidget(heading);

    auto* searchRow = new QGridLayout();
    searchRow->setHorizontalSpacing(8);
    searchRow->setVerticalSpacing(6);

    search_ = new QLineEdit(this);
    search_->setPlaceholderText(
        QStringLiteral("Поиск по названию стиля, псевдониму, семейству или жанру…"));
    search_->setClearButtonEnabled(true);

    familyFilter_ = new QComboBox(this);
    familyFilter_->setMinimumWidth(210);
    familyFilter_->addItem(QStringLiteral("Все семейства"), QString{});

    genreFilter_ = new QComboBox(this);
    genreFilter_->setMinimumWidth(230);
    genreFilter_->addItem(QStringLiteral("Все жанры"), QString{});

    searchRow->addWidget(new QLabel(QStringLiteral("ПОИСК"), this), 0, 0);
    searchRow->addWidget(search_, 0, 1, 1, 5);
    searchRow->addWidget(new QLabel(QStringLiteral("СЕМЕЙСТВО"), this), 1, 0);
    searchRow->addWidget(familyFilter_, 1, 1);
    searchRow->addWidget(new QLabel(QStringLiteral("ЖАНР"), this), 1, 2);
    searchRow->addWidget(genreFilter_, 1, 3);
    includeAdjacent_ = new QCheckBox(
        QStringLiteral("Показывать смежные и немузыкальные термины"), this);
    includeAdjacent_->setChecked(false);
    searchRow->addWidget(includeAdjacent_, 1, 4, 1, 2);
    layout->addLayout(searchRow);

    table_ = new QTableWidget(this);
    table_->setColumnCount(3);
    table_->setHorizontalHeaderLabels({
        QStringLiteral("FAMILY · СЕМЕЙСТВО"),
        QStringLiteral("GENRE · ЖАНР"),
        QStringLiteral("STYLE · СТИЛЬ")
    });
    table_->verticalHeader()->setVisible(false);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setAlternatingRowColors(true);
    table_->setSortingEnabled(false);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    layout->addWidget(table_, 1);

    resultCount_ = new QLabel(this);
    resultCount_->setObjectName(QStringLiteral("secondaryLabel"));
    layout->addWidget(resultCount_);

    selectionSummary_ = new QLabel(
        QStringLiteral("Выберите стиль, чтобы увидеть статус его поддержки."), this);
    selectionSummary_->setWordWrap(true);
    layout->addWidget(selectionSummary_);

    buttons_ = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    if (auto* acceptButton = buttons_->button(QDialogButtonBox::Ok)) {
        acceptButton->setText(QStringLiteral("Использовать стиль"));
        acceptButton->setEnabled(false);
    }
    buttons_->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Закрыть"));
    layout->addWidget(buttons_);

    QString error;
    if (!loadCatalog(error)) {
        loadError_ = error;
        selectionSummary_->setText(
            QStringLiteral("Не удалось загрузить каталог: %1").arg(error));
        table_->setEnabled(false);
        familyFilter_->setEnabled(false);
        genreFilter_->setEnabled(false);
        search_->setEnabled(false);
        includeAdjacent_->setEnabled(false);
        resultCount_->setText(QStringLiteral("Каталог недоступен."));
        buttons_->button(QDialogButtonBox::Ok)->setEnabled(false);
        connect(buttons_, &QDialogButtonBox::rejected, this, &QDialog::reject);
        return;
    }

    for (int row = 0; row < entries_.size(); ++row) {
        const StyleEntry& entry = entries_.at(row);
        table_->insertRow(row);

        auto* family = new QTableWidgetItem(entry.familyLabel);
        auto* genre = new QTableWidgetItem(entry.genreLabel);
        auto* style = new QTableWidgetItem(entry.styleLabel);
        style->setData(Qt::UserRole, entry.styleId);
        style->setToolTip(describeEntry(entry));
        family->setToolTip(entry.familyLabel);
        genre->setToolTip(entry.genreLabel);

        table_->setItem(row, 0, family);
        table_->setItem(row, 1, genre);
        table_->setItem(row, 2, style);
        table_->setRowHeight(row, 28);
    }

    QMap<QString, QString> familyLabels;
    for (const StyleEntry& entry : entries_) {
        familyLabels.insert(entry.familyLabel, entry.familyId);
    }
    for (auto it = familyLabels.cbegin(); it != familyLabels.cend(); ++it) {
        familyFilter_->addItem(it.key(), it.value());
    }

    rebuildGenreFilter();
    applyFilters();

    connect(search_, &QLineEdit::textChanged, this,
            [this](const QString&) { applyFilters(); });
    connect(familyFilter_, &QComboBox::currentTextChanged, this,
            [this](const QString&) {
                rebuildGenreFilter();
                applyFilters();
            });
    connect(genreFilter_, &QComboBox::currentTextChanged, this,
            [this](const QString&) { applyFilters(); });
    connect(includeAdjacent_, &QCheckBox::toggled, this,
            [this](bool) { applyFilters(); });
    connect(table_, &QTableWidget::currentCellChanged, this,
            [this](int, int, int, int) { updateSelectionSummary(); });
    connect(table_, &QTableWidget::cellDoubleClicked, this,
            [this](int row, int) {
                if (!table_->isRowHidden(row) && table_->item(row, 2)) accept();
            });
    connect(buttons_, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons_, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

bool MusicStyleCatalogDialog::loadCatalog(QString& error) {
    QFile file(QStringLiteral(":/catalog/music-style-catalog.v1.json"));
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    if (file.size() <= 0 || file.size() > MaxCatalogBytes) {
        error = QStringLiteral("Размер встроенного файла каталога вне допустимых границ.");
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error = parseError.errorString().isEmpty()
            ? QStringLiteral("Корневой JSON должен быть объектом.")
            : parseError.errorString();
        return false;
    }

    const QJsonObject root = document.object();
    if (objectString(root, "schema") != QStringLiteral("ventusample.music-style-catalog.v1")) {
        error = QStringLiteral("Версия схемы каталога не поддерживается.");
        return false;
    }

    const QJsonArray familyArray = root.value(QStringLiteral("families")).toArray();
    const QJsonArray genreArray = root.value(QStringLiteral("genres")).toArray();
    const QJsonArray styleArray = root.value(QStringLiteral("styles")).toArray();
    const QJsonArray musicBrainzArray = root.value(QStringLiteral("musicbrainz_genres")).toArray();
    if (familyArray.isEmpty() || genreArray.isEmpty() || styleArray.isEmpty() ||
        musicBrainzArray.size() != 2233) {
        error = QStringLiteral("В каталоге отсутствуют семейства, жанры или стили.");
        return false;
    }

    QHash<QString, QString> familyLabels;
    for (const QJsonValue& value : familyArray) {
        if (!value.isObject()) {
            error = QStringLiteral("Запись музыкального семейства имеет неверный формат.");
            return false;
        }
        const QJsonObject family = value.toObject();
        const QString id = objectString(family, "id");
        const QString label = objectString(family, "label");
        if (id.isEmpty() || label.isEmpty() || familyLabels.contains(id)) {
            error = QStringLiteral("Семейство содержит пустой или повторяющийся идентификатор.");
            return false;
        }
        familyLabels.insert(id, label);
    }

    struct GenreInfo {
        QString familyId;
        QString label;
    };
    QHash<QString, GenreInfo> genreInfo;
    for (const QJsonValue& value : genreArray) {
        if (!value.isObject()) {
            error = QStringLiteral("Запись жанра имеет неверный формат.");
            return false;
        }
        const QJsonObject genre = value.toObject();
        const QString id = objectString(genre, "id");
        const QString familyId = objectString(genre, "family_id");
        const QString label = objectString(genre, "label");
        if (id.isEmpty() || label.isEmpty() || genreInfo.contains(id) ||
            !familyLabels.contains(familyId)) {
            error = QStringLiteral("Жанр содержит повторный ID или неизвестное семейство.");
            return false;
        }
        genreInfo.insert(id, {familyId, label});
    }

    entries_.reserve(styleArray.size() + musicBrainzArray.size());
    QHash<QString, bool> styleIds;
    QHash<QString, int> knownStyleRows;
    const auto normalizedLabel = [](const QString& value) {
        return value.normalized(QString::NormalizationForm_KC)
            .toCaseFolded().simplified();
    };
    for (const QJsonValue& value : styleArray) {
        if (!value.isObject()) {
            error = QStringLiteral("Запись музыкального стиля имеет неверный формат.");
            entries_.clear();
            return false;
        }
        const QJsonObject style = value.toObject();
        StyleEntry entry;
        entry.styleId = objectString(style, "id");
        entry.styleLabel = objectString(style, "label");
        entry.genreId = objectString(style, "genre_id");
        entry.entryKind = objectString(style, "entry_kind");
        entry.generationSupport = objectString(style, "generation_support");
        entry.nativeRendererStyleId = objectString(style, "native_renderer_style_id");
        entry.aliases = stringArray(style.value(QStringLiteral("aliases")));
        entry.classificationConfidence = objectString(
            style.value(QStringLiteral("classification")).toObject(), "confidence");

        const auto genre = genreInfo.constFind(entry.genreId);
        if (entry.styleId.isEmpty() || entry.styleLabel.isEmpty() ||
            styleIds.contains(entry.styleId) || genre == genreInfo.cend()) {
            error = QStringLiteral("Стиль содержит пустой или повторяющийся ID либо неизвестный жанр.");
            entries_.clear();
            return false;
        }
        if (entry.generationSupport != QStringLiteral("native_pattern") &&
            entry.generationSupport != QStringLiteral("catalog_only")) {
            error = QStringLiteral("Стиль содержит неизвестный статус поддержки генератора.");
            entries_.clear();
            return false;
        }
        if (entry.generationSupport == QStringLiteral("native_pattern") &&
            entry.nativeRendererStyleId.isEmpty()) {
            error = QStringLiteral("Нативный профиль не связан с ID рендерера.");
            entries_.clear();
            return false;
        }

        entry.familyId = genre->familyId;
        entry.familyLabel = familyLabels.value(entry.familyId);
        entry.genreLabel = genre->label;
        styleIds.insert(entry.styleId, true);
        const int row = static_cast<int>(entries_.size());
        knownStyleRows.insert(normalizedLabel(entry.styleLabel), row);
        for (const QString& alias : entry.aliases) {
            knownStyleRows.insert(normalizedLabel(alias), row);
        }
        entries_.push_back(std::move(entry));
    }

    QHash<QString, bool> musicBrainzIds;
    for (const QJsonValue& value : musicBrainzArray) {
        if (!value.isObject()) {
            error = QStringLiteral("Запись MusicBrainz имеет неверный формат.");
            entries_.clear();
            return false;
        }

        const QJsonObject genre = value.toObject();
        const QString sourceId = objectString(genre, "id");
        const QString label = objectString(genre, "name");
        const QString genreId = objectString(genre, "genre_id");
        const QString key = normalizedLabel(label);
        const auto parentGenre = genreInfo.constFind(genreId);
        if (sourceId.isEmpty() || label.isEmpty() ||
            musicBrainzIds.contains(sourceId) || parentGenre == genreInfo.cend()) {
            error = QStringLiteral("MusicBrainz: повторный ID, пустое название или неизвестная группа жанров.");
            entries_.clear();
            return false;
        }
        musicBrainzIds.insert(sourceId, true);

        const int existingRow = knownStyleRows.value(key, -1);
        if (existingRow >= 0 && existingRow < entries_.size()) {
            StyleEntry& existing = entries_[existingRow];
            if (existing.styleLabel != label && !existing.aliases.contains(label)) {
                existing.aliases.push_back(label);
            }
            if (!genre.value(QStringLiteral("disambiguation")).toString().trimmed().isEmpty()) {
                existing.disambiguation = genre.value(QStringLiteral("disambiguation")).toString().trimmed();
            }
            if (existing.classificationConfidence.isEmpty()) {
                existing.classificationConfidence =
                    objectString(genre, "classification_confidence");
            }
            continue;
        }

        StyleEntry entry;
        entry.styleId = QStringLiteral("musicbrainz_") + sourceId;
        entry.styleLabel = label;
        entry.disambiguation = genre.value(QStringLiteral("disambiguation")).toString().trimmed();
        entry.classificationConfidence = objectString(genre, "classification_confidence");
        entry.genreId = genreId;
        entry.genreLabel = parentGenre->label;
        entry.familyId = parentGenre->familyId;
        entry.familyLabel = familyLabels.value(entry.familyId);
        entry.generationSupport = QStringLiteral("catalog_only");
        entry.entryKind = objectString(genre, "entry_kind");
        if (entry.entryKind.isEmpty()) entry.entryKind = QStringLiteral("musical_style");

        const int row = static_cast<int>(entries_.size());
        knownStyleRows.insert(key, row);
        entries_.push_back(std::move(entry));
    }

    if (entries_.size() != 2493 || musicBrainzIds.size() != 2233) {
        error = QStringLiteral("Объединённый каталог не прошёл контроль покрытия источников.");
        entries_.clear();
        return false;
    }
    return true;
}

void MusicStyleCatalogDialog::rebuildGenreFilter() {
    const QString previousGenre = genreFilter_->currentData().toString();
    const QString selectedFamily = familyFilter_->currentData().toString();

    QMap<QString, QString> genreLabels;
    for (const StyleEntry& entry : entries_) {
        if (!selectedFamily.isEmpty() && entry.familyId != selectedFamily) continue;
        genreLabels.insert(entry.genreLabel, entry.genreId);
    }

    const QSignalBlocker blocker(genreFilter_);
    genreFilter_->clear();
    genreFilter_->addItem(QStringLiteral("Все жанры"), QString{});
    int restoredIndex = 0;
    for (auto it = genreLabels.cbegin(); it != genreLabels.cend(); ++it) {
        genreFilter_->addItem(it.key(), it.value());
        if (it.value() == previousGenre) restoredIndex = genreFilter_->count() - 1;
    }
    genreFilter_->setCurrentIndex(restoredIndex);
}

void MusicStyleCatalogDialog::applyFilters() {
    const QString query = search_->text().trimmed();
    const QString familyId = familyFilter_->currentData().toString();
    const QString genreId = genreFilter_->currentData().toString();
    int visible = 0;
    int visibleNative = 0;

    for (int row = 0; row < entries_.size(); ++row) {
        const StyleEntry& entry = entries_.at(row);
        const bool adjacent = entry.entryKind == QStringLiteral("non_musical_adjacent");
        const bool familyMatches = familyId.isEmpty() || entry.familyId == familyId;
        const bool genreMatches = genreId.isEmpty() || entry.genreId == genreId;
        const bool kindMatches = includeAdjacent_->isChecked() ||
            (!adjacent && entry.entryKind == QStringLiteral("musical_style"));
        bool queryMatches = query.isEmpty();
        if (!queryMatches) {
            queryMatches = entry.familyLabel.contains(query, Qt::CaseInsensitive) ||
                entry.genreLabel.contains(query, Qt::CaseInsensitive) ||
                entry.styleLabel.contains(query, Qt::CaseInsensitive) ||
                entry.disambiguation.contains(query, Qt::CaseInsensitive);
            if (!queryMatches) {
                queryMatches = std::any_of(
                    entry.aliases.cbegin(), entry.aliases.cend(),
                    [&query](const QString& alias) {
                        return alias.contains(query, Qt::CaseInsensitive);
                    });
            }
        }

        const bool visibleRow = familyMatches && genreMatches && kindMatches && queryMatches;
        table_->setRowHidden(row, !visibleRow);
        if (visibleRow) {
            ++visible;
            if (entry.generationSupport == QStringLiteral("native_pattern")) ++visibleNative;
        }
    }

    resultCount_->setText(
        QStringLiteral("Показано %1 из %2 записей · нативных профилей в выборке: %3")
            .arg(visible)
            .arg(entries_.size())
            .arg(visibleNative));

    if (table_->currentRow() >= 0 && table_->isRowHidden(table_->currentRow())) {
        table_->setCurrentCell(-1, -1);
        table_->clearSelection();
    }
    if (table_->currentRow() < 0) {
        for (int row = 0; row < table_->rowCount(); ++row) {
            if (!table_->isRowHidden(row)) {
                table_->setCurrentCell(row, 2);
                table_->selectRow(row);
                break;
            }
        }
    }
    updateSelectionSummary();
    const int selectedRow = table_->currentRow();
    buttons_->button(QDialogButtonBox::Ok)->setEnabled(
        selectedRow >= 0 && !table_->isRowHidden(selectedRow));
}

void MusicStyleCatalogDialog::updateSelectionSummary() const {
    const int row = table_->currentRow();
    if (row < 0 || row >= entries_.size() || table_->isRowHidden(row)) {
        selectionSummary_->setText(
            QStringLiteral("Выберите строку, чтобы увидеть статус поддержки стиля."));
        return;
    }
    selectionSummary_->setText(describeEntry(entries_.at(row)));
}

QString MusicStyleCatalogDialog::describeEntry(const StyleEntry& entry) const {
    if (entry.entryKind == QStringLiteral("non_musical_adjacent")) {
        return QStringLiteral("Смежная немузыкальная запись. Она сохранена в источнике, "
                              "но не является самостоятельным музыкальным стилем.");
    }
    if (entry.generationSupport == QStringLiteral("native_pattern")) {
        return QStringLiteral("Нативный профиль VentuSample: %1. Этот стиль связан с одним "
                              "из существующих ритмических профилей генератора.")
            .arg(entry.nativeRendererStyleId);
    }
    if (entry.entryKind == QStringLiteral("musical_descriptor")) {
        return QStringLiteral("Музыкальный дескриптор. Он доступен для поиска и описания, "
                              "но не объявлен отдельным жанром или нативным ритмическим профилем.");
    }
    QString description = QStringLiteral(
        "Каталожный стиль. Название передаётся как стилевое описание в Music Engine; "
        "отдельный нативный ритмический профиль не заявлен.");
    if (!entry.disambiguation.isEmpty()) {
        description += QStringLiteral(" Пояснение источника: %1").arg(entry.disambiguation);
    }
    if (entry.classificationConfidence == QStringLiteral("low")) {
        description += QStringLiteral(
            " Классификация предварительная — проверьте семейство и жанр.");
    } else if (entry.classificationConfidence == QStringLiteral("medium")) {
        description += QStringLiteral(
            " Классификация эвристическая; допускается редакторское уточнение.");
    }
    return description;
}

bool MusicStyleCatalogDialog::chooseStyle(
    QWidget* parent, QString& style, QString& supportDescription, QString& error) {
    MusicStyleCatalogDialog dialog(parent);
    if (!dialog.loadError_.isEmpty()) {
        error = dialog.loadError_;
        return false;
    }
    if (dialog.exec() != QDialog::Accepted) return false;

    const int row = dialog.table_->currentRow();
    if (row < 0 || row >= dialog.entries_.size() || dialog.table_->isRowHidden(row)) {
        return false;
    }

    const StyleEntry& selected = dialog.entries_.at(row);
    style = selected.styleLabel;
    supportDescription = dialog.describeEntry(selected);
    error.clear();
    return true;
}
