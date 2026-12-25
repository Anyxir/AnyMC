/* AnyMC Launcher — indicateur de tâches de la sidebar (spec 3). */
#include "TaskIndicator.h"

#include "../themes/AnyMCStyle.h"
#include "Application.h"
#include "EmptyState.h"
#include "tasks/Task.h"
#include "tasks/TaskFeedbackModel.h"
#include "ui/widgets/DownloadRow.h"

#include <QEvent>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QScreen>
#include <QVariantAnimation>
#include <QWindow>

namespace
{
constexpr int kPopoverWidth = 360;
constexpr int kGapBelowButton = 8;
// Pastille pulsante du compteur : boucle 1 s (spec 6).
constexpr int kBadgePulseMs = 1000;
}  // namespace

TaskIndicator::TaskIndicator(TaskFeedbackModel* model, QWidget* parent)
    : QWidget(parent)
    , m_model(model)
{
    setObjectName(QStringLiteral("anymcSidebarTasksHost"));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(4);

    auto* row = new QHBoxLayout();
    row->setSpacing(6);

    m_button = new QPushButton(tr("Tâches"), this);
    m_button->setObjectName(QStringLiteral("anymcSidebarTasks"));
    m_button->setIcon(APPLICATION->getThemedIcon(QStringLiteral("bolt")));
    m_button->setCheckable(true);
    m_button->setCursor(Qt::PointingHandCursor);
    connect(m_button, &QPushButton::toggled, this, [this](bool open) {
        if (open) {
            if (!m_popover) {
                buildPopover();
            }
            refresh();
            positionPopover();
            m_popover->show();
            m_popover->raise();
        } else if (m_popover) {
            m_popover->hide();
        }
    });
    row->addWidget(m_button, 1);

    m_count = new QLabel(this);
    m_count->setObjectName(QStringLiteral("badge"));
    m_count->setProperty("variant", QStringLiteral("info"));
    m_count->setAlignment(Qt::AlignCenter);
    m_count->hide();
    row->addWidget(m_count, 0, Qt::AlignVCenter);

    // Pastille pulsante (spec 6, boucle 1 s) : opacite 0.55 -> 1.0 -> 0.55.
    // Creee une seule fois ; sous reduced-motion elle n est jamais attachee.
    if (AnyMCStyle::animationsEnabled()) {
        m_badgeEffect = new QGraphicsOpacityEffect(m_count);
        m_badgeEffect->setOpacity(1.0);
        m_count->setGraphicsEffect(m_badgeEffect);
        m_badgeAnim = new QVariantAnimation(m_count);
        m_badgeAnim->setDuration(kBadgePulseMs);
        m_badgeAnim->setStartValue(0.55);
        m_badgeAnim->setEndValue(0.55);
        m_badgeAnim->setKeyValueAt(0.5, 1.0);
        m_badgeAnim->setLoopCount(-1);
        connect(m_badgeAnim, &QVariantAnimation::valueChanged, this,
                [this](const QVariant& value) {
                    m_badgeEffect->setOpacity(value.toReal());
                });
    }

    root->addLayout(row);

    if (m_model) {
        connect(m_model, &TaskFeedbackModel::changed, this, &TaskIndicator::refresh);
    }
}

bool TaskIndicator::eventFilter(QObject* watched, QEvent* event)
{
    // Fermeture exterieure du popup (clic ailleurs / Echap) : le bouton
    // doit repasser inactif pour rester la source de verite.
    if (watched == m_popover && event->type() == QEvent::Hide) {
        m_button->setChecked(false);
    }
    return QWidget::eventFilter(watched, event);
}

void TaskIndicator::buildPopover()
{
    m_popover = new QFrame(window());
    m_popover->setObjectName(QStringLiteral("taskPopover"));
    m_popover->setWindowFlags(Qt::Popup);
    m_popover->setFixedWidth(kPopoverWidth);
    m_popover->installEventFilter(this);

    auto* v = new QVBoxLayout(m_popover);
    v->setContentsMargins(12, 12, 12, 12);
    v->setSpacing(8);

    auto* header = new QLabel(tr("Tâches"), m_popover);
    header->setObjectName(QStringLiteral("taskPopoverTitle"));
    v->addWidget(header);

    auto* scroll = new QScrollArea(m_popover);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_rowsHost = new QWidget(scroll);
    m_rowsHost->setObjectName(QStringLiteral("taskPopoverBody"));
    auto* body = new QVBoxLayout(m_rowsHost);
    body->setContentsMargins(0, 0, 0, 0);
    body->setSpacing(8);

    m_rows = new QVBoxLayout();
    m_rows->setSpacing(8);
    body->addLayout(m_rows);

    m_empty = new EmptyState(m_rowsHost);
    m_empty->setIcon(APPLICATION->getThemedIcon(QStringLiteral("bolt")));
    m_empty->setTitle(tr("Aucune tâche"));
    m_empty->setSubtitle(tr("Les installations et téléchargements apparaîtront ici."));
    m_empty->hide();
    body->addWidget(m_empty);

    body->addStretch(1);

    scroll->setWidget(m_rowsHost);
    v->addWidget(scroll, 1);
}

void TaskIndicator::positionPopover()
{
    if (!m_popover) {
        return;
    }
    const QPoint anchor = m_button->mapToGlobal(QPoint(0, m_button->height() + kGapBelowButton));
    m_popover->adjustSize();
    QPoint target = anchor;
    if (auto* screen = m_popover->screen()) {
        const QRect available = screen->availableGeometry();
        target.setX(qMin(target.x(), available.right() - m_popover->width() - 8));
        // Pas la place dessous (bouton de la barre d etat) : on ouvre
        // au-dessus, sans recouvrir le bouton.
        if (target.y() + m_popover->height() + 8 > available.bottom()) {
            target.setY(m_button->mapToGlobal(QPoint(0, 0)).y() - m_popover->height() - kGapBelowButton);
        }
        target.setY(qMax(target.y(), available.top() + 8));
    }
    m_popover->move(target);
}

void TaskIndicator::refresh()
{
    if (!m_model) {
        return;
    }

    int running = 0;
    const int total = m_model->count();
    for (int i = 0; i < total; ++i) {
        if (m_model->entryAt(i).state == TaskFeedbackModel::State::Running) {
            ++running;
        }
    }

    m_count->setVisible(running > 0);
    if (running > 0) {
        AnyMCStyle::setBadge(m_count, AnyMCStyle::BadgeVariant::Info, QString::number(running));
        // Le label est cree cache : le layout lui donne alors une taille de
        // repli (7 px) et ne se rejoue pas au moment du show. Sans cela le
        // badge arrive a l ecran sans son chiffre (boite vide).
        m_count->adjustSize();
        if (auto* l = layout()) {
            l->invalidate();
            l->activate();
        }
    }
    // Bug de rendu constate et corrige : un QLabel cree cache puis montre
    // apres la premiere peinture de la fenetre peint son back buffer sans que
    // sa region soit jaillie vers la fenetre native (le badge existait dans
    // QWidget::grab() mais jamais a l ecran). repaint() force le passage.
    m_count->repaint();

    // Pilotage de la pulsation : uniquement quand une tache tourne.
    if (m_badgeAnim) {
        if (running > 0) {
            if (m_badgeAnim->state() != QAbstractAnimation::Running) {
                m_badgeAnim->start();
            }
        } else if (m_badgeAnim->state() == QAbstractAnimation::Running) {
            m_badgeAnim->stop();
            m_badgeEffect->setOpacity(1.0);
        }
    }

    if (!m_popover) {
        return;
    }

    // Reconstruction simple : le nombre de tâches est petit par conception.
    while (auto* item = m_rows->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    for (int i = 0; i < total; ++i) {
        const auto entry = m_model->entryAt(i);
        if (entry.state == TaskFeedbackModel::State::Running && entry.task) {
            m_rows->addWidget(new DownloadRow(entry.task, m_rowsHost));
            continue;
        }
        // Etat terminal transitoire (le modele retire l entree juste apres) :
        // ligne badge + titre, sans mecanique de progression.
        auto* line = new QFrame(m_rowsHost);
        line->setObjectName(QStringLiteral("taskResultLine"));
        auto* h = new QHBoxLayout(line);
        h->setContentsMargins(12, 8, 12, 8);
        h->setSpacing(8);
        auto* badge = new QLabel(line);
        AnyMCStyle::setBadge(
            badge,
            entry.state == TaskFeedbackModel::State::Succeeded ? AnyMCStyle::BadgeVariant::Success
                                                               : AnyMCStyle::BadgeVariant::Danger,
            entry.state == TaskFeedbackModel::State::Succeeded ? tr("Terminé") : tr("Échec"));
        h->addWidget(badge, 0, Qt::AlignTop);
        auto* title = new QLabel(entry.title, line);
        title->setObjectName(QStringLiteral("taskResultTitle"));
        title->setWordWrap(true);
        h->addWidget(title, 1);
        m_rows->addWidget(line);
    }

    m_empty->setVisible(total == 0);
}
