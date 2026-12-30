/* AnyMC Launcher — tests des requêtes pures sur les instances. */
#pragma once

#include <QObject>

class InstanceFilterTest : public QObject
{
    Q_OBJECT

private slots:
    void test_matchesEmptyTerm_returnsAll();
    void test_matchesName_caseInsensitive();
    void test_matchesGroup();
    void test_matchesId();
    void test_matchesTrimsTerm();
    void test_queryFiltersByTerm();
    void test_queryFiltersByLoader();
    void test_querySortsNameNaturally();
    void test_querySortsLastLaunchDescending();
    void test_querySortsVersionNaturally();
    void test_queryGroupsFirst();
    void test_modeFromString_mapsSettingsValues();
    void test_modeToString_roundTrips();
    void test_querySortsSizeDescending();
    void test_querySortsSizeFallsBackToName();
    void test_availableLoaders_listsPresentLoadersSorted();
    void test_anyLoaderMatches_caseInsensitive();
    void test_directorySize_sumsRecursively();
    void test_directorySize_missingRoot_isZero();
};
