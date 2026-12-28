// SPDX-FileCopyrightText: Copyright 2026 KARichii
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QWidget>

class GRenderWindow;

/// The text box of the Kirby Air Riders debug menu (core/kariders_debug_session.h), drawn like the
/// one in Kirby Air Ride: white capitals on a see-through black box in the picture's top left
/// corner. It never takes the mouse or the focus, and it is only painted when its text changes.
class DebugMenuOverlay : public QWidget {
    Q_OBJECT

public:
    explicit DebugMenuOverlay(GRenderWindow* anchor);

protected:
    void paintEvent(QPaintEvent* event) override;
    void timerEvent(QTimerEvent* event) override;

private:
    GRenderWindow* m_anchor;
    QString m_left;
    QString m_right;
};
