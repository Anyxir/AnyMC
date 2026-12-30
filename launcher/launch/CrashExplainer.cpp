#include "CrashExplainer.h"

#include <QCoreApplication>
#include <QList>
#include <QRegularExpression>

namespace
{
struct Rule
{
    QRegularExpression pattern;
    /*! %1, %2 : ce que le motif a capture. */
    const char* explanation;
};

// Du plus precis au plus vague : la premiere regle qui correspond gagne.
const QList<Rule>& rules()
{
    static const QList<Rule> list{
        { QRegularExpression("OutOfMemoryError|insufficient memory for the "
                             "Java Runtime|Could not reserve enough space"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Le jeu a manqué de mémoire. Change la mémoire "
                            "maximale dans Réglages, Java, puis relance.") },
        { QRegularExpression("\\(java\\) \\S+ with version (\\d+)"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Il faut Java %1. Active le choix automatique de "
                            "Java dans Réglages, Java.") },
        { QRegularExpression("UnsupportedClassVersionError|compiled by a more "
                             "recent version of the Java Runtime"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Cette version de Java est trop ancienne. Active "
                            "le choix automatique de Java dans Réglages, "
                            "Java.") },
        { QRegularExpression("requires [^\\n]*? of (?:mod )?'?([^'\\n(,]+?)'?"
                             "(?: \\([^)\\n]*\\))?, which is missing"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Il manque le mod %1. Installe-le depuis "
                            "Découvrir, puis relance.") },
        { QRegularExpression("requires [^\\n]*?\\(fabricloader\\), but only the "
                             "wrong version (?:is|are) present: ([^\\s!]+)"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Fabric Loader est trop ancien (%1). Change sa "
                            "version dans Réglages, Version, puis relance.") },
        { QRegularExpression("requires [^\\n]*? of (?:mod )?'?([^'\\n(,]+?)'?"
                             "(?: \\([^)\\n]*\\))?, but only the wrong version "
                             "(?:is|are) present: ([^\\s!]+)"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Le mod %1 est dans une version qui ne convient "
                            "pas (%2). Mets tes mods à jour, puis relance.") },
        { QRegularExpression("Mod ID: '([^']+)', Requested by"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Il manque le mod %1, ou sa version ne convient "
                            "pas. Installe-le ou mets-le à jour depuis "
                            "Découvrir.") },
        { QRegularExpression("DuplicateModsFoundException|Found duplicate "
                             "mods?|Duplicate mods? found"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Un mod est installé deux fois. Supprime la copie "
                            "la plus ancienne dans Contenu, Mods.") },
        { QRegularExpression("Incompatible mods found|Some of your mods are "
                             "incompatible|ModResolutionException"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Certains mods ne vont pas ensemble. Le journal "
                            "ci-dessous dit lesquels remplacer ou retirer.") },
        { QRegularExpression("Mixin apply for mod ([\\w-]+) failed"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Le mod %1 ne va pas avec cette version du jeu ou "
                            "avec un autre mod. Mets-le à jour, ou "
                            "désactive-le pour vérifier.") },
        { QRegularExpression("Suspected Mods?: (?!None|NONE)([^\\n(]+?) \\("),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Le mod %1 semble en cause. Mets-le à jour, ou "
                            "désactive-le pour vérifier.") },
        { QRegularExpression("nvoglv64|atio6axx|atioglxx|\\big\\w+icd64|GLFW "
                             "error 6554[23]|Pixel format not accelerated"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Le pilote de la carte graphique a planté ou est "
                            "trop ancien. Mets-le à jour, puis relance.") },
        { QRegularExpression("not enough space on the disk|No space left on "
                             "device|Espace insuffisant sur le disque"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Le disque est plein. Libère de la place, puis "
                            "relance.") },
        { QRegularExpression("already locked \\(possibly by other Minecraft"),
          QT_TRANSLATE_NOOP("CrashExplainer",
                            "Ce monde est déjà ouvert dans une autre partie. "
                            "Ferme-la, puis relance.") },
    };
    return list;
}
}  // namespace

QString explainCrash(const QString& log)
{
    for (const auto& rule : rules())
    {
        const auto match = rule.pattern.match(log);
        if (match.hasMatch())
        {
            QString text = QCoreApplication::translate("CrashExplainer",
                                                       rule.explanation);
            for (int i = 1; i <= match.lastCapturedIndex(); ++i)
            {
                text.replace("%" + QString::number(i),
                             match.captured(i).trimmed());
            }
            return text;
        }
    }
    return {};
}
