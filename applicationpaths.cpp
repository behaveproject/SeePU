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

#include "applicationpaths.h"

#include <QCoreApplication>
#include <QDir>

namespace {
QString resolvedAppDir()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    return appDir.isEmpty() ? QDir::currentPath() : appDir;
}
}

namespace ApplicationPaths {

QString appDir()
{
    return resolvedAppDir();
}

QString configsDir()
{
    return QDir(appDir()).filePath("configs");
}

QString dataDir()
{
    return QDir(appDir()).filePath("data");
}

QString image(const QString& relativePath)
{
    return QDir(appDir()).filePath("images/" + relativePath);
}

}
