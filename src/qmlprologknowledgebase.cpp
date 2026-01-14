#include "qmlprolog/qmlprologknowledgebase.h"
#include "qmlprolog/qmlprologengine.h"
#include <SWI-cpp2.h>
#include <SWI-Prolog.h>
#include <QDebug>

namespace QmlProlog {

PrologKnowledgeBase::PrologKnowledgeBase(QObject* parent)
    : QObject(parent)
    , m_engine(nullptr)
{
}

void PrologKnowledgeBase::setEngine(PrologEngine* engine)
{
    if (m_engine != engine) {
        m_engine = engine;
        emit engineChanged();
    }
}

bool PrologKnowledgeBase::loadFile(const QString& filePath)
{
    PrologEngine* engine = m_engine ? m_engine : PrologEngine::defaultEngine();
    if (!engine) {
        emit errorOccurred("No engine set and no default engine available");
        return false;
    }

    bool success = engine->consult(filePath);
    if (success) {
        emit fileLoaded(filePath);
    }
    return success;
}

bool PrologKnowledgeBase::loadString(const QString& prologCode)
{
    PrologEngine* engine = m_engine ? m_engine : PrologEngine::defaultEngine();
    if (!engine) {
        emit errorOccurred("No engine set and no default engine available");
        return false;
    }
    return engine->consultString(prologCode);
}

bool PrologKnowledgeBase::assertFact(const QString& fact, const QString& module)
{
    PrologEngine* engine = m_engine ? m_engine : PrologEngine::defaultEngine();
    if (!engine || !engine->isInitialized()) {
        emit errorOccurred("Engine not initialized");
        return false;
    }

    try {
        // Build the assertion call
        std::string factStr = fact.toStdString();
        std::string assertCall;

        if (!module.isEmpty()) {
            assertCall = module.toStdString() + ":assert(" + factStr + ")";
        } else {
            assertCall = "assert(" + factStr + ")";
        }

        // Execute the assertion
        PlCall(assertCall.c_str());
        return true;
    }
    catch (const PlException& ex) {
        QString error = QString("Failed to assert fact: %1").arg(QString::fromStdString(ex.as_string()));
        emit errorOccurred(error);
        qWarning() << error;
        return false;
    }
    catch (...) {
        emit errorOccurred("Unknown error asserting fact");
        return false;
    }
}

bool PrologKnowledgeBase::retractFact(const QString& fact, const QString& module)
{
    PrologEngine* engine = m_engine ? m_engine : PrologEngine::defaultEngine();
    if (!engine || !engine->isInitialized()) {
        emit errorOccurred("Engine not initialized");
        return false;
    }

    try {
        // Build the retraction call
        std::string factStr = fact.toStdString();
        std::string retractCall;

        if (!module.isEmpty()) {
            retractCall = module.toStdString() + ":retract(" + factStr + ")";
        } else {
            retractCall = "retract(" + factStr + ")";
        }

        // Execute the retraction
        PlCall(retractCall.c_str());
        return true;
    }
    catch (const PlException& ex) {
        QString error = QString("Failed to retract fact: %1").arg(QString::fromStdString(ex.as_string()));
        emit errorOccurred(error);
        qWarning() << error;
        return false;
    }
    catch (...) {
        emit errorOccurred("Unknown error retracting fact");
        return false;
    }
}

bool PrologKnowledgeBase::retractAll(const QString& functor, int arity)
{
    PrologEngine* engine = m_engine ? m_engine : PrologEngine::defaultEngine();
    if (!engine || !engine->isInitialized()) {
        emit errorOccurred("Engine not initialized");
        return false;
    }

    try {
        // Build the retractall call
        std::string retractCall;

        if (arity >= 0) {
            // Build a term with the specified arity
            std::string args = "";
            for (int i = 0; i < arity; i++) {
                if (i > 0) args += ",";
                args += "_";
            }
            retractCall = "retractall(" + functor.toStdString() + "(" + args + "))";
        } else {
            // Just use the functor as-is (user might provide full term)
            retractCall = "retractall(" + functor.toStdString() + ")";
        }

        // Execute the retraction
        PlCall(retractCall.c_str());
        return true;
    }
    catch (const PlException& ex) {
        QString error = QString("Failed to retract all: %1").arg(QString::fromStdString(ex.as_string()));
        emit errorOccurred(error);
        qWarning() << error;
        return false;
    }
    catch (...) {
        emit errorOccurred("Unknown error in retractAll");
        return false;
    }
}

QStringList PrologKnowledgeBase::listPredicates(const QString& module)
{
    PrologEngine* engine = m_engine ? m_engine : PrologEngine::defaultEngine();
    if (!engine || !engine->isInitialized()) {
        emit errorOccurred("Engine not initialized");
        return QStringList();
    }

    QStringList predicates;

    try {
        // Query for all predicates using current_predicate/1
        PlTerm_var pi;
        PlTermv args(pi);

        PlQuery query(module.isEmpty() ? "current_predicate" : module.toStdString() + ":current_predicate", args);

        while (query.next_solution()) {
            // Get the predicate indicator (Name/Arity)
            // pi should be in form Name/Arity
            std::string piStr = pi.as_string();
            predicates.append(QString::fromStdString(piStr));
        }
    }
    catch (const PlException& ex) {
        QString error = QString("Failed to list predicates: %1").arg(QString::fromStdString(ex.as_string()));
        emit errorOccurred(error);
        qWarning() << error;
    }
    catch (...) {
        emit errorOccurred("Unknown error listing predicates");
    }

    return predicates;
}

bool PrologKnowledgeBase::createModule(const QString& moduleName)
{
    PrologEngine* engine = m_engine ? m_engine : PrologEngine::defaultEngine();
    if (!engine || !engine->isInitialized()) {
        emit errorOccurred("Engine not initialized");
        return false;
    }

    try {
        // Create a module by defining it
        std::string moduleDecl = "module(" + moduleName.toStdString() + ", [])";
        PlCall(moduleDecl.c_str());
        return true;
    }
    catch (const PlException& ex) {
        QString error = QString("Failed to create module: %1").arg(QString::fromStdString(ex.as_string()));
        emit errorOccurred(error);
        qWarning() << error;
        return false;
    }
    catch (...) {
        emit errorOccurred("Unknown error creating module");
        return false;
    }
}

} // namespace QmlProlog
