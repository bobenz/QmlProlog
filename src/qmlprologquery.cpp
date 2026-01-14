#include "qmlprolog/qmlprologquery.h"
#include "qmlprolog/qmlprologengine.h"
#include "qmlprolog/qmlprologtypeconverter.h"
#include <SWI-cpp2.h>
#include <SWI-Prolog.h>
#include <QDebug>
#include <QThread>
#include <QTimer>
#include <QMetaProperty>
#include <QJsonArray>
#include <QJsonObject>
#include <memory>
#include <cstring>

namespace QmlProlog {

// Worker thread for async query execution
class PrologQuery::QueryWorker : public QThread
{
    Q_OBJECT

public:
    QueryWorker(PL_engine_t engine, const QString& name, const QString& module,
                const QVariantList& arguments, const QStringList& varNames,
                const QList<int>& varIndices, bool fetchAll)
        : m_engine(engine)
        , m_name(name)
        , m_module(module)
        , m_arguments(arguments)
        , m_variableNames(varNames)
        , m_variableIndices(varIndices)
        , m_fetchAll(fetchAll)
    {
    }

signals:
    void solutionFound(const QVariantMap& solution);
    void complete(bool allFetched);
    void error(const QString& errorMsg);

protected:
    void run() override
    {
        try {
            // NOTE: For multi-engine support, queries should execute in the context
            // of the engine that created them. Since SWI-Prolog's threading model
            // is complex, for now we'll execute in the main engine's context.
            // This is sufficient for single-engine use cases and will need refinement
            // for true multi-engine async queries.

            // Simply use the existing engine - it's already initialized

            // Convert QVariantList arguments to PlTermv
            // Keep PlTerm_var objects alive for the query lifetime
            std::vector<PlTerm_var> terms;
            terms.reserve(m_arguments.size());

            for (const QVariant& arg : m_arguments) {
                PlTerm_var term;
                TypeConverter::variantToTerm(arg, term);
                terms.push_back(std::move(term));
            }

            // Build PlTermv from vector
            PlTermv plArgs(terms.size());
            for (size_t i = 0; i < terms.size(); ++i) {
                plArgs[i].unify_term(terms[i]);
            }

            // Create query
            std::string predicateName = m_name.toStdString();
            if (!m_module.isEmpty()) {
                predicateName = m_module.toStdString() + ":" + predicateName;
            }

            PlQuery query(predicateName.c_str(), plArgs);

            // Execute query
            int solutionCount = 0;
            while (query.next_solution()) {
                // Extract variable values
                QVariantMap solution;
                for (int i = 0; i < m_variableNames.size(); ++i) {
                    QString varName = m_variableNames[i];
                    int argIndex = m_variableIndices[i];
                    PlTerm value = terms[argIndex];
                    QVariant qValue = TypeConverter::termToVariant(value);
                    solution[varName] = qValue;
                }

                // Signal solution to main thread
                emit solutionFound(solution);
                solutionCount++;

                if (!m_fetchAll) {
                    // Incremental mode - stop after one solution
                    break;
                }
            }

            // Check if there are more solutions
            bool hasMore = false;
            if (!m_fetchAll && solutionCount > 0) {
                // Try to peek if there's another solution
                hasMore = query.next_solution();
                if (hasMore) {
                    // Rewind the query for next() call
                    query.cut();
                }
            }

            emit complete(!hasMore);
        }
        catch (const PlException& ex) {
            emit error(QString("Prolog exception: %1").arg(QString::fromStdString(ex.as_string())));
            emit complete(true);
        }
        catch (...) {
            emit error("Unknown exception during query execution");
            emit complete(true);
        }
    }

private:
    PL_engine_t m_engine;
    QString m_name;
    QString m_module;
    QVariantList m_arguments;
    QStringList m_variableNames;
    QList<int> m_variableIndices;
    bool m_fetchAll;
};

// PrologQuery implementation

PrologQuery::PrologQuery(QObject* parent)
    : QObject(parent)
    , m_engine(nullptr)
    , m_running(false)
    , m_hasMore(false)
    , m_fetchAll(false)
    , m_notifyAll(false)
    , m_worker(nullptr)
    , m_cancelled(0)
{
}

PrologQuery::~PrologQuery()
{
    close();
}

void PrologQuery::setEngine(PrologEngine* engine)
{
    if (m_engine != engine) {
        m_engine = engine;
        emit engineChanged();
    }
}

void PrologQuery::setName(const QString& name)
{
    if (m_name != name) {
        m_name = name;
        emit nameChanged();
    }
}

void PrologQuery::setModule(const QString& module)
{
    if (m_module != module) {
        m_module = module;
        emit moduleChanged();
    }
}

void PrologQuery::setArguments(const QVariantList& args)
{
    if (m_arguments != args) {
        m_arguments = args;
        emit argumentsChanged();
        parseVariables();
    }
}

QVariant PrologQuery::result() const
{
    // Convert accumulated results to JSON array
    QJsonArray jsonArray;
    for (const QVariant& solution : m_allResults) {
        if (solution.canConvert<QVariantMap>()) {
            jsonArray.append(QJsonObject::fromVariantMap(solution.toMap()));
        }
    }
    return QVariant::fromValue(jsonArray);
}

void PrologQuery::setNotifyAll(bool notifyAll)
{
    if (m_notifyAll != notifyAll) {
        m_notifyAll = notifyAll;
        emit notifyAllChanged();
    }
}

void PrologQuery::execute(bool fetchAll)
{
    if (m_running) {
        qWarning() << "Query already running";
        return;
    }

    // Use default engine if not set
    PrologEngine* engine = m_engine ? m_engine : PrologEngine::defaultEngine();

    if (!engine) {
        setError("No engine set and no default engine available");
        return;
    }

    if (!engine->isInitialized()) {
        setError("Engine not initialized");
        return;
    }

    if (m_name.isEmpty()) {
        setError("Query name not set");
        return;
    }

    m_fetchAll = fetchAll;
    m_running = true;
    m_cancelled.storeRelaxed(0);  // Reset cancellation flag
    emit runningChanged();

    // Clear previous results if starting fresh
    clearResults();

    // For now, execute synchronously in main thread
    // TODO: Move to worker thread for true async execution
    QTimer::singleShot(0, this, [this, fetchAll]() {
        try {
            // Convert arguments
            std::vector<PlTerm_var> terms;
            terms.reserve(m_arguments.size());

            for (const QVariant& arg : m_arguments) {
                PlTerm_var term;
                TypeConverter::variantToTerm(arg, term);
                terms.push_back(std::move(term));
            }

            // Build PlTermv
            PlTermv plArgs(terms.size());
            for (size_t i = 0; i < terms.size(); ++i) {
                plArgs[i].unify_term(terms[i]);
            }

            // Create query
            std::string predicateName = m_name.toStdString();
            if (!m_module.isEmpty()) {
                predicateName = m_module.toStdString() + ":" + predicateName;
            }

            PlQuery query(predicateName.c_str(), plArgs);

            // Execute
            int solutionCount = 0;
            while (query.next_solution()) {
                // Check for cancellation
                if (m_cancelled.loadRelaxed()) {
                    break;
                }

                // Extract variable values
                QVariantMap solution;
                for (int i = 0; i < m_variableNames.size(); ++i) {
                    QString varName = m_variableNames[i];
                    int argIndex = m_variableIndices[i];
                    PlTerm value = terms[argIndex];
                    QVariant qValue = TypeConverter::termToVariant(value);
                    solution[varName] = qValue;
                }

                // Process solution
                onWorkerSolutionFound(solution);
                solutionCount++;

                if (!fetchAll) {
                    break;
                }
            }

            // Check if there are more solutions
            bool hasMore = false;
            if (!fetchAll && solutionCount > 0) {
                // Try to peek if there's another solution
                hasMore = query.next_solution();
            }

            onWorkerComplete(!hasMore);
        }
        catch (const PlException& ex) {
            setError(QString("Prolog exception: %1").arg(QString::fromStdString(ex.as_string())));
            onWorkerComplete(true);
        }
        catch (...) {
            setError("Unknown exception during query execution");
            onWorkerComplete(true);
        }
    });
}

void PrologQuery::next()
{
    if (m_running) {
        qWarning() << "Query already running";
        return;
    }

    if (!m_hasMore) {
        qWarning() << "No more solutions available";
        return;
    }

    // Execute one more solution
    execute(false);
}

void PrologQuery::cancel()
{
    if (!m_running) {
        return;
    }

    // Set cancellation flag
    m_cancelled.storeRelaxed(1);

    // Stop the worker
    close();

    // Emit completion signal
    emit complete(true);
}

void PrologQuery::close()
{
    if (m_worker) {
        if (m_worker->isRunning()) {
            m_worker->quit();
            m_worker->wait();
        }
        m_worker = nullptr;
    }

    m_running = false;
    m_hasMore = false;
    emit runningChanged();
    emit hasMoreChanged();
}

void PrologQuery::parseVariables()
{
    m_variableNames.clear();
    m_variableIndices.clear();

    for (int i = 0; i < m_arguments.size(); ++i) {
        const QVariant& arg = m_arguments[i];
        if (arg.userType() == QMetaType::QString) {
            QString str = arg.toString();
            if (str.startsWith('$')) {
                // This is a variable marker
                QString varName = str.mid(1);  // Remove '$' prefix
                m_variableNames.append(varName);
                m_variableIndices.append(i);
            }
        }
    }
}

void PrologQuery::updateQmlProperties(const QVariantMap& solution)
{
    // Update QML-declared properties using QMetaProperty system
    const QMetaObject* metaObj = metaObject();
    int baseCount = PrologQuery::staticMetaObject.propertyCount();

    for (auto it = solution.begin(); it != solution.end(); ++it) {
        QString propName = it.key();
        QVariant value = it.value();

        int propIndex = metaObj->indexOfProperty(propName.toUtf8().constData());
        if (propIndex >= baseCount) {
            // This is a QML-declared property
            QMetaProperty prop = metaObj->property(propIndex);
            prop.write(this, value);

            // Emit change signal
            QMetaMethod signal = prop.notifySignal();
            if (signal.isValid()) {
                signal.invoke(this, Qt::QueuedConnection);
            }
        }
    }
}

void PrologQuery::setError(const QString& error)
{
    m_error = error;
    emit errorOccurred(error);
    qWarning() << "PrologQuery error:" << error;
}

void PrologQuery::clearResults()
{
    m_allResults.clear();
    m_error.clear();
}

void PrologQuery::onWorkerSolutionFound(const QVariantMap& solution)
{
    // Update QML properties
    updateQmlProperties(solution);

    // Accumulate in results
    m_allResults.append(solution);
    emit resultsChanged();
    emit solutionFound();

    // If notifyAll is enabled and we're in fetchAll mode, emit progress
    if (m_notifyAll && m_fetchAll) {
        emit complete(false);  // false indicates more solutions expected
    }
}

void PrologQuery::onWorkerComplete(bool allFetched)
{
    m_running = false;
    m_hasMore = !allFetched;

    emit runningChanged();
    emit hasMoreChanged();
    emit complete(allFetched);

    m_worker = nullptr;  // Will be deleted by deleteLater
}

} // namespace QmlProlog

#include "qmlprologquery.moc"
