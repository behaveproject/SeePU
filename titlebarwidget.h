/*
 * Copyright (c) 2024-2026, Thomas Zaragoza, Université de Pau et des Pays de l'Adour.
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the
 * GNU General Public License v3.0 only (GPL-3.0-only)
 * which accompanies this distribution, and is available at
 * https://www.gnu.org/licenses/gpl-3.0.en.html
 *
 * Author : Thomas Zaragoza
 */

#ifndef TITLEBARWIDGET_H
#define TITLEBARWIDGET_H

#include <QWidget>
#include <QMouseEvent>
#include <QPointF>
#include <QLabel>
#include <QHBoxLayout>
#include <QDir>
#include <configuration.h>

class TitleBarWidget : public QWidget {
    Q_OBJECT

public:
    TitleBarWidget(QWidget *parent,Configuration config);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void minimizeWindow();
    QPointF m_mouseClickPos;
    QPoint m_windowPos;
    QLabel *m_titleLabel;
};

#endif // TITLEBARWIDGET_H
