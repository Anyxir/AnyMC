/* AnyMC Launcher — tests de la transition entre sections de la coquille. */
#include "SectionTransitionTest.h"

#include <QTest>
#include <QWidget>

#include "ui/widgets/SectionTransition.h"

namespace
{
/* Remplit la pile de n pages vides nommees pour pister la courante. */
SectionTransition* makeStack(int pages)
{
    auto* stack = new SectionTransition();
    for (int i = 0; i < pages; ++i)
    {
        auto* page = new QWidget(stack);
        page->setObjectName(QStringLiteral("page%1").arg(i));
        stack->addWidget(page);
    }
    stack->setCurrentIndex(0);
    return stack;
}
}  // namespace

void SectionTransitionTest::test_switchToChangesIndex()
{
    auto* stack = makeStack(3);
    stack->switchTo(2);
    QCOMPARE(stack->currentIndex(), 2);
    QCOMPARE(stack->currentWidget()->objectName(), QStringLiteral("page2"));
    delete stack;
}

void SectionTransitionTest::test_switchToSameIndexIsNoop()
{
    auto* stack = makeStack(3);
    stack->setCurrentIndex(1);
    QWidget* before = stack->currentWidget();
    stack->switchTo(1);
    QCOMPARE(stack->currentIndex(), 1);
    QCOMPARE(stack->currentWidget(), before);
    delete stack;
}

void SectionTransitionTest::test_switchToInvalidIndexIsNoop()
{
    auto* stack = makeStack(3);
    stack->switchTo(-1);
    QCOMPARE(stack->currentIndex(), 0);
    stack->switchTo(3);
    QCOMPARE(stack->currentIndex(), 0);
    delete stack;
}

void SectionTransitionTest::test_indexAvailableImmediatelyAfterSwitch()
{
    // La page courante doit etre la cible des que switchTo retourne, meme si
    // une animation est en cours : tout code lisant currentIndex() apres
    // l'appel (restauration du scroll, prepareToClose) doit voir la bonne.
    auto* stack = makeStack(4);
    stack->switchTo(3);
    QCOMPARE(stack->currentIndex(), 3);
    stack->switchTo(1);
    QCOMPARE(stack->currentIndex(), 1);
    delete stack;
}

void SectionTransitionTest::test_outOfOrderSwitchKeepsStackConsistent()
{
    auto* stack = makeStack(5);
    for (int target : { 4, 0, 2, 4, 1 })
    {
        stack->switchTo(target);
        QCOMPARE(stack->currentIndex(), target);
        QCOMPARE(stack->count(), 5);
    }
    delete stack;
}

void SectionTransitionTest::test_interruptedSlideRestoresPosition()
{
    // Changer de section pendant le glissement ne doit laisser aucune page
    // decalee.
    auto* stack = makeStack(3);
    stack->resize(200, 200);
    stack->show();
    const QPoint origin = stack->widget(0)->pos();
    stack->switchTo(1);
    QTest::qWait(30);
    stack->switchTo(2);
    QCOMPARE(stack->widget(1)->pos(), origin);
    QTRY_COMPARE(stack->widget(2)->pos(), origin);
    delete stack;
}

QTEST_MAIN(SectionTransitionTest)
#include "SectionTransition_test.moc"
