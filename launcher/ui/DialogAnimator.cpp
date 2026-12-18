#include "DialogAnimator.h"

#include "themes/AnyMCStyle.h"

#include <QDialog>
#include <QEasingCurve>
#include <QEvent>
#include <QPoint>
#include <QPropertyAnimation>

namespace
{
// Spec 2.7 : 180 ms outCubic pour l apparition des dialogues.
constexpr int kDurationMs = 180;
// Spec 5.8 : glissement vertical d entree (8 px vers le haut).
constexpr int kSlidePx = 8;
}  // namespace

DialogAnimator::DialogAnimator(QObject* parent) : QObject(parent)
{
}

bool DialogAnimator::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() != QEvent::Show)
    {
        return QObject::eventFilter(watched, event);
    }
    auto* dialog = qobject_cast<QDialog*>(watched);
    if (!dialog || !dialog->isWindow() || !AnyMCStyle::animationsEnabled())
    {
        return false;
    }

    // Une animation deja en cours (re-affichage rapide) est arretee pour
    // repartir d un etat propre.
    if (auto* running = dialog->findChild<QPropertyAnimation*>(
            QStringLiteral("anymcDialogFade")))
    {
        running->stop();
    }

    const QPoint target = dialog->pos();
    const QPoint start = target + QPoint(0, kSlidePx);
    dialog->setWindowOpacity(0.0);
    dialog->move(start);

    auto* fade = new QPropertyAnimation(dialog, "windowOpacity", dialog);
    fade->setObjectName(QStringLiteral("anymcDialogFade"));
    fade->setDuration(kDurationMs);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setEasingCurve(QEasingCurve::OutCubic);

    auto* slide = new QPropertyAnimation(dialog, "pos", dialog);
    slide->setDuration(kDurationMs);
    slide->setStartValue(start);
    slide->setEndValue(target);
    slide->setEasingCurve(QEasingCurve::OutCubic);

    QObject::connect(fade, &QPropertyAnimation::finished, dialog, [dialog]() {
        dialog->setWindowOpacity(1.0);
    });

    fade->start();
    slide->start();
    return false;
}
