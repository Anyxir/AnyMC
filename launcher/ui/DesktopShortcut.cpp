#include "DesktopShortcut.h"

#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QStandardPaths>
#include <QTextStream>

#include "Application.h"
#include "FileSystem.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <shobjidl.h>
#include <wrl/client.h>
#endif

namespace
{
/*! Aucun nom de dossier ni adresse valable ne contient de guillemet. */
QString commandLine(const QStringList& arguments)
{
    QStringList quoted;
    for (QString argument : arguments)
    {
        quoted << '"' + argument.remove('"') + '"';
    }
    return quoted.join(' ');
}

bool writeShortcut(const QString& name, const QStringList& arguments)
{
    const QString desktop =
        QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    const QString program = APPLICATION->applicationFilePath();
#ifdef Q_OS_WIN
    using Microsoft::WRL::ComPtr;
    const QString path =
        QDir::toNativeSeparators(FS::PathCombine(desktop, name + ".lnk"));
    ComPtr<IShellLinkW> link;
    ComPtr<IPersistFile> file;
    return SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr,
                                      CLSCTX_INPROC_SERVER,
                                      IID_PPV_ARGS(&link))) &&
           SUCCEEDED(link->SetPath(
               QDir::toNativeSeparators(program).toStdWString().c_str())) &&
           SUCCEEDED(link->SetArguments(
               commandLine(arguments).toStdWString().c_str())) &&
           SUCCEEDED(link->SetWorkingDirectory(
               QDir::toNativeSeparators(QCoreApplication::applicationDirPath())
                   .toStdWString()
                   .c_str())) &&
           SUCCEEDED(link.As(&file)) &&
           SUCCEEDED(file->Save(path.toStdWString().c_str(), TRUE));
#else
    QFile file(FS::PathCombine(desktop, name + ".desktop"));
    if (!file.open(QFile::WriteOnly | QFile::Truncate))
    {
        return false;
    }
    QTextStream out(&file);
    out << "[Desktop Entry]\nType=Application\nName=" << name << "\nExec="
        << (APPLICATION->isFlatpak()
                ? QStringLiteral("flatpak run org.polymc.PolyMC")
                : '"' + program + '"')
        << " " << commandLine(arguments) << "\nTerminal=false\n";
    out.flush();
    return file.error() == QFile::NoError;
#endif
}
}  // namespace

void createDesktopShortcut(QWidget* parent, const QString& name,
                           const QStringList& arguments)
{
    const QString clean = FS::RemoveInvalidFilenameChars(name);
    if (writeShortcut(clean, arguments))
    {
        QMessageBox::information(
            parent, QObject::tr("Raccourci créé"),
            QObject::tr("« %1 » est sur le bureau.").arg(clean));
    }
    else
    {
        QMessageBox::warning(
            parent, QObject::tr("Raccourci impossible"),
            QObject::tr("Windows a refusé de créer « %1 » sur le bureau.")
                .arg(clean));
    }
}
