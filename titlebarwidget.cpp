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
#include "titlebarwidget.h"
#include "applicationpaths.h"
#include <QApplication>
#include <QMouseEvent>
#include <QPushButton>

TitleBarWidget::TitleBarWidget(QWidget *parent, Configuration config) : QWidget(parent) {
    // Create a layout for the title bar
    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(5, 0, 5, 0); // Adjust margins as needed

    // Set the application icon
    QString imagePath_ = ApplicationPaths::image("Icon.ico");

    // Add your app icon
    QLabel *iconLabel = new QLabel(this);
    QPixmap iconPixmap(imagePath_); // Load your icon image
    iconLabel->setPixmap(iconPixmap.scaled(30, 30, Qt::KeepAspectRatio, Qt::SmoothTransformation)); // Set icon size
    layout->addWidget(iconLabel);

    this->setStyleSheet(
        "TitleBarWidget { background-color: #f0f0f0; color: #000000; }"
        "QLabel { color: #000000; }"
        "QPushButton {"
        "  background-color: #f0f0f0;"
        "  color: #000000;"
        "  border: 1px solid #b8b8b8;"
        "  border-radius: 2px;"
        "}"
        "QPushButton:hover { background-color: #e0e0e0; }"
        "QPushButton:pressed { background-color: #d0d0d0; }"
    );

    // Add your app title
    m_titleLabel = new QLabel("SeePU : Software Power Usage", this);
    QFont font = m_titleLabel->font();
    font.setBold(true); // Set the title font to bold
    m_titleLabel->setFont(font);
    layout->addWidget(m_titleLabel, 1); // Expand the title label to take available space

    if(!config.getBooleanValue("Forced_feedback"))
    {
        // Add minimize button
        QPushButton *minimizeButton = new QPushButton("-", this);
        minimizeButton->setFixedSize(30, 30); // Set button size
        layout->addWidget(minimizeButton);

        // Connect the minimize button signal to the slot to minimize the window
        connect(minimizeButton, &QPushButton::clicked, this, &TitleBarWidget::minimizeWindow);

        // Add close button
        QPushButton *closeButton = new QPushButton("x", this);
        closeButton->setFixedSize(30, 30); // Set button size
        layout->addWidget(closeButton);

        // Connect the close button signal to the slot to close the window
        connect(closeButton, &QPushButton::clicked, window(), &QWidget::close);
    }
}

void TitleBarWidget::minimizeWindow() {
    if (window()) {
        window()->showMinimized();
    }
}

void TitleBarWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        // Record the initial position of the mouse relative to the window
        m_mouseClickPos = event->globalPosition();
        m_windowPos = window()->frameGeometry().topLeft();
    }
}

void TitleBarWidget::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton) {
        // Calculate the new window position based on mouse movement
        QPointF delta = event->globalPosition() - m_mouseClickPos;
        window()->move(m_windowPos + delta.toPoint());
    }
}

void TitleBarWidget::mouseReleaseEvent(QMouseEvent *event) {
    // Reset temporary variables
    m_mouseClickPos = QPointF();
    m_windowPos = QPoint();

    // Update UI if necessary
    update();

    // Call the base class implementation for additional cleanup
    QWidget::mouseReleaseEvent(event);
}

void TitleBarWidget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    // Ensure that the window does not exceed its maximum size
    if (window()->size().width() > window()->maximumWidth()) {
        window()->resize(window()->maximumWidth(), window()->height());
    }
    if (window()->size().height() > window()->maximumHeight()) {
        window()->resize(window()->width(), window()->maximumHeight());
    }
}
