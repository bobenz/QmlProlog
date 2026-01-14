#ifndef QMLPROLOGQUERY_H
#define QMLPROLOGQUERY_H

#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QQmlEngine>
#include <QAtomicInt>

namespace QmlProlog {

class PrologEngine;

/**
 * @brief QML element for executing Prolog queries
 *
 * Usage:
 * @code
 * PrologQuery {
 *     engine: myEngine
 *     name: "member"
 *     arguments: ['$result', [1, 2, 3]]
 *     // 'result' property auto-created and reactive
 * }
 * @endcode
 */
class PrologQuery : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(PrologEngine* engine READ engine WRITE setEngine NOTIFY engineChanged)
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(QString module READ module WRITE setModule NOTIFY moduleChanged)
    Q_PROPERTY(QVariantList arguments READ arguments WRITE setArguments NOTIFY argumentsChanged)
    Q_PROPERTY(QVariant result READ result NOTIFY resultsChanged)
    Q_PROPERTY(bool running READ isRunning NOTIFY runningChanged)
    Q_PROPERTY(bool hasMore READ hasMore NOTIFY hasMoreChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorOccurred)
    Q_PROPERTY(bool notifyAll READ notifyAll WRITE setNotifyAll NOTIFY notifyAllChanged)

public:
    explicit PrologQuery(QObject* parent = nullptr);
    ~PrologQuery() override;

    PrologEngine* engine() const { return m_engine; }
    void setEngine(PrologEngine* engine);

    QString name() const { return m_name; }
    void setName(const QString& name);

    QString module() const { return m_module; }
    void setModule(const QString& module);

    QVariantList arguments() const { return m_arguments; }
    void setArguments(const QVariantList& args);

    QVariant result() const;

    bool isRunning() const { return m_running; }
    bool hasMore() const { return m_hasMore; }
    QString error() const { return m_error; }

    bool notifyAll() const { return m_notifyAll; }
    void setNotifyAll(bool notifyAll);

public slots:
    void execute(bool fetchAll);
    void next();
    void cancel();
    void close();

signals:
    void engineChanged();
    void nameChanged();
    void moduleChanged();
    void argumentsChanged();
    void resultsChanged();
    void runningChanged();
    void hasMoreChanged();
    void errorOccurred(const QString& error);
    void complete(bool allFetched);
    void solutionFound();
    void notifyAllChanged();

private:
    class QueryWorker;  // Forward declaration

    void parseVariables();
    void updateQmlProperties(const QVariantMap& solution);
    void setError(const QString& error);
    void clearResults();
    void onWorkerSolutionFound(const QVariantMap& solution);
    void onWorkerComplete(bool allFetched);

    PrologEngine* m_engine;
    QString m_name;
    QString m_module;
    QVariantList m_arguments;
    QVariantList m_allResults;  // Accumulates all solutions
    bool m_running;
    bool m_hasMore;
    QString m_error;
    bool m_fetchAll;
    bool m_notifyAll;  // Emit complete(false) for each solution when true

    // Query execution state
    QStringList m_variableNames;  // Names of $variables in arguments
    QList<int> m_variableIndices;  // Indices of variables in arguments
    QueryWorker* m_worker;  // Worker thread
    QAtomicInt m_cancelled;  // Cancellation flag
};

} // namespace QmlProlog

#endif // QMLPROLOGQUERY_H
