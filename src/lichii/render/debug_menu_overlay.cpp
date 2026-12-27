// SPDX-FileCopyrightText: Copyright 2026 KARichii
// SPDX-License-Identifier: GPL-3.0-or-later

#include "lichii/render/debug_menu_overlay.h"

#include <algorithm>
#include <chrono>
#include <QFontDatabase>
#include <QLinearGradient>
#include <QPainter>

#include "core/kariders_debug_session.h"
#include "lichii/bootmanager.h"
#include "lichii/spotlight/big_picture.h"

namespace {

constexpr auto PollInterval = std::chrono::milliseconds{33};
constexpr int Columns = 30; ///< The box is this many characters wide, longer if a name needs it.

} // namespace

DebugMenuOverlay::DebugMenuOverlay(GRenderWindow* anchor)
    : QWidget(anchor->window(), (Spotlight::IsBigPictureActive() ? Qt::ToolTip : Qt::Tool) |
                                    Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint |
                                    Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus),
      m_anchor(anchor) {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    startTimer(PollInterval);
}

void DebugMenuOverlay::timerEvent(QTimerEvent*) {
    const auto line = Core::KaridersDebugMenu::CurrentText();
    if (!line || !m_anchor->isVisible() || m_anchor->window()->isMinimized()) {
        hide();
        return;
    }

    // The picture can be smaller than the window; its layout counts in the screen's own pixels.
    const qreal ratio = m_anchor->devicePixelRatioF();
    const auto& screen = m_anchor->GetFramebufferLayout().screen;
    const int height = std::max(static_cast<int>(screen.GetHeight() / ratio), 1);
    const QPoint corner{static_cast<int>(screen.left / ratio) + height / 24,
                        static_cast<int>(screen.top / ratio) + height / 24};
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPixelSize(std::max(height / 28, 12));
    font.setBold(true);

    const QString left = QString::fromStdString(line->left).toUpper();
    const QString right = QString::fromStdString(line->right).toUpper();
    const int wanted = static_cast<int>(left.size() + right.size()) + (right.isEmpty() ? 0 : 1);
    const QFontMetrics metrics(font);
    const int character = metrics.horizontalAdvance(QLatin1Char('0'));
    const QRect box{m_anchor->mapToGlobal(corner),
                    QSize{character * (std::max(wanted, Columns) + 2), metrics.height() * 3 / 2}};
    if (left != m_left || right != m_right || font != this->font()) {
        m_left = left;
        m_right = right;
        setFont(font);
        update();
    }
    if (geometry() != box) {
        setGeometry(box);
    }
    show();
}

void DebugMenuOverlay::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    // Dark at the top, clear at the bottom
    QLinearGradient shade(0, 0, 0, height());
    shade.setColorAt(0, QColor(0, 0, 0, 140));
    shade.setColorAt(1, QColor(0, 0, 0, 0));
    painter.fillRect(rect(), shade);
    const int margin = fontMetrics().horizontalAdvance(QLatin1Char('0'));
    const QRect area = rect().adjusted(margin, 0, -margin, 0);
    const auto write = [&](const QRect& place, const QColor& color) {
        painter.setPen(color);
        painter.drawText(place, Qt::AlignLeft | Qt::AlignVCenter, m_left);
        painter.drawText(place, Qt::AlignRight | Qt::AlignVCenter, m_right);
    };
    // A shadow keeps the letters readable where the shade is clear and the game is bright
    const int offset = std::max(font().pixelSize() / 16, 1);
    write(area.translated(offset, offset), Qt::black);
    write(area, Qt::white);
}
