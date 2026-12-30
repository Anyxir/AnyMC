/* AnyMC Launcher — tests de la transition entre sections de la coquille. */
#pragma once

#include <QObject>

class SectionTransitionTest : public QObject
{
    Q_OBJECT

private slots:
    void test_switchToChangesIndex();
    void test_switchToSameIndexIsNoop();
    void test_switchToInvalidIndexIsNoop();
    void test_indexAvailableImmediatelyAfterSwitch();
    void test_outOfOrderSwitchKeepsStackConsistent();
    void test_interruptedSlideRestoresPosition();
};
