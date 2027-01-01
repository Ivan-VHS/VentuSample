#pragma once

#include <QDialog>
#include <QString>
#include <QStringList>
#include <QVector>

class QCheckBox;
class QComboBox;
class QDialogButtonBox;
class QLabel;
class QLineEdit;
class QTableWidget;

class MusicStyleCatalogDialog final : public QDialog {
public:
    explicit MusicStyleCatalogDialog(QWidget* parent = nullptr);

    static bool chooseStyle(QWidget* parent, QString& style,
                            QString& supportDescription, QString& error);

private:
    struct StyleEntry {
        QString familyId;
        QString familyLabel;
        QString genreId;
        QString genreLabel;
        QString styleId;
        QString styleLabel;
        QStringList aliases;
        QString entryKind;
        QString generationSupport;
        QString nativeRendererStyleId;
        QString disambiguation;
        QString classificationConfidence;
    };

    bool loadCatalog(QString& error);
    void rebuildGenreFilter();
    void applyFilters();
    void updateSelectionSummary() const;
    QString describeEntry(const StyleEntry& entry) const;

    QComboBox* familyFilter_{};
    QComboBox* genreFilter_{};
    QLineEdit* search_{};
    QCheckBox* includeAdjacent_{};
    QTableWidget* table_{};
    QLabel* resultCount_{};
    QLabel* selectionSummary_{};
    QDialogButtonBox* buttons_{};

    QVector<StyleEntry> entries_;
    QString loadError_;
};
