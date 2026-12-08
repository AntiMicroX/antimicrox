/* antimicrox Gamepad to KB+M event mapper
 * Copyright (C) 2015 Travis Nickles <nickles.travis@gmail.com>
 * Copyright (C) 2020 Jagoda Górska <juliagoda.pl@protonmail.com>
 * Copyright (C) 2020 Paweł Kotiuk <kotiuk@zohomail.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "common.h"

#include <QApplication>
#include <QDebug>
#include <QDirIterator>
#include <QLibraryInfo>
#include <QReadWriteLock>
#include <QRegularExpression>

#ifdef Q_OS_WIN
    #include <QStandardPaths>
#endif

namespace PadderCommon {
QString preferredProfileDir(AntiMicroSettings *settings)
{
    QString lastProfileDir = settings->value("LastProfileDir", "").toString();
    QString defaultProfileDir = settings->value("DefaultProfileDir", "").toString();
    QString lookupDir = QString();

    if (!defaultProfileDir.isEmpty())
    {
        QFileInfo dirinfo(defaultProfileDir);

        if (dirinfo.isDir() && dirinfo.isReadable())
            lookupDir = defaultProfileDir;
    }

    if (lookupDir.isEmpty() && !lastProfileDir.isEmpty())
    {
        QFileInfo dirinfo(lastProfileDir);

        if (dirinfo.isDir() && dirinfo.isReadable())
            lookupDir = lastProfileDir;
    }

    if (lookupDir.isEmpty())
    {
#ifdef Q_OS_WIN
    #ifdef WIN_PORTABLE_PACKAGE
        QString portableProDir = QDir::currentPath().append("/profiles");
        QFileInfo portableProDirInfo(portableProDir);
        if (portableProDirInfo.isDir() && portableProDirInfo.isReadable())
        {
            lookupDir = portableProDir;
        } else
        {
            lookupDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        }
    #else
        lookupDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    #endif
#else
        lookupDir = QDir::homePath();
#endif
    }

    return lookupDir;
}

QStringList parseArgumentsString(const QString &tempString)
{
    bool inside = (!tempString.isEmpty() && tempString.at(0) == QChar('"'));
    QStringList tempList = tempString.split(QRegularExpression("\""), Qt::SkipEmptyParts);
    QStringList finalList = QStringList();
    QStringListIterator iter(tempList);

    while (iter.hasNext())
    {
        QString temp = iter.next();

        if (inside)
            finalList.append(temp);
        else
            finalList.append(temp.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts));
        inside = !inside;
    }

    return finalList;
}

namespace {
bool loadTranslatorFromPaths(QTranslator &translator, const QString &filename, const QStringList &searchPaths)
{
    for (const QString &path : searchPaths)
    {
        if (translator.load(filename, path))
        {
            return true;
        }
    }

    qDebug() << "Could not load translation" << filename << "from paths:" << searchPaths;
    return false;
}
} // namespace

/**
 * @brief Reload base Qt and application translation files.
 * @param qtTranslator Translator for Qt built-in strings (qt_<language>.qm)
 * @param appTranslator Translator for AntiMicroX UI strings (antimicrox_<language>.qm)
 * @param language Language code
 */
void reloadTranslations(QTranslator &qtTranslator, QTranslator &appTranslator, const QString &language)
{
    qApp->removeTranslator(&qtTranslator);

    QStringList qtSearchPaths;
#if defined(Q_OS_UNIX)
    qtSearchPaths << QLibraryInfo::path(QLibraryInfo::TranslationsPath)
                  << QStringLiteral("/app/share/antimicrox/translations");
#elif defined(Q_OS_WIN)
    #ifdef QT_DEBUG
    qtSearchPaths << QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    #endif
    qtSearchPaths << QApplication::applicationDirPath().append("/share/qt/translations");
#endif

    if (loadTranslatorFromPaths(qtTranslator, QStringLiteral("qt_") + language, qtSearchPaths))
    {
        qApp->installTranslator(&qtTranslator);
    }

    qApp->removeTranslator(&appTranslator);

    QStringList appSearchPaths;
#if defined(Q_OS_UNIX)
    appSearchPaths << QApplication::applicationDirPath().append("/../share/antimicrox/translations")
                   << QStringLiteral("/app/share/antimicrox/translations");
#elif defined(Q_OS_WIN)
    appSearchPaths << QApplication::applicationDirPath().append("/share/antimicrox/translations")
                   << QApplication::applicationDirPath().append("/../share/antimicrox/translations");
#endif

    if (loadTranslatorFromPaths(appTranslator, QStringLiteral("antimicrox_") + language, appSearchPaths))
    {
        qApp->installTranslator(&appTranslator);
    }
}

void lockInputDevices() { sdlWaitMutex.lock(); }

void unlockInputDevices() { sdlWaitMutex.unlock(); }

QIcon loadIcon(const QString &name, const QString &fallback_location)
{
    qDebug() << " Application theme has icon named: " << name << " " << QIcon::hasThemeIcon(name);
    QFileInfo f(fallback_location);
    if (!f.exists())
    {
        qWarning() << "file " << fallback_location << " does not exist!";
    }
    return QIcon::fromTheme(name, QIcon(fallback_location));
}

QIcon loadIcon(QString name)
{
    bool has_icon = QIcon::hasThemeIcon(name);
    qDebug() << " Application theme has icon named: " << name << " " << has_icon;
    if (has_icon)
        return QIcon::fromTheme(name);

    QDirIterator it(":images/", QDirIterator::Subdirectories);
    QString fallback_location = "";
    // search also for variants with underscore like document_save.png for document-save
    QRegularExpression regex = QRegularExpression(".*" + name.replace(QChar('-'), "[_-]") + "\\.(svg|png)");
    while (it.hasNext())
    {
        QString value = it.next();
        if (value.contains(regex))
        {
            fallback_location = value;
            qDebug() << "Found fallback icon: " << value << " for name: " << name << "and regex: " << regex;
            break;
        }
    }

    QFileInfo f(fallback_location);
    if (!f.exists())
    {
        qWarning() << "file: " << fallback_location << " does not exist!";
    }
    return QIcon::fromTheme(name, QIcon(fallback_location));
}

void log_system_config()
{
    VERBOSE() << "AntiMicroX version: " << PadderCommon::programVersion
#ifdef ANTIMICROX_PKG_VERSION
              << " Package: " << ANTIMICROX_PKG_VERSION
#endif
#ifdef QT_DEBUG
              << " Type: Debug"
#else
              << " Type: Release"
#endif
        ;
    VERBOSE() << "SDL version: " << PadderCommon::sdlVersionUsed << " (Compiled with: " << PadderCommon::sdlVersionCompiled
              << ")";
    VERBOSE() << QString("Host OS: %1 Version: %2 Architecture: %3")
                     .arg(QSysInfo::productType(), QSysInfo::productVersion(), QSysInfo::currentCpuArchitecture());
    VERBOSE() << "Platform name: " << QApplication::platformName();
}

QMutex sdlWaitMutex;
QMutex inputDaemonMutex;
MouseHelper mouseHelperObj;
} // namespace PadderCommon
