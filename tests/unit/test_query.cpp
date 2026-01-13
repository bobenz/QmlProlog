#include <QCoreApplication>
#include <QDebug>
#include <QEventLoop>
#include <QTimer>
#include "qmlprolog/qmlprologengine.h"
#include "qmlprolog/qmlprologquery.h"

using namespace QmlProlog;

void testBasicQuery()
{
    qDebug() << "\n=== Testing Basic Query ===" << Qt::endl;

    PrologEngine engine;
    if (!engine.initialize()) {
        qDebug() << "Failed to initialize engine:" << engine.lastError();
        return;
    }

    // Load test facts
    engine.consultString("member(1, [1,2,3]). member(2, [1,2,3]). member(3, [1,2,3]).");

    // Create query with explicit property
    PrologQuery query;
    query.setEngine(&engine);
    query.setName("member");
    query.setArguments(QVariantList{"$X", QVariantList{1, 2, 3}});

    // Wait for completion
    QEventLoop loop;
    QObject::connect(&query, &PrologQuery::complete, &loop, &QEventLoop::quit);

    int solutionCount = 0;
    QObject::connect(&query, &PrologQuery::solutionFound, [&]() {
        solutionCount++;
        qDebug() << "  ✓ Solution" << solutionCount << "found";
    });

    // Execute and fetch all solutions
    query.execute(true);
    QTimer::singleShot(2000, &loop, &QEventLoop::quit);  // Timeout fallback
    loop.exec();

    qDebug() << "  Total solutions:" << solutionCount;
    qDebug() << "  Running:" << query.isRunning();
    qDebug() << "  HasMore:" << query.hasMore();

    if (solutionCount == 3) {
        qDebug() << "  ✓ Query test passed!";
    } else {
        qDebug() << "  ✗ Expected 3 solutions, got" << solutionCount;
    }

    engine.shutdown();
}

void testIncrementalQuery()
{
    qDebug() << "\n=== Testing Incremental Query ===" << Qt::endl;

    PrologEngine engine;
    if (!engine.initialize()) {
        qDebug() << "Failed to initialize engine:" << engine.lastError();
        return;
    }

    // Load test facts
    engine.consultString("likes(john, pizza). likes(john, pasta). likes(mary, salad).");

    // Create query
    PrologQuery query;
    query.setEngine(&engine);
    query.setName("likes");
    query.setArguments(QVariantList{"#john", "$what"});

    // Wait for completion
    QEventLoop loop;
    int solutionCount = 0;

    QObject::connect(&query, &PrologQuery::complete, [&](bool allFetched) {
        solutionCount++;
        qDebug() << "  ✓ Solution" << solutionCount << "fetched";
        qDebug() << "    All fetched:" << allFetched;
        qDebug() << "    Has more:" << query.hasMore();

        if (query.hasMore() && solutionCount < 2) {
            // Get next solution
            QTimer::singleShot(100, &query, [&query]() {
                query.next();
            });
        } else {
            loop.quit();
        }
    });

    // Execute one at a time
    query.execute(false);
    QTimer::singleShot(2000, &loop, &QEventLoop::quit);  // Timeout fallback
    loop.exec();

    if (solutionCount == 2) {
        qDebug() << "  ✓ Incremental query test passed!";
    } else {
        qDebug() << "  ✗ Expected 2 solutions, got" << solutionCount;
    }

    engine.shutdown();
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    qDebug() << "======================================";
    qDebug() << "  QmlProlog Query Test Suite";
    qDebug() << "======================================";

    testBasicQuery();
    testIncrementalQuery();

    qDebug() << "\n======================================";
    qDebug() << "  Query Tests Completed!";
    qDebug() << "======================================\n";

    return 0;
}
