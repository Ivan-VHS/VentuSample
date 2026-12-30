#pragma once

#include <QCheckBox>
#include <QColor>
#include <QGroupBox>
#include <QPushButton>
#include <QSlider>
#include <QWidget>

class QPaintEvent;

namespace ventu::ui_materials {

struct MaterialPalette {
    QColor page{"#050505"};
    QColor panel{"#141414"};
    QColor text{"#FFFFFF"};
    QColor muted{"#B8B8B8"};
    QColor edge{"#3A3A3A"};
    QColor accent{"#FFD600"};
    QColor accentHover{"#FFE66E"};
    QColor focus{"#FFD600"};
};

class MaterialSurface {
public:
    virtual ~MaterialSurface() = default;
    virtual void setMaterialPalette(const MaterialPalette& palette) = 0;
};

class MaterialChassis final : public QWidget, public MaterialSurface {
public:
    explicit MaterialChassis(QWidget* parent = nullptr);
    void setMaterialPalette(const MaterialPalette& palette) override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    MaterialPalette palette_;
};

class MaterialGroupBox final : public QGroupBox, public MaterialSurface {
public:
    explicit MaterialGroupBox(const QString& title, QWidget* parent = nullptr);
    void setMaterialPalette(const MaterialPalette& palette) override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    MaterialPalette palette_;
};

class MaterialButton final : public QPushButton, public MaterialSurface {
public:
    explicit MaterialButton(const QString& text, QWidget* parent = nullptr);
    void setMaterialPalette(const MaterialPalette& palette) override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    MaterialPalette palette_;
};

class MaterialSlider final : public QSlider, public MaterialSurface {
public:
    explicit MaterialSlider(Qt::Orientation orientation, QWidget* parent = nullptr);
    void setMaterialPalette(const MaterialPalette& palette) override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    MaterialPalette palette_;
};

class MaterialToggle final : public QCheckBox, public MaterialSurface {
public:
    explicit MaterialToggle(const QString& text, QWidget* parent = nullptr);
    void setMaterialPalette(const MaterialPalette& palette) override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    MaterialPalette palette_;
};

} // namespace ventu::ui_materials
