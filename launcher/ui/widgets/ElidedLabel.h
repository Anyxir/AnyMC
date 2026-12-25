/* AnyMC Launcher — libelle sur une ligne, elide a la largeur disponible.
 *
 * Un QLabel impose la largeur de son texte comme largeur minimale : un nom
 * d'instance long elargissait la fenetre ou etait coupe net. Ici le texte
 * complet reste la taille preferee, mais le widget accepte de retrecir.
 */
#pragma once

#include <QEvent>
#include <QFontMetrics>
#include <QLabel>
#include <QResizeEvent>

class ElidedLabel : public QLabel
{
public:
    explicit ElidedLabel(QWidget* parent = nullptr) : QLabel(parent)
    {
        setTextFormat(Qt::PlainText);
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    }

    void setFullText(const QString& text)
    {
        m_full = text;
        setAccessibleName(text);
        updateGeometry();
        elide();
    }

    QSize sizeHint() const override
    {
        const QFontMetrics fm(font());
        return QSize(fm.horizontalAdvance(m_full) + 2, fm.height());
    }

    QSize minimumSizeHint() const override
    {
        return QSize(0, QFontMetrics(font()).height());
    }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QLabel::resizeEvent(event);
        elide();
    }

    void changeEvent(QEvent* event) override
    {
        QLabel::changeEvent(event);
        // La police du QSS arrive apres la construction.
        if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange)
        {
            updateGeometry();
            elide();
        }
    }

private:
    void elide()
    {
        const QString shown = QFontMetrics(font()).elidedText(m_full, Qt::ElideRight, width());
        if (shown != text())
        {
            QLabel::setText(shown);
        }
        setToolTip(shown == m_full ? QString() : m_full);
    }

    QString m_full;
};
