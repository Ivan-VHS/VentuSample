#include "material_widgets.hpp"

#include <QFontMetrics>
#include <QIcon>
#include <QLinearGradient>
#include <QPaintEvent>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QStyle>
#include <QStyleOptionButton>
#include <QStyleOptionSlider>
#include <QStyleOptionButton>

#include <algorithm>
#include <cstdint>

namespace ventu::ui_materials {
namespace {

QPixmap brushedTexture() {
    static const QPixmap texture = [] {
        QPixmap image(128, 128);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        for (int y = 0; y < 128; y += 2) {
            const int alpha = (y % 8 == 0) ? 14 : 5;
            painter.setPen(QColor(255, 245, 242, alpha));
            painter.drawLine(0, y, 127, y);
        }

        std::uint32_t seed = 0x43524154u;
        for (int point = 0; point < 1900; ++point) {
            seed = seed * 1664525u + 1013904223u;
            const int x = static_cast<int>((seed >> 8u) & 127u);
            seed = seed * 1664525u + 1013904223u;
            const int y = static_cast<int>((seed >> 8u) & 127u);
            const int alpha = 3 + static_cast<int>((seed >> 28u) & 7u);
            painter.setPen(QColor(255, 245, 242, alpha));
            painter.drawPoint(x, y);
        }
        return image;
    }();
    return texture;
}

QPixmap powderTexture() {
    static const QPixmap texture = [] {
        QPixmap image(96, 96);
        image.fill(Qt::transparent);
        QPainter painter(&image);

        std::uint32_t seed = 0x56454e54u;
        for (int point = 0; point < 2600; ++point) {
            seed = seed * 1103515245u + 12345u;
            const int x = static_cast<int>((seed >> 9u) % 96u);
            seed = seed * 1103515245u + 12345u;
            const int y = static_cast<int>((seed >> 9u) % 96u);
            const int alpha = 4 + static_cast<int>((seed >> 27u) & 7u);
            const bool highlight = (seed & 1u) != 0u;
            painter.setPen(highlight
                ? QColor(255, 238, 235, alpha)
                : QColor(0, 0, 0, alpha + 2));
            painter.drawPoint(x, y);
        }
        return image;
    }();
    return texture;
}

QColor translucent(QColor color, int alpha) {
    color.setAlpha(alpha);
    return color;
}

void drawTexture(QPainter& painter, const QRectF& bounds, bool brushed) {
    painter.save();
    QPainterPath clip;
    clip.addRoundedRect(bounds, 9.0, 9.0);
    painter.setClipPath(clip);
    // Keep texture tactile but quiet: polished surfaces should not compete with the signal.
    painter.setOpacity(brushed ? 0.42 : 0.30);
    painter.drawTiledPixmap(bounds, brushed ? brushedTexture() : powderTexture());
    painter.restore();
}

void drawFastener(QPainter& painter, const QPointF& center, qreal radius,
                  const QColor& metal) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF shadow(center.x() - radius, center.y() - radius + 1.4,
                        radius * 2.0, radius * 2.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 175));
    painter.drawEllipse(shadow);

    const QRectF head(center.x() - radius, center.y() - radius,
                      radius * 2.0, radius * 2.0);
    QRadialGradient face(center.x() - radius * 0.32, center.y() - radius * 0.42,
                         radius * 2.2);
    face.setColorAt(0.0, metal.lighter(185));
    face.setColorAt(0.38, metal.lighter(125));
    face.setColorAt(0.78, metal.darker(112));
    face.setColorAt(1.0, metal.darker(185));
    painter.setBrush(face);
    painter.setPen(QPen(metal.darker(210), 0.8));
    painter.drawEllipse(head);

    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(translucent(metal.lighter(205), 150), 0.65));
    painter.drawArc(head.adjusted(0.6, 0.6, -0.6, -0.6), 35 * 16, 112 * 16);

    painter.setPen(QPen(QColor(34, 22, 22, 220), 1.25, Qt::SolidLine,
                        Qt::RoundCap));
    painter.drawLine(QPointF(center.x() - radius * 0.42, center.y() - radius * 0.36),
                     QPointF(center.x() + radius * 0.42, center.y() + radius * 0.36));
    painter.setPen(QPen(QColor(255, 245, 238, 115), 0.55));
    painter.drawLine(QPointF(center.x() - radius * 0.35, center.y() - radius * 0.48),
                     QPointF(center.x() + radius * 0.32, center.y() + radius * 0.18));
    painter.restore();
}

QLinearGradient verticalGradient(const QRectF& bounds, const QColor& top,
                                 const QColor& middle, const QColor& bottom) {
    QLinearGradient gradient(bounds.topLeft(), bounds.bottomLeft());
    gradient.setColorAt(0.0, top);
    gradient.setColorAt(0.48, middle);
    gradient.setColorAt(1.0, bottom);
    return gradient;
}

void drawRaisedCap(QPainter& painter, const QRectF& bounds, const QColor& base,
                   bool pressed, qreal radius) {
    const QRectF shadow = bounds.translated(0.0, pressed ? 0.8 : 2.8);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, pressed ? 90 : 175));
    painter.drawRoundedRect(shadow, radius, radius);

    const QColor top = pressed ? base.darker(112) : base.lighter(165);
    const QColor middle = pressed ? base : base.lighter(122);
    const QColor bottom = pressed ? base.lighter(108) : base.darker(142);
    painter.setBrush(verticalGradient(bounds, top, middle, bottom));
    painter.setPen(QPen(base.darker(215), 1.0));
    painter.drawRoundedRect(bounds, radius, radius);

    const QRectF face = bounds.adjusted(1.6, 1.4, -1.6, -1.8);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(translucent(base.lighter(205), pressed ? 58 : 155), 0.8));
    painter.drawLine(face.topLeft() + QPointF(radius * 0.55, 0.3),
                     face.topRight() - QPointF(radius * 0.55, 0.3));
    painter.setPen(QPen(translucent(base.darker(230), pressed ? 70 : 190), 0.9));
    painter.drawLine(face.bottomLeft() + QPointF(radius * 0.55, -0.2),
                     face.bottomRight() - QPointF(radius * 0.55, -0.2));
}

} // namespace

MaterialChassis::MaterialChassis(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("materialChassis"));
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setAttribute(Qt::WA_StyledBackground, false);
    setAutoFillBackground(false);
}

void MaterialChassis::setMaterialPalette(const MaterialPalette& palette) {
    palette_ = palette;
    update();
}

void MaterialChassis::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), palette_.page);

    const QRectF body = QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0);
    painter.setPen(QPen(palette_.edge, 1.0));
    painter.setBrush(verticalGradient(body, palette_.panel.lighter(112),
                                      palette_.panel, palette_.page));
    painter.drawRoundedRect(body, 16.0, 16.0);

    const QRectF inner = body.adjusted(1.4, 1.4, -1.4, -1.4);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(translucent(palette_.text, 24), 0.8));
    painter.drawRoundedRect(inner, 14.0, 14.0);

    painter.setPen(QPen(translucent(palette_.accent, 155), 1.5));
    painter.drawLine(QPointF(inner.left() + 18.0, inner.top() + 1.0),
                     QPointF(inner.left() + std::min<qreal>(150.0, inner.width() * 0.22),
                             inner.top() + 1.0));
}

MaterialGroupBox::MaterialGroupBox(const QString& title, QWidget* parent)
    : QGroupBox(title, parent) {
    setObjectName(QStringLiteral("materialPanel"));
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    setAttribute(Qt::WA_StyledBackground, false);
    setAutoFillBackground(false);
}

void MaterialGroupBox::setMaterialPalette(const MaterialPalette& palette) {
    palette_ = palette;
    update();
}

void MaterialGroupBox::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), palette_.page);

    const QRectF body = QRectF(rect()).adjusted(1.0, 7.0, -1.0, -1.0);
    painter.setPen(QPen(palette_.edge, 1.0));
    painter.setBrush(verticalGradient(body, palette_.panel.lighter(112),
                                      palette_.panel, palette_.page));
    painter.drawRoundedRect(body, 13.0, 13.0);

    const QRectF inner = body.adjusted(1.2, 1.2, -1.2, -1.2);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(translucent(palette_.text, 20), 0.7));
    painter.drawRoundedRect(inner, 11.0, 11.0);

    const QFont titleFont = font();
    QFont displayFont = titleFont;
    displayFont.setBold(true);
    displayFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.35);
    const QFontMetrics metrics(displayFont);
    const QRectF titlePlate(18.0, 0.0,
                            metrics.horizontalAdvance(title()) + 18.0,
                            std::max(20, metrics.height() + 2));
    painter.setPen(Qt::NoPen);
    painter.setBrush(palette_.page);
    painter.drawRoundedRect(titlePlate, 4.0, 4.0);
    painter.setFont(displayFont);
    painter.setPen(palette_.muted);
    painter.drawText(titlePlate.adjusted(8.0, 0.0, -5.0, 0.0),
                     Qt::AlignVCenter | Qt::AlignLeft, title());

    painter.setPen(QPen(palette_.accent, 1.6));
    painter.drawLine(QPointF(titlePlate.right() + 10.0, titlePlate.center().y()),
                     QPointF(std::min(inner.right() - 14.0, titlePlate.right() + 84.0),
                             titlePlate.center().y()));
}

MaterialButton::MaterialButton(const QString& text, QWidget* parent)
    : QPushButton(text, parent) {
    setObjectName(QStringLiteral("materialButton"));
    setAttribute(Qt::WA_Hover, true);
    setAttribute(Qt::WA_StyledBackground, false);
    setMinimumHeight(42);
    setCursor(Qt::PointingHandCursor);
    setAutoDefault(false);
    setDefault(false);
}

void MaterialButton::setMaterialPalette(const MaterialPalette& palette) {
    palette_ = palette;
    update();
}

void MaterialButton::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const bool enabled = isEnabled();
    const bool pressed = isDown();
    const bool primary = objectName() == QStringLiteral("primaryButton");
    const bool danger = objectName() == QStringLiteral("dangerButton");
    const bool selected = isCheckable() && isChecked();
    const bool activeAccent = primary || selected;
    const QRectF body = QRectF(rect()).adjusted(1.5, 1.5, -1.5, -2.0);

    QColor fill = activeAccent ? palette_.accent : palette_.panel.lighter(underMouse() ? 132 : 108);
    if (danger) fill = palette_.panel.lighter(underMouse() ? 132 : 108);
    if (!enabled) fill = palette_.page.darker(108);
    if (pressed) fill = fill.darker(108);
    if (underMouse() && activeAccent && enabled) fill = palette_.accentHover;

    const QColor edge = !enabled ? palette_.edge.darker(110)
        : (underMouse() ? palette_.accent : palette_.edge);
    painter.setPen(QPen(edge, 1.0));
    painter.setBrush(fill);
    painter.drawRoundedRect(body, 9.0, 9.0);

    if (activeAccent && enabled) {
        painter.setPen(QPen(translucent(palette_.text, 48), 0.7));
        painter.drawLine(QPointF(body.left() + 12.0, body.top() + 1.0),
                         QPointF(body.right() - 12.0, body.top() + 1.0));
    }

    if (hasFocus()) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(palette_.focus, 1.5));
        painter.drawRoundedRect(body.adjusted(3.0, 3.0, -3.0, -3.0), 7.0, 7.0);
    }

    const bool lampOn = isCheckable() && isChecked();
    const QColor labelColor = !enabled ? palette_.muted
        : ((primary || (selected && !danger)) ? palette_.page : palette_.text);
    painter.setPen(labelColor);
    painter.setFont(font());

    QRect textRect = body.toRect().adjusted(10, 1, lampOn ? -20 : -10, -1);
    if (!icon().isNull()) {
        const QSize extent = iconSize();
        const QRect iconRect(textRect.left() + 2,
                             textRect.center().y() - extent.height() / 2,
                             extent.width(), extent.height());
        icon().paint(&painter, iconRect, Qt::AlignCenter,
                     enabled ? QIcon::Normal : QIcon::Disabled);
        textRect.setLeft(iconRect.right() + 7);
    }
    const int flags = static_cast<int>(Qt::AlignCenter)
        | static_cast<int>(Qt::TextShowMnemonic);
    painter.drawText(textRect, flags, text());
}

MaterialSlider::MaterialSlider(Qt::Orientation orientation, QWidget* parent)
    : QSlider(orientation, parent) {
    setObjectName(QStringLiteral("materialSlider"));
    setAttribute(Qt::WA_StyledBackground, false);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    setAttribute(Qt::WA_Hover, true);
    setMinimumHeight(44);
    setMinimumWidth(76);
    setTracking(true);
}

void MaterialSlider::setMaterialPalette(const MaterialPalette& palette) {
    palette_ = palette;
    update();
}

void MaterialSlider::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const bool enabled = isEnabled();
    const bool pressed = isSliderDown();
    QStyleOptionSlider sliderOption;
    initStyleOption(&sliderOption);
    const QColor rail = palette_.page.darker(142);
    const QColor active = enabled ? palette_.accent : palette_.muted.darker(125);
    const QColor knob = enabled ? palette_.text : palette_.muted;

    if (orientation() == Qt::Horizontal) {
        const qreal inset = 14.0;
        const qreal centerY = height() / 2.0;
        const qreal railWidth = std::max<qreal>(1.0, width() - inset * 2.0);
        const qreal range = std::max(1, maximum() - minimum());
        qreal ratio = static_cast<qreal>(sliderPosition() - minimum()) / range;
        ratio = std::clamp(ratio, 0.0, 1.0);
        if (sliderOption.upsideDown) ratio = 1.0 - ratio;

        const QRectF groove(inset, centerY - 3.0, railWidth, 6.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(rail);
        painter.drawRoundedRect(groove, 3.0, 3.0);

        const qreal handleX = inset + ratio * railWidth;
        QRectF filled;
        if (sliderOption.upsideDown) {
            filled = QRectF(handleX, groove.top(), groove.right() - handleX, groove.height());
        } else {
            filled = QRectF(groove.left(), groove.top(), handleX - groove.left(), groove.height());
        }
        if (filled.width() > 0.0) {
            painter.setBrush(active);
            painter.drawRoundedRect(filled, 3.0, 3.0);
        }

        const qreal radius = pressed ? 8.0 : 7.0;
        const QRectF handle(handleX - radius, centerY - radius,
                            radius * 2.0, radius * 2.0);
        painter.setBrush(QColor(0, 0, 0, 105));
        painter.drawEllipse(handle.translated(0.0, 1.5));
        painter.setBrush(knob);
        painter.setPen(QPen(active, 2.0));
        painter.drawEllipse(handle);
        if (hasFocus()) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(palette_.focus, 1.2));
            painter.drawEllipse(handle.adjusted(-3.0, -3.0, 3.0, 3.0));
        }
    } else {
        const qreal inset = 14.0;
        const qreal centerX = width() / 2.0;
        const qreal railHeight = std::max<qreal>(1.0, height() - inset * 2.0);
        const qreal range = std::max(1, maximum() - minimum());
        qreal ratio = static_cast<qreal>(sliderPosition() - minimum()) / range;
        ratio = std::clamp(ratio, 0.0, 1.0);
        if (sliderOption.upsideDown) ratio = 1.0 - ratio;

        const QRectF groove(centerX - 3.0, inset, 6.0, railHeight);
        painter.setPen(Qt::NoPen);
        painter.setBrush(rail);
        painter.drawRoundedRect(groove, 3.0, 3.0);

        const qreal handleY = inset + (1.0 - ratio) * railHeight;
        const QRectF filled(groove.left(), handleY, groove.width(),
                            std::max<qreal>(0.0, groove.bottom() - handleY));
        painter.setBrush(active);
        painter.drawRoundedRect(filled, 3.0, 3.0);

        const qreal radius = pressed ? 8.0 : 7.0;
        const QRectF handle(centerX - radius, handleY - radius,
                            radius * 2.0, radius * 2.0);
        painter.setBrush(QColor(0, 0, 0, 105));
        painter.drawEllipse(handle.translated(0.0, 1.5));
        painter.setBrush(knob);
        painter.setPen(QPen(active, 2.0));
        painter.drawEllipse(handle);
        if (hasFocus()) {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(palette_.focus, 1.2));
            painter.drawEllipse(handle.adjusted(-3.0, -3.0, 3.0, 3.0));
        }
    }
}

MaterialToggle::MaterialToggle(const QString& text, QWidget* parent)
    : QCheckBox(text, parent) {
    setObjectName(QStringLiteral("materialToggle"));
    setAttribute(Qt::WA_Hover, true);
    setAttribute(Qt::WA_StyledBackground, false);
    setCursor(Qt::PointingHandCursor);
}

void MaterialToggle::setMaterialPalette(const MaterialPalette& palette) {
    palette_ = palette;
    update();
}

void MaterialToggle::paintEvent(QPaintEvent*) {
    QStyleOptionButton option;
    initStyleOption(&option);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QRect indicator = style()->subElementRect(QStyle::SE_CheckBoxIndicator, &option, this);
    if (!indicator.isValid() || indicator.isEmpty())
        indicator = QRect(2, (height() - 24) / 2, 42, 24);

    const bool enabled = isEnabled();
    const bool checked = isChecked();
    const QRectF track(indicator.adjusted(0, 1, 0, -1));
    const QColor trackColor = checked ? palette_.accent : palette_.page.darker(138);
    const QColor trackEdge = checked ? palette_.accent : palette_.edge;

    painter.setPen(QPen(trackEdge, 1.0));
    painter.setBrush(enabled ? trackColor : palette_.page.darker(110));
    painter.drawRoundedRect(track, track.height() / 2.0, track.height() / 2.0);

    const qreal knobRadius = track.height() * 0.39;
    const qreal knobX = checked ? track.right() - knobRadius - 2.0
                                : track.left() + knobRadius + 2.0;
    const QPointF knobCenter(knobX, track.center().y());
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 95));
    painter.drawEllipse(knobCenter + QPointF(0.0, 1.0), knobRadius, knobRadius);
    painter.setBrush(checked ? palette_.page : palette_.text);
    painter.setPen(QPen(palette_.edge, 0.7));
    painter.drawEllipse(knobCenter, knobRadius, knobRadius);

    QRect textRect = style()->subElementRect(QStyle::SE_CheckBoxContents, &option, this);
    if (!textRect.isValid() || textRect.isEmpty())
        textRect = QRect(indicator.right() + 10, 0,
                         width() - indicator.right() - 12, height());

    painter.setPen(enabled ? palette_.text : palette_.muted.darker(120));
    painter.setFont(font());
    const int flags = static_cast<int>(Qt::AlignLeft | Qt::AlignVCenter)
        | static_cast<int>(Qt::TextShowMnemonic);
    painter.drawText(textRect, flags, text());

    if (hasFocus()) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(palette_.focus, 1.3));
        painter.drawRoundedRect(indicator.adjusted(-2, -2, 2, 2), 7.0, 7.0);
    }
}

} // namespace ventu::ui_materials
