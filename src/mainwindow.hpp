#pragma once

#include "generator.hpp"
#include "ventu_kernel.hpp"
#include "music_reference.hpp"
#include "composition_rework.hpp"
#include "plugin_manager.hpp"
#include "preset_store.hpp"
#include "ui_motion.hpp"
#include "system_unifier.hpp"
#include "locale_controller.hpp"

#ifdef VENTU_HAS_MULTIMEDIA
#include "audio_player_widget.hpp"
#endif

#include <QMainWindow>

#include <array>
#include <atomic>
#include <optional>
#include <QSettings>
#include <QString>
#include <thread>
#include <vector>

class QAction;
class QCloseEvent;
class QUndoStack;
class QComboBox;
class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QSlider;
class QPlainTextEdit;

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;
    bool runPersistenceSelfTest(QString& error);

protected:
    void closeEvent(QCloseEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    struct ViewSnapshot {
        int tabIndex{};
        QString themeId;
        ventu::ui_motion::Preferences motion;
    };

    void buildUi();
    void wireSystemUnifier();
    void showControlCenter();
    void showMusicStyleCatalog();
    void loadSettings();
    void saveSettings();
    void updateQualityModeControls();
    void applyTheme();
    void applyLocale();
    void showMotionSettings();
    void showCommandPalette();
    void showPlugins(const QString& selected = {});
    void adjustInterfaceFont(int delta);
    void resetInterfaceFont();
    void updateXRayHud();
    void updateBeatSync();
    ventu::Parameters parameters() const;
    void applyParameters(const ventu::Parameters& parameters);
    void applyParametersUndoable(const ventu::Parameters& parameters, const QString& label);
    void savePreset();
    void loadPreset();
    void saveCreativeSession();
    void loadCreativeSession();
    bool saveCreativeSessionToFile(const QString& path, QString& error);
    bool loadCreativeSessionFromFile(const QString& path, QString& error);
    void capturePresetA();
    void capturePresetB();
    void switchPresetSlots();
    void exportMidi();
    void analyzeWavSource();
    void startGeneration();
    QString generationActionLabel() const;
    void startFullSongGeneration();
    void chooseMusicStyleForFullSong();
    void setBusy(bool busy);
    void appendLog(const QString& message);
    static void consumeKernelFeedback(
        void* context, const ventu::kernel::FeedbackEvent& event) noexcept;
    void addChoice(QComboBox* combo, const QStringList& labels, int selected = 0,
                   const QString& accessibleName = {});
    QSlider* addSliderRow(class QGridLayout* grid, int row, const QString& label,
                          int min, int max, int value, QLabel** valueLabel);

    QComboBox* styleBox_{};
    QComboBox* targetBox_{};
    QComboBox* keyBox_{};
    QComboBox* scaleBox_{};
    QComboBox* samplerBox_{};
    QComboBox* timbreBox_{};
    QComboBox* rateBox_{};
    QComboBox* exportFormatBox_{};
    QComboBox* beatPromptExampleBox_{};
    QPlainTextEdit* beatPrompt_{};
    QSpinBox* bpmSpin_{};
    QSpinBox* barsSpin_{};
    QSpinBox* variationsSpin_{};
    QSpinBox* seedSpin_{};
    QSpinBox* snareOffsetSpin_{};
    QDoubleSpinBox* ratioSpin_{};
    QSlider* swingSlider_{};
    QSlider* densitySlider_{};
    QSlider* gritSlider_{};
    QSlider* saturationSlider_{};
    QSlider* stereoSlider_{};
    QSlider* hpSlider_{};
    QSlider* lpSlider_{};
    QLabel* swingValue_{};
    QLabel* densityValue_{};
    QLabel* gritValue_{};
    QLabel* saturationValue_{};
    QLabel* stereoValue_{};
    QLabel* hpValue_{};
    QLabel* lpValue_{};
    QCheckBox* tripletCheck_{};
    QCheckBox* humanizeCheck_{};
    QCheckBox* dustCheck_{};
    QCheckBox* stochasticCheck_{};
    QCheckBox* masteringEnabledCheck_{};
    QCheckBox* livingEnhancementCheck_{};
    QCheckBox* tpdfDitherCheck_{};
    QCheckBox* masteringCheck_{};
    QCheckBox* midiExportCheck_{};
    QCheckBox* normalizePeakCheck_{};
    QCheckBox* maximumQualityCheck_{};
    QCheckBox* generationIntelligenceCheck_{};
    QComboBox* generationIntentBox_{};
    QSpinBox* generationCandidateCountSpin_{};
    QDoubleSpinBox* targetPeakSpin_{};
    QCheckBox* normalizeIntegratedLoudnessCheck_{};
    QDoubleSpinBox* targetIntegratedLufsSpin_{};
    QDoubleSpinBox* maxLoudnessGainSpin_{};
    QDoubleSpinBox* truePeakCeilingSpin_{};
    QSlider* livingWarmthSlider_{};
    QSlider* livingTransientPunchSlider_{};
    QSlider* livingStereoWidthSlider_{};
    QSlider* livingDeHarshSlider_{};
    QLabel* livingWarmthValue_{};
    QLabel* livingTransientPunchValue_{};
    QLabel* livingStereoWidthValue_{};
    QLabel* livingDeHarshValue_{};
    QSlider* stochasticIntensitySlider_{};
    QLabel* stochasticIntensityValue_{};
    QComboBox* stochasticTriggerBox_{};
    QComboBox* stochasticTopologyBox_{};
    std::array<QCheckBox*, 8> stochasticPoolChecks_{};
    ventu::PluginManager pluginManager_{};
    ventu::SystemUnifier systemUnifier_{};
    std::uint64_t systemFeedbackSubscription_{0};
    QComboBox* themeBox_{};
    QComboBox* localeBox_{};
    std::optional<ventu::LocaleController> localeController_;
    QLineEdit* outputPath_{};
    QLineEdit* sourceSamplePath_{};
    QLineEdit* proceduralInstrumentPath_{};
    QSlider* sourceMixSlider_{};
    QSpinBox* sourcePitchSpin_{};
    QComboBox* sourceChopGridBox_{};
    QSlider* referenceInfluenceSlider_{};
    QLabel* referenceInfluenceValue_{};
    QLabel* referenceAnalysisLabel_{};
    QPushButton* analyzeReferenceButton_{};
    QPushButton* applyReferenceButton_{};
    QLabel* sourceMixValue_{};
    QPushButton* generateButton_{};
    QPushButton* compositionButton_{};
    QPushButton* cancelButton_{};
    QPushButton* openFolderButton_{};
    QProgressBar* progress_{};
    QLabel* statusLabel_{};
    QLabel* summaryLabel_{};
    QLabel* beatIndicator_{};
    QTabWidget* tabs_{};
    int dawTabIndex_{-1};
    int cockosTabIndex_{-1};
    int workstationTabIndex_{-1};
    QLabel* inspectorStyle_{};
    QLabel* inspectorTarget_{};
    QLabel* inspectorTempo_{};
    QLabel* inspectorFormat_{};
    QLabel* inspectorOutput_{};
    ventu::ui_motion::DraperyBanner* draperyBanner_{};
    QTimer* beatTimer_{};
    ventu::ui_motion::Preferences motionPreferences_{};
    int interfaceFontSize_{14};
    QListWidget* filesList_{};
    QPlainTextEdit* log_{};
    std::thread worker_;
    std::atomic_bool cancelRequested_{false};
    std::optional<ventu::Parameters> presetA_;
    std::optional<ventu::Parameters> presetB_;
    std::optional<ventu::MusicReferenceProfile> referenceProfile_;
    bool presetShowsA_{true};
    QString lastOutputDirectory_;
    QString fullSongStyle_;
    QString fullSongStyleSupport_;
    QUndoStack* undoStack_{};
};
