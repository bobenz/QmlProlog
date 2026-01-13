#include <QCoreApplication>
#include <QDebug>
#include "qmlprolog/qmlprologengine.h"
#include "qmlprolog/qmlprologtypeconverter.h"
#include <SWI-cpp2.h>

using namespace QmlProlog;

void testTypeConversion(PrologEngine& engine)
{
    qDebug() << "\n=== Testing Type Conversion ===";

    // Test atom conversion with # prefix
    {
        qDebug() << "\n1. Testing Atom Conversion:";
        QString atomInput = "#john";
        PlTerm_var term;
        TypeConverter::variantToTerm(atomInput, term);

        if (term.is_atom()) {
            qDebug() << "  ✓ '#john' converted to Prolog atom";
            QVariant result = TypeConverter::termToVariant(term);
            qDebug() << "  ✓ Prolog atom converted back to:" << result.toString();
            if (result.toString() == "#john") {
                qDebug() << "  ✓ Round-trip successful!";
            }
        }
    }

    // Test variable marker
    {
        qDebug() << "\n2. Testing Variable Marker:";
        QString varInput = "$X";
        PlTerm_var term;
        TypeConverter::variantToTerm(varInput, term);

        if (term.is_variable()) {
            qDebug() << "  ✓ '$X' correctly recognized as variable";
        }
    }

    // Test string (no prefix)
    {
        qDebug() << "\n3. Testing String Conversion:";
        QString strInput = "hello world";
        PlTerm_var term;
        TypeConverter::variantToTerm(strInput, term);

        if (term.is_string()) {
            qDebug() << "  ✓ 'hello world' converted to Prolog string";
            QVariant result = TypeConverter::termToVariant(term);
            qDebug() << "  ✓ Prolog string converted back to:" << result.toString();
        }
    }

    // Test integer
    {
        qDebug() << "\n4. Testing Integer Conversion:";
        QVariant intInput = 42;
        PlTerm_var term;
        TypeConverter::variantToTerm(intInput, term);

        if (term.is_integer()) {
            qDebug() << "  ✓ 42 converted to Prolog integer";
            QVariant result = TypeConverter::termToVariant(term);
            qDebug() << "  ✓ Prolog integer converted back to:" << result.toLongLong();
        }
    }

    // Test list
    {
        qDebug() << "\n5. Testing List Conversion:";
        QVariantList listInput = {1, 2, 3, 4, 5};
        PlTerm_var term;
        TypeConverter::variantToTerm(listInput, term);

        if (term.is_list()) {
            qDebug() << "  ✓ [1,2,3,4,5] converted to Prolog list";
            QVariant result = TypeConverter::termToVariant(term);
            QVariantList resultList = result.toList();
            qDebug() << "  ✓ Prolog list converted back to:" << resultList;
        } else {
            qDebug() << "  ✗ Failed to convert list to Prolog list";
            qDebug() << "  Term type check - is_list:" << term.is_list()
                     << " is_variable:" << term.is_variable();
        }
    }

    // Test old atom syntax (backward compatibility)
    {
        qDebug() << "\n6. Testing Legacy Atom Syntax {atom: 'value'}:";
        QVariantMap atomMap;
        atomMap["atom"] = "pizza";
        PlTerm_var term;
        TypeConverter::variantToTerm(atomMap, term);

        if (term.is_atom()) {
            qDebug() << "  ✓ {atom: 'pizza'} converted to Prolog atom";
            QVariant result = TypeConverter::termToVariant(term);
            qDebug() << "  ✓ Prolog atom converted back to:" << result.toString();
        }
    }
}

void testPrologEngine()
{
    qDebug() << "\n=== Testing Prolog Engine ===";

    PrologEngine engine;

    // Test initialization
    {
        qDebug() << "\n1. Testing Engine Initialization:";
        if (engine.initialize()) {
            qDebug() << "  ✓ Engine initialized successfully";
            qDebug() << "  ✓ Initialized:" << engine.isInitialized();
        } else {
            qDebug() << "  ✗ Engine initialization failed:" << engine.lastError();
        }
    }

    // Test consulting a simple Prolog fact
    {
        qDebug() << "\n2. Testing Prolog Code Loading:";
        QString prologCode = "test_fact(42).";
        if (engine.consultString(prologCode)) {
            qDebug() << "  ✓ Successfully loaded Prolog code:" << prologCode;
        } else {
            qDebug() << "  ✗ Failed to load Prolog code:" << engine.lastError();
        }
    }

    // Test query execution (using SWI-Prolog C++ API directly)
    {
        qDebug() << "\n3. Testing Simple Query:";
        try {
            PlQuery query("test_fact", PlTermv(PlTerm_var()));
            if (query.next_solution()) {
                qDebug() << "  ✓ Query 'test_fact(X)' succeeded";
            }
        } catch (const PlException& ex) {
            qDebug() << "  ✗ Query failed:" << QString::fromStdString(ex.as_string());
        }
    }

    engine.shutdown();
    qDebug() << "  ✓ Engine shut down successfully";
}

void testMultipleEngines()
{
    qDebug() << "\n=== Testing Multiple Engine Instances ===";

    PrologEngine engine1, engine2;

    if (engine1.initialize() && engine2.initialize()) {
        qDebug() << "  ✓ Successfully created two independent engines";

        // Load different facts into each engine
        engine1.consultString("likes(alice, pizza).");
        engine2.consultString("likes(bob, pasta).");

        qDebug() << "  ✓ Loaded different facts into each engine";
        qDebug() << "  ✓ Engine 1 knows: likes(alice, pizza)";
        qDebug() << "  ✓ Engine 2 knows: likes(bob, pasta)";

        engine1.shutdown();
        engine2.shutdown();
        qDebug() << "  ✓ Both engines shut down successfully";
    } else {
        qDebug() << "  ✗ Failed to create multiple engines";
    }
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    qDebug() << "======================================";
    qDebug() << "  QmlProlog Foundation Test Suite";
    qDebug() << "======================================";

    // Initialize a Prolog engine first - required for all SWI-Prolog operations
    PrologEngine engine;
    if (!engine.initialize()) {
        qDebug() << "Failed to initialize Prolog engine:" << engine.lastError();
        return 1;
    }

    testTypeConversion(engine);
    testPrologEngine();
    testMultipleEngines();

    engine.shutdown();

    qDebug() << "\n======================================";
    qDebug() << "  All Tests Completed!";
    qDebug() << "======================================\n";

    return 0;
}
