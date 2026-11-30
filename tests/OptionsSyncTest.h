/* AnyMC Launcher — tests de la synchronisation options.txt. */
#pragma once

#include <QObject>

class OptionsSyncTest : public QObject
{
    Q_OBJECT

private slots:
    void test_readKeepsKeysAndOrder();
    void test_readVersionIsSeparated();
    void test_readMissingFileFails();
    void test_writeAndReadRoundTrip();
    void test_mergeAddsMissingKeysOnly();
    void test_mergeKeepsCurrentValues();
    void test_conflictsDetectDifferencesOnly();
    void test_historyPathIsTimestamped();
};