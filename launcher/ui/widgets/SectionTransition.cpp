#include "SectionTransition.h"

#include "../themes/AnyMCStyle.h"

#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>

namespace
{
// Glissement d'entree (spec 4.1 : fade + glissement 10 px), dans le sens du
// menu lateral : une section plus bas arrive du bas, plus haut du haut.
constexpr int kSlidePx = 10;
// Duree (spec 2.7 : 260 ms outCubic pour les transitions de navigation).
constexpr int kDurationMs = 260;
}  // namespace

SectionTransition::SectionTransition(QWidget* parent) : QStackedWidget(parent)
{
}

void SectionTransition::switchTo(int index)
{
    if (index == currentIndex() || index < 0 || index >= count())
    {
        return;
    }

    // Une animation deja en cours ne doit pas survivre a un nouveau choix :
    // on la termine d un coup pour repartir d un etat propre.
    finishRunningAnimation();

    auto* previous = currentWidget();
    const int direction = index > currentIndex() ? 1 : -1;
    setCurrentIndex(index);
    auto* next = currentWidget();
    if (!previous || !next || previous == next)
    {
        return;
    }

    // Reduced-motion : changement immediat, aucune animation (spec 2.7).
    if (!AnyMCStyle::animationsEnabled())
    {
        return;
    }

    // Fondu + glissement discret sur la page entrante uniquement : la page
    // sortante est deja masquee par QStackedWidget. Animer "pos" est sans
    // risque ici (QStackedLayout ne repositionne que sur resize ou changement
    // d index, et on remet la position d origine en fin d animation).
    m_origin = next->pos();
    m_animated = next;
    auto* effect = new QGraphicsOpacityEffect(next);
    effect->setOpacity(0.0);
    next->setGraphicsEffect(effect);

    m_fade = new QPropertyAnimation(effect, "opacity", this);
    m_fade->setDuration(kDurationMs);
    m_fade->setStartValue(0.0);
    m_fade->setEndValue(1.0);

    m_slide = new QPropertyAnimation(next, "pos", this);
    m_slide->setDuration(kDurationMs);
    m_slide->setStartValue(m_origin + QPoint(0, direction * kSlidePx));
    m_slide->setEndValue(m_origin);

    // Meme courbe pour les deux canaux : outCubic (spec 2.7).
    m_fade->setEasingCurve(QEasingCurve::OutCubic);
    m_slide->setEasingCurve(QEasingCurve::OutCubic);

    connect(m_fade, &QPropertyAnimation::finished, this, [this, next]() {
        // Retirer l effet d opacite : il resterait actif sur la page et
        // couterait un rendu par frame sans benefice.
        if (next)
        {
            next->setGraphicsEffect(nullptr);
        }
        if (m_animated == next)
        {
            m_animated = nullptr;
        }
        m_fade = nullptr;
        m_slide = nullptr;
    });

    m_fade->start(QPropertyAnimation::DeleteWhenStopped);
    m_slide->start(QPropertyAnimation::DeleteWhenStopped);
}

void SectionTransition::finishRunningAnimation()
{
    // stop() ne provoque pas finished() : le nettoyage (effet d opacite,
    // pointeurs) est fait ici, puis les animations sont detruites par
    // DeleteWhenStopped.
    if (m_animated)
    {
        m_animated->setGraphicsEffect(nullptr);
        // Interrompue en plein glissement, la page resterait decalee.
        m_animated->move(m_origin);
        m_animated = nullptr;
    }
    if (m_fade)
    {
        m_fade->stop();
        m_fade = nullptr;
    }
    if (m_slide)
    {
        m_slide->stop();
        m_slide = nullptr;
    }
}
