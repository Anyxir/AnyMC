/* AnyMC Launcher — barre des titres dessinee par l application (Windows).
 *
 * Windows garde la main sur ce qu il fait bien : deplacer, agrandir au bord,
 * double-clic, menu systeme et ancrage au survol du bouton Agrandir.
 */
#pragma once

#include <QAbstractNativeEventFilter>
#include <QPointer>
#include <QWidget>

class CaptionButton;
class QLabel;

class TitleBar : public QWidget, public QAbstractNativeEventFilter
{
    Q_OBJECT
public:
    static constexpr int kHeight = 36;

    /*! A poser en haut de la fenetre ; elle remplace la barre de Windows. */
    explicit TitleBar(QWidget* window, QWidget* parent);
    ~TitleBar() override;

    bool nativeEventFilter(const QByteArray& type, void* message,
                           qintptr* result) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    /*! Retire la barre de Windows de la fenetre native. */
    void claimFrame();
    void sync();
    void toggleMaximized();

    QPointer<QWidget> m_window;
    WId m_native = 0;
    QLabel* m_title;
    CaptionButton* m_minimize;
    CaptionButton* m_maximize;
    CaptionButton* m_close;
};
