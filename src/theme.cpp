#include "theme.h"
#include <QPainter>
#include <QPixmap>

namespace agenda::theme {

QIcon appIcon() {
    QPixmap image(64, 64);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(kAccent);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(3, 3, 58, 58, 15, 15);

    // Subtle warm paper card accent inside icon
    p.setPen(QPen(QColor("#FFFDF9"), 4, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(18, 21, 46, 21);
    p.drawLine(18, 32, 46, 32);
    p.drawLine(18, 43, 35, 43);

    p.setBrush(QColor("#F3D7BE"));
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(44, 43), 3.5, 3.5);
    return QIcon(image);
}

QString appStyleSheet() {
    return QStringLiteral(R"(
* {
    font-family: "Microsoft YaHei UI", "Segoe UI", sans-serif;
    color: #2E2A25;
}

QMainWindow, QWidget#rootCanvas {
    background-color: #F7F3EC;
}

QStatusBar {
    background-color: #F7F3EC;
    color: #6B645B;
    border-top: 1px solid #E6DFD3;
    font-size: 12px;
}

/* Cards & Surfaces */
QFrame[surfaceCard="true"] {
    background-color: #FFFDF9;
    border: 1px solid #E6DFD3;
    border-radius: 14px;
}

QFrame[glassCard="true"] {
    background-color: rgba(255, 253, 249, 198);
    border: 1px solid rgba(224, 214, 199, 210);
    border-radius: 12px;
}

QFrame#nextSessionCard {
    background-color: #F9EFE6;
    border: 1px solid #E8C9AE;
    border-radius: 14px;
}

QFrame#emptyAgendaCard {
    background-color: #FFFDF9;
    border: 1px dashed #D5CBB8;
    border-radius: 16px;
}

QFrame[sessionCard="true"] {
    background-color: #FFFDF9;
    border: 1px solid #E6DFD3;
    border-radius: 14px;
}

QFrame[sessionCard="true"]:hover {
    border: 1px solid #D5CBB8;
    background-color: #FFFEFC;
}

QFrame[sessionCard="true"][isNext="true"] {
    background-color: #FDF8F3;
    border: 1px solid #E3C2A3;
}

QFrame[sessionCard="true"][cardMuted="true"] {
    background-color: #FAF7F2;
    border: 1px solid #EAE3D8;
}

/* Buttons */
QPushButton {
    background-color: #FFFDF9;
    color: #2E2A25;
    border: 1px solid #DDD4C6;
    border-radius: 9px;
    padding: 7px 14px;
    font-size: 13px;
    font-weight: 500;
}

QPushButton:hover {
    background-color: #EFEAE0;
    border-color: #CFC3B0;
}

QPushButton:pressed {
    background-color: #E5DDD0;
}

QPushButton:disabled {
    color: #B4ABA0;
    background-color: #F4F0E8;
    border-color: #E8E1D6;
}

QPushButton[primary="true"] {
    background-color: #B86B35;
    color: #FFFDF9;
    border: 1px solid #A85E2B;
    border-radius: 10px;
    padding: 8px 18px;
    font-size: 13px;
    font-weight: 600;
}

QPushButton[primary="true"]:hover {
    background-color: #A05A29;
    border-color: #915022;
}

QPushButton[primary="true"]:pressed {
    background-color: #8B4D22;
}

QPushButton[completedPrimary="true"] {
    background-color: #3D6B52;
    color: #FFFDF9;
    border: 1px solid #325944;
    border-radius: 10px;
    padding: 8px 16px;
    font-size: 13px;
    font-weight: 600;
}

QPushButton[completedPrimary="true"]:hover {
    background-color: #325944;
    border-color: #294A38;
}

QPushButton[completedPrimary="true"]:pressed {
    background-color: #284836;
}

QPushButton[ghost="true"] {
    background-color: transparent;
    border: 1px solid transparent;
    color: #6B645B;
    border-radius: 8px;
    padding: 5px 10px;
    font-size: 12px;
}

QPushButton[ghost="true"]:hover {
    background-color: #EFEAE0;
    color: #2E2A25;
}

QPushButton[ghost="true"]:pressed {
    background-color: #E5DDD0;
}

QPushButton[dangerGhost="true"] {
    background-color: transparent;
    border: 1px solid transparent;
    color: #8D6A62;
    border-radius: 8px;
    padding: 5px 10px;
    font-size: 12px;
}

QPushButton[dangerGhost="true"]:hover {
    background-color: #FBECE9;
    color: #B44335;
}

QPushButton[navBtn="true"] {
    background-color: #FFFDF9;
    border: 1px solid #DDD4C6;
    border-radius: 8px;
    padding: 5px 10px;
    font-size: 13px;
    font-weight: 600;
    color: #5A534A;
}

QPushButton[navBtn="true"]:hover {
    background-color: #EFEAE0;
    border-color: #CFC3B0;
    color: #2E2A25;
}

QPushButton[chip="true"] {
    background-color: rgba(255, 253, 249, 220);
    color: #5A534A;
    border: 1px solid #DDD4C6;
    border-radius: 11px;
    min-height: 24px;
    padding: 2px 11px;
    font-size: 12px;
    font-weight: 500;
}

QPushButton[chip="true"]:hover {
    background-color: #F4EDE2;
    border-color: #CBBBA4;
}

QPushButton[chip="true"]:checked {
    background-color: #B86B35;
    color: #FFFDF9;
    border-color: #A05A29;
    font-weight: 600;
}

QPushButton[dayPill="true"] {
    background-color: rgba(255, 253, 249, 210);
    color: #5A534A;
    border: 1px solid #DDD4C6;
    border-radius: 16px;
    min-width: 32px;
    max-width: 32px;
    min-height: 32px;
    max-height: 32px;
    padding: 0px;
    font-size: 13px;
    font-weight: 500;
}

QPushButton[dayPill="true"]:hover {
    background-color: #F4EDE2;
    border-color: #CBBBA4;
}

QPushButton[dayPill="true"]:checked {
    background-color: #B86B35;
    color: #FFFDF9;
    border: 1px solid #A85E2B;
    font-weight: 600;
}

QPushButton[dayPill="true"]:checked:hover {
    background-color: #A05A29;
    border-color: #915022;
}

QPushButton[dayPill="true"]:checked:pressed {
    background-color: #8B4D22;
}

QPushButton[dayPill="true"]:disabled {
    background-color: rgba(239, 234, 224, 150);
    color: #B4ABA0;
    border-color: #E6DFD3;
}

QPushButton[scopeCard="true"] {
    background-color: rgba(255, 253, 249, 205);
    border: 1px solid #DDD4C6;
    border-radius: 12px;
    padding: 12px 14px;
    text-align: left;
}

QPushButton[scopeCard="true"]:hover {
    background-color: #F9EFE6;
    border-color: #D9A982;
}

QPushButton[scopeCard="true"][dangerScope="true"]:hover {
    background-color: #FBECE9;
    border-color: #E2A89F;
}

/* Inputs */
QLineEdit, QTimeEdit, QDateEdit, QSpinBox, QPlainTextEdit, QComboBox {
    background-color: rgba(255, 253, 249, 235);
    color: #2E2A25;
    border: 1px solid #DDD4C6;
    border-radius: 9px;
    padding: 6px 10px;
    font-size: 13px;
    selection-background-color: #E8C9AE;
    selection-color: #2E2A25;
}

QLineEdit:focus, QTimeEdit:focus, QDateEdit:focus, QSpinBox:focus, QPlainTextEdit:focus, QComboBox:focus {
    border: 1.5px solid #B86B35;
    background-color: #FFFDF9;
}

QLineEdit:disabled, QTimeEdit:disabled, QDateEdit:disabled, QSpinBox:disabled, QPlainTextEdit:disabled, QComboBox:disabled {
    background-color: rgba(239, 234, 224, 170);
    color: #9A9185;
    border-color: #E6DFD3;
}

QComboBox::drop-down {
    subcontrol-origin: padding;
    subcontrol-position: top right;
    width: 24px;
    border: none;
    background: transparent;
}

QComboBox::down-arrow {
    width: 0px;
    height: 0px;
    border-left: 4px solid transparent;
    border-right: 4px solid transparent;
    border-top: 5px solid #6B645B;
}

QTimeEdit::up-button, QTimeEdit::down-button,
QDateEdit::up-button, QDateEdit::down-button,
QSpinBox::up-button, QSpinBox::down-button {
    width: 20px;
    border: none;
    border-left: 1px solid #EAE2D6;
    background: transparent;
}

QTimeEdit::up-arrow, QDateEdit::up-arrow, QSpinBox::up-arrow {
    width: 0px;
    height: 0px;
    border-left: 4px solid transparent;
    border-right: 4px solid transparent;
    border-bottom: 4px solid #6B645B;
}

QTimeEdit::down-arrow, QDateEdit::down-arrow, QSpinBox::down-arrow {
    width: 0px;
    height: 0px;
    border-left: 4px solid transparent;
    border-right: 4px solid transparent;
    border-top: 4px solid #6B645B;
}

QTimeEdit::up-button:hover, QTimeEdit::down-button:hover,
QDateEdit::up-button:hover, QDateEdit::down-button:hover,
QSpinBox::up-button:hover, QSpinBox::down-button:hover {
    background: #EFEAE0;
}

QComboBox QAbstractItemView {
    background-color: #FFFDF9;
    border: 1px solid #D5CBB8;
    border-radius: 8px;
    padding: 4px;
    selection-background-color: #F4EAE0;
    selection-color: #2E2A25;
    outline: 0;
}

/* Status Pill Comboboxes */
QComboBox[statusRole="pending"] {
    background-color: #F6EFE6;
    color: #8C6A4A;
    border: 1px solid #E5D4BE;
    border-radius: 13px;
    padding: 4px 10px;
    font-size: 12px;
    font-weight: 600;
}

QComboBox[statusRole="completed"] {
    background-color: #EBF3EE;
    color: #3D6B52;
    border: 1px solid #C8DFD0;
    border-radius: 13px;
    padding: 4px 10px;
    font-size: 12px;
    font-weight: 600;
}

QComboBox[statusRole="skipped"] {
    background-color: #EFECE6;
    color: #7A7269;
    border: 1px solid #DCD5CA;
    border-radius: 13px;
    padding: 4px 10px;
    font-size: 12px;
    font-weight: 600;
}

QCheckBox {
    spacing: 8px;
    color: #2E2A25;
    font-size: 13px;
}

QCheckBox::indicator {
    width: 17px;
    height: 17px;
    border-radius: 5px;
    border: 1px solid #CFC3B0;
    background-color: #FFFDF9;
}

QCheckBox::indicator:checked {
    background-color: #B86B35;
    border-color: #A05A29;
}

/* Progress Bar */
QProgressBar {
    background-color: #EFEAE0;
    border: none;
    border-radius: 4px;
    height: 8px;
    text-align: center;
}

QProgressBar::chunk {
    background-color: #3D6B52;
    border-radius: 4px;
}

QProgressBar#countdownProgress::chunk {
    background-color: #B86B35;
    border-radius: 4px;
}

QProgressBar#countdownProgress[finished="true"]::chunk {
    background-color: #3D6B52;
    border-radius: 4px;
}

/* ScrollArea & ScrollBars */
QScrollArea {
    background: transparent;
    border: none;
}

QScrollArea > QWidget > QWidget {
    background: transparent;
}

QScrollBar:vertical {
    background: transparent;
    width: 8px;
    margin: 4px 0px;
}

QScrollBar::handle:vertical {
    background: #D9CFC0;
    border-radius: 4px;
    min-height: 28px;
}

QScrollBar::handle:vertical:hover {
    background: #C4B7A4;
}

QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
    background: transparent;
    height: 0px;
}

/* Calendar Navigation Bar */
QCalendarWidget QWidget#qt_calendar_navigationbar {
    background-color: #FFFDF9;
    border-bottom: 1px solid #EFEAE0;
    padding: 4px 2px;
}

QCalendarWidget QToolButton {
    color: #2E2A25;
    background-color: transparent;
    border: none;
    border-radius: 7px;
    padding: 4px 8px;
    font-size: 13px;
    font-weight: 600;
}

QCalendarWidget QToolButton:hover {
    background-color: #EFEAE0;
}

QCalendarWidget QToolButton::menu-indicator {
    image: none;
}

QCalendarWidget QSpinBox {
    background-color: #FFFDF9;
    border: 1px solid #DDD4C6;
    border-radius: 6px;
    padding: 2px 6px;
}

QCalendarWidget QAbstractItemView:enabled {
    background-color: #FFFDF9;
    color: #2E2A25;
    selection-background-color: transparent;
    selection-color: #FFFDF9;
    outline: 0;
    border: none;
}

/* Menus */
QMenu {
    background-color: #FFFDF9;
    border: 1px solid #DDD4C6;
    border-radius: 10px;
    padding: 5px;
}

QMenu::item {
    padding: 7px 18px;
    border-radius: 6px;
    color: #2E2A25;
    font-size: 13px;
}

QMenu::item:selected {
    background-color: #F4EAE0;
}

QMenu::separator {
    height: 1px;
    background-color: #E6DFD3;
    margin: 4px 8px;
}
)");
}

} // namespace agenda::theme
