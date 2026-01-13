#include "qmlprolog/qmlprologengine.h"
#include "qmlprolog/qmlprologknowledgebase.h"
#include "qmlprolog/qmlprologquery.h"
#include <QCoreApplication>
#include <QDebug>
#include <iostream>

using namespace QmlProlog;

void testAssertRetract()
{
    std::cout << "\n=== Test Assert/Retract ===" << std::endl;

    PrologEngine engine;
    if (!engine.initialize()) {
        std::cerr << "Failed to initialize engine" << std::endl;
        return;
    }

    PrologKnowledgeBase kb;
    kb.setEngine(&engine);

    // Assert some facts
    std::cout << "Asserting facts..." << std::endl;
    bool success = kb.assertFact("likes(john, pizza)");
    std::cout << "  assert likes(john, pizza): " << (success ? "✓" : "✗") << std::endl;

    success = kb.assertFact("likes(john, pasta)");
    std::cout << "  assert likes(john, pasta): " << (success ? "✓" : "✗") << std::endl;

    success = kb.assertFact("likes(mary, salad)");
    std::cout << "  assert likes(mary, salad): " << (success ? "✓" : "✗") << std::endl;

    // Query to verify facts were asserted
    std::cout << "\nQuerying asserted facts..." << std::endl;
    PrologQuery query;
    query.setEngine(&engine);
    query.setName("likes");
    query.setArguments(QVariantList{QVariant::fromValue(QVariantMap{{"atom", "john"}}), "$what"});

    QObject::connect(&query, &PrologQuery::solutionFound, [&query]() {
        std::cout << "  John likes: ";
        QVariant what = query.property("what");
        if (what.canConvert<QVariantMap>()) {
            QVariantMap map = what.toMap();
            if (map.contains("atom")) {
                std::cout << map["atom"].toString().toStdString() << std::endl;
            }
        }
    });

    query.execute(true);
    QCoreApplication::processEvents();

    // Retract a fact
    std::cout << "\nRetracting likes(john, pizza)..." << std::endl;
    success = kb.retractFact("likes(john, pizza)");
    std::cout << "  retract: " << (success ? "✓" : "✗") << std::endl;

    // Query again to verify retraction
    std::cout << "\nQuerying after retraction..." << std::endl;
    PrologQuery query2;
    query2.setEngine(&engine);
    query2.setName("likes");
    query2.setArguments(QVariantList{QVariant::fromValue(QVariantMap{{"atom", "john"}}), "$what"});

    QObject::connect(&query2, &PrologQuery::solutionFound, [&query2]() {
        std::cout << "  John likes: ";
        QVariant what = query2.property("what");
        if (what.canConvert<QVariantMap>()) {
            QVariantMap map = what.toMap();
            if (map.contains("atom")) {
                std::cout << map["atom"].toString().toStdString() << std::endl;
            }
        }
    });

    query2.execute(true);
    QCoreApplication::processEvents();
}

void testRetractAll()
{
    std::cout << "\n=== Test RetractAll ===" << std::endl;

    PrologEngine engine;
    if (!engine.initialize()) {
        std::cerr << "Failed to initialize engine" << std::endl;
        return;
    }

    PrologKnowledgeBase kb;
    kb.setEngine(&engine);

    // Assert multiple facts
    std::cout << "Asserting multiple person facts..." << std::endl;
    kb.assertFact("person(john, 25)");
    kb.assertFact("person(mary, 30)");
    kb.assertFact("person(bob, 35)");
    std::cout << "  Asserted 3 person facts" << std::endl;

    // Query to count
    std::cout << "\nQuerying before retractall..." << std::endl;
    PrologQuery query;
    query.setEngine(&engine);
    query.setName("person");
    query.setArguments(QVariantList{"$name", "$age"});

    int count = 0;
    QObject::connect(&query, &PrologQuery::solutionFound, [&]() {
        count++;
    });

    query.execute(true);
    QCoreApplication::processEvents();
    std::cout << "  Found " << count << " person facts" << std::endl;

    // Retract all
    std::cout << "\nRetracting all person/2 facts..." << std::endl;
    bool success = kb.retractAll("person", 2);
    std::cout << "  retractall: " << (success ? "✓" : "✗") << std::endl;

    // Query again
    std::cout << "\nQuerying after retractall..." << std::endl;
    PrologQuery query2;
    query2.setEngine(&engine);
    query2.setName("person");
    query2.setArguments(QVariantList{"$name", "$age"});

    int count2 = 0;
    QObject::connect(&query2, &PrologQuery::solutionFound, [&]() {
        count2++;
    });

    query2.execute(true);
    QCoreApplication::processEvents();
    std::cout << "  Found " << count2 << " person facts (should be 0)" << std::endl;
}

void testListPredicates()
{
    std::cout << "\n=== Test List Predicates ===" << std::endl;

    PrologEngine engine;
    if (!engine.initialize()) {
        std::cerr << "Failed to initialize engine" << std::endl;
        return;
    }

    PrologKnowledgeBase kb;
    kb.setEngine(&engine);

    // Assert some facts to create predicates
    kb.assertFact("test_fact(1)");
    kb.assertFact("test_fact(2)");
    kb.assertFact("another_predicate(a, b)");

    std::cout << "Listing predicates..." << std::endl;
    QStringList predicates = kb.listPredicates();

    std::cout << "  Found " << predicates.size() << " predicates:" << std::endl;
    for (const QString& pred : predicates) {
        if (pred.contains("test_fact") || pred.contains("another_predicate")) {
            std::cout << "    - " << pred.toStdString() << std::endl;
        }
    }
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    std::cout << "=== Knowledge Base Management Tests ===" << std::endl;

    testAssertRetract();
    testRetractAll();
    testListPredicates();

    std::cout << "\n=== All tests completed ===" << std::endl;

    return 0;
}
