/* AnyMC Launcher — verre peint (Liquid Glass sans shader).
 *
 * GlassBackdrop peint le décor de la fenêtre et en garde une version floutée.
 * GlassPanel montre cette version sous un voile clair, un reflet et un liseré.
 * Réservé à la navigation et aux commandes : jamais sur une liste, jamais
 * un verre posé sur un autre.
 */
#pragma once

#include <QPixmap>
#include <QWidget>

class GlassBackdrop : public QWidget
{
    Q_OBJECT
public:
    explicit GlassBackdrop(QWidget* parent = nullptr);

    const QPixmap& blurred() const
    {
        return m_blurred;
    }

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    QPixmap m_scene;
    QPixmap m_blurred;
};

class GlassPanel : public QWidget
{
    Q_OBJECT
public:
    /*! Marge réservée autour du verre pour son ombre portée. */
    static constexpr int kShadow = 12;

    explicit GlassPanel(qreal radius, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;

    /*! Contour du verre, sans la marge d'ombre. */
    QRectF glassRect() const;
    /*! Rayon demandé, borné à la demi-hauteur (pilule). */
    qreal glassRadius() const;

private:
    qreal m_radius;
};
