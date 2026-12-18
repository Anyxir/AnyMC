#include "DarkTheme.h"

#include <QFile>
#include <QObject>
#include <QDebug>

QString DarkTheme::id()
{
    return "dark";
}

QString DarkTheme::name()
{
    return QObject::tr("Dark");
}

bool DarkTheme::hasColorScheme()
{
    return true;
}

QPalette DarkTheme::colorScheme()
{
    QPalette darkPalette;
    darkPalette.setColor(QPalette::Window, QColor(49, 49, 49));
    darkPalette.setColor(QPalette::WindowText, Qt::white);
    darkPalette.setColor(QPalette::Base, QColor(34, 34, 34));
    darkPalette.setColor(QPalette::AlternateBase, QColor(42, 42, 42));
    darkPalette.setColor(QPalette::ToolTipBase, Qt::white);
    darkPalette.setColor(QPalette::ToolTipText, Qt::white);
    darkPalette.setColor(QPalette::Text, Qt::white);
    darkPalette.setColor(QPalette::Button, QColor(48, 48, 48));
    darkPalette.setColor(QPalette::ButtonText, Qt::white);
    darkPalette.setColor(QPalette::BrightText, Qt::red);
    darkPalette.setColor(QPalette::Link, QColor(47, 163, 198));
    // AnyMC accent — emerald green, single accent used for selection, focus and progress.
    darkPalette.setColor(QPalette::Highlight, QColor(0x1b, 0xd9, 0x6a));
    darkPalette.setColor(QPalette::HighlightedText, Qt::white);
    darkPalette.setColor(QPalette::PlaceholderText, Qt::darkGray);
    return fadeInactive(darkPalette, fadeAmount(), fadeColor());
}

double DarkTheme::fadeAmount()
{
    return 0.5;
}

QColor DarkTheme::fadeColor()
{
    return QColor(49, 49, 49);
}

bool DarkTheme::hasStyleSheet()
{
    return true;
}

QString DarkTheme::appStyleSheet()
{
    // AnyMC design system — kept in the resource file so it is compiled in,
    // versioned with the source and never written to the user's data folder.
    static QString cached;
    static bool logged = false;
    if (cached.isNull()) {
        QFile file(":/themes/anymc_theme.qss");
        if (file.open(QFile::ReadOnly | QFile::Text)) {
            cached = QString::fromUtf8(file.readAll());
        } else {
            qWarning() << "AnyMC: stylesheet resource not found, falling back to default tooltip style.";
            cached = "QToolTip { color: #ffffff; background-color: #2a82da; border: "
                     "1px solid white; }";
        }
        // Composants fins (toggle, badge, skeleton, etats manquants) :
        // fusionnes a la feuille globale, meme contrat de chargement.
        QFile controls(":/themes/anymc_controls.qss");
        if (controls.open(QFile::ReadOnly | QFile::Text)) {
            cached += QLatin1Char('\n');
            cached += QString::fromUtf8(controls.readAll());
        } else {
            qWarning() << "AnyMC: feuille des composants fins introuvable.";
        }
    }
    if (!logged) {
        logged = true;
        if (cached.count('{') != cached.count('}')) {
            qWarning() << "AnyMC: feuille de style desequilibree (accolades).";
        }
    }
    return cached;
}
