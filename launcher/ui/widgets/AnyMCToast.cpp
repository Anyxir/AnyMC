/* AnyMC Launcher — toasts (notifications éphémères, spec 3). */
#include "AnyMCToast.h"

#include "../themes/AnyMCStyle.h"
#include "Application.h"

#include <QEvent>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QStatusBar>
#include <QTimer>
#include <QVariantAnimation>
#include <QVBoxLayout>

#include <QPointer>

namespace
{
// Espace entre la pile et les bords de la fenetre (echelle 24 px).
constexpr int kEdgeMargin = 24;
// Largeur max d un message avant repli sur plusieurs lignes.
constexpr int kMaxTextWidth = 320;
// Nombre max de toasts affiches simultanement (les plus vieux sont fermes).
constexpr int kMaxToasts = 3;
// Mouvement : apparition 180 ms outCubic (spec 2.7) ; 0 = instantane.
constexpr int kFadeMs = 180;
// Glissement lateral d entree (spec 6), depuis le bord de la fenetre.
constexpr int kSlidePx = 16;
// Sortie plus rapide que l entree (spec 6 : toast 180 / 120 ms).
constexpr int kFadeOutMs = 120;
}  // namespace

AnyMCToast::AnyMCToast(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("toastHost"));
    setAttribute(Qt::WA_TransparentForMouseEvents, false);

    m_layout = new QVBoxLayout(this);
    // L ecart au bord fait partie de l hote : le toast y glisse sans etre
    // rogne.
    m_layout->setContentsMargins(0, 0, kEdgeMargin, 0);
    m_layout->setSpacing(8);
    m_layout->addStretch(1);

    // L hote suit le redimensionnement de la fenetre.
    if (parent) {
        parent->installEventFilter(this);
    }
}

void AnyMCToast::showSuccess(const QString& message)
{
    enqueue("success", "checkmark", message, 4000);
}

void AnyMCToast::showError(const QString& message)
{
    // Une erreur reste jusqu a la fermeture explicite : jamais perdue.
    enqueue("danger", "alerte", message, 0);
}

void AnyMCToast::showInfo(const QString& message)
{
    enqueue("info", "info-circle", message, 5000);
}

void AnyMCToast::showWarning(const QString& message)
{
    enqueue("warning", "exclamationmark-triangle", message, 6000);
}

bool AnyMCToast::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize) {
        restack();
    }
    return QWidget::eventFilter(watched, event);
}

void AnyMCToast::enqueue(const char* variant, const char* iconName,
                         const QString& message, int autoCloseMs)
{
    // Limite : on ferme le plus ancien pour garder la pile lisible.
    while (m_layout->count() - 1 >= kMaxToasts) {
        auto* item = m_layout->takeAt(0);
        auto* old = qobject_cast<QFrame*>(item->widget());
        delete item;
        if (old) {
            old->deleteLater();
        }
    }

    auto* toast = new QFrame(this);
    toast->setObjectName(QStringLiteral("toast"));
    toast->setProperty("variant", QString::fromUtf8(variant));

    auto* row = new QHBoxLayout(toast);
    row->setContentsMargins(12, 10, 8, 10);
    row->setSpacing(8);

    auto* iconLabel = new QLabel(toast);
    iconLabel->setObjectName(QStringLiteral("toastIcon"));
    iconLabel->setPixmap(APPLICATION->getThemedIcon(QString::fromUtf8(iconName)).pixmap(16, 16));
    row->addWidget(iconLabel, 0, Qt::AlignTop);

    auto* text = new QLabel(message, toast);
    text->setObjectName(QStringLiteral("toastMessage"));
    text->setWordWrap(true);
    text->setMaximumWidth(kMaxTextWidth);
    // Un QLabel a retour a la ligne se fait etroit : on lui donne la largeur de
    // son texte, dans la limite prevue.
    text->ensurePolished();
    text->setMinimumWidth(qMin(kMaxTextWidth, text->fontMetrics().horizontalAdvance(message) + 2));
    row->addWidget(text, 1);

    auto* close = new QPushButton(toast);
    close->setObjectName(QStringLiteral("toastClose"));
    close->setIcon(APPLICATION->getThemedIcon(QStringLiteral("xmark")));
    close->setToolTip(tr("Fermer"));
    connect(close, &QPushButton::clicked, this, [this, toast]() { dismiss(toast); });
    row->addWidget(close, 0, Qt::AlignTop);

    // Le dernier arrive en bas : insertion avant l elasticite.
    m_layout->insertWidget(m_layout->count() - 1, toast);
    // L hote est deja visible : un enfant cree apres coup ne l est pas tout
    // seul, et le layout de l hote reste alors a 0x0 — le toast ne serait
    // jamais peint. show() declenche la mise en taille de la pile.
    toast->show();

    if (autoCloseMs > 0) {
        QPointer<QFrame> guard(toast);
        QTimer::singleShot(autoCloseMs, this, [this, guard]() {
            if (guard) {
                dismiss(guard);
            }
        });
    }

    restack();
    animateIn(toast);
}

void AnyMCToast::animateIn(QFrame* toast)
{
    if (!AnyMCStyle::animationsEnabled()) {
        return;
    }
    auto* effect = new QGraphicsOpacityEffect(toast);
    effect->setOpacity(0.0);
    toast->setGraphicsEffect(effect);
    auto* enter = new QVariantAnimation(toast);
    enter->setObjectName(QStringLiteral("toastEnter"));
    enter->setDuration(kFadeMs);
    enter->setStartValue(0.0);
    enter->setEndValue(1.0);
    enter->setEasingCurve(QEasingCurve::OutCubic);
    // y vient du layout (la pile peut bouger entre-temps), x de l animation.
    connect(enter, &QVariantAnimation::valueChanged, toast,
            [toast, effect](const QVariant& value) {
                const qreal shown = value.toReal();
                effect->setOpacity(shown);
                toast->move(qRound((1.0 - shown) * kSlidePx), toast->y());
            });
    connect(enter, &QVariantAnimation::finished, toast,
            [toast]() { toast->setGraphicsEffect(nullptr); });
    enter->start(QAbstractAnimation::DeleteWhenStopped);
}

void AnyMCToast::restack()
{
    m_layout->activate();
    adjustSize();
    if (auto* window = parentWidget()) {
        // Au-dessus de la barre d etat, pour ne pas masquer ses boutons.
        const auto* bar = window->findChild<QStatusBar*>(QString(), Qt::FindDirectChildrenOnly);
        const int reserved = bar && bar->isVisible() ? bar->height() : 0;
        move(window->width() - width(),
             window->height() - height() - reserved - kEdgeMargin);
    }
    raise();
}

void AnyMCToast::dismiss(QFrame* toast)
{
    if (!toast || !toast->parentWidget()) {
        return;
    }
    if (toast->property("closing").toBool()) {
        // Fermeture deja en cours (clic + minuteur simultanes).
        return;
    }
    toast->setProperty("closing", true);
    // Ferme pendant son entree : l effet ci-dessous remplace le sien.
    if (auto* enter = toast->findChild<QVariantAnimation*>(QStringLiteral("toastEnter"))) {
        enter->stop();
    }
    if (!AnyMCStyle::animationsEnabled()) {
        // Reduced-motion (spec 2.7) : disparition immediate.
        m_layout->removeWidget(toast);
        toast->deleteLater();
        restack();
        return;
    }
    auto* effect = new QGraphicsOpacityEffect(toast);
    toast->setGraphicsEffect(effect);
    auto* fade = new QPropertyAnimation(effect, "opacity", toast);
    fade->setDuration(kFadeOutMs);
    fade->setStartValue(1.0);
    fade->setEndValue(0.0);
    connect(fade, &QPropertyAnimation::finished, this, [this, toast]() {
        m_layout->removeWidget(toast);
        toast->deleteLater();
        restack();
    });
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}
