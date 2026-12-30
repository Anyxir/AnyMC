/* AnyMC Launcher — onglets en verre (pilule segmentée). */
#pragma once

#include "Glass.h"

#include <QStringList>
#include <QVariantAnimation>

class QButtonGroup;

class GlassTabs : public GlassPanel
{
    Q_OBJECT
public:
    explicit GlassTabs(const QStringList& labels, QWidget* parent = nullptr);

    int currentIndex() const;
    /*! Change l'onglet affiché sans émettre activated(). */
    void setCurrentIndex(int index);

signals:
    /*! L'utilisateur a choisi un onglet. */
    void activated(int index);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    /*! La pastille, etiree entre l ancien onglet et le nouveau. */
    QRectF pill() const;
    void slide(const QRectF& from);

    QButtonGroup* m_group;
    QRectF m_from;
    QVariantAnimation m_slide;
};
