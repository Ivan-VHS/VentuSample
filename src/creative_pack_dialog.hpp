#pragma once

#include <QDialog>

#include <thread>

namespace ventu { struct CreativePromptRecipe; }

class QCheckBox;
class QComboBox;
class QLineEdit;
class QPushButton;
class QLabel;
class QSpinBox;
class QSlider;
class QPlainTextEdit;

class CreativePackDialog final : public QDialog {
    Q_OBJECT
public:
    explicit CreativePackDialog(QWidget* parent = nullptr);
    ~CreativePackDialog() override;

private:
    ventu::CreativePromptRecipe promptRecipe() const;
    void composePrompt();
    void chooseReference();
    void chooseOutput();
    void updateModeControls();
    void generate();

    QLineEdit* concept_{};
    QLineEdit* mood_{};
    QLineEdit* sampleTexture_{};
    QLineEdit* drumFeel_{};
    QLineEdit* bassCharacter_{};
    QLineEdit* arrangement_{};
    QSlider* energy_{};
    QSlider* swing_{};
    QSlider* grit_{};
    QSlider* punch_{};
    QPlainTextEdit* positivePrompt_{};
    QPlainTextEdit* negativePrompt_{};
    QLineEdit* packName_{};
    QComboBox* domain_{};
    QComboBox* mode_{};
    QComboBox* style_{};
    QComboBox* scale_{};
    QComboBox* key_{};
    QComboBox* timbre_{};
    QComboBox* sampleRate_{};
    QSpinBox* bpm_{};
    QSpinBox* bars_{};
    QSpinBox* variations_{};
    QSpinBox* seed_{};
    QLineEdit* referencePath_{};
    QLineEdit* outputPath_{};
    QCheckBox* includeMusic_{};
    QCheckBox* includeStems_{};
    QCheckBox* includeMidi_{};
    QCheckBox* includeOneShots_{};
    QCheckBox* includeCineForge_{};
    QPushButton* generateButton_{};
    QPushButton* closeButton_{};
    QLabel* status_{};
    std::thread worker_;
};
