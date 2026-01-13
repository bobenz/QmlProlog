#ifndef QMLPROLOGASYNCWORKER_H
#define QMLPROLOGASYNCWORKER_H

#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantList>
#include <QAtomicInt>

namespace QmlProlog {

/**
 * @brief Worker for executing Prolog queries asynchronously
 */
class PrologAsyncWorker : public QObject
{
    Q_OBJECT

public:
    explicit PrologAsyncWorker(QObject* parent = nullptr);

    void setQuery(const QString& name, const QString& module, const QVariantList& args);
    void start();
    void cancel();

signals:
    void solutionFound(const QVariant& solution);
    void finished(const QVariantList& allSolutions);
    void errorOccurred(const QString& error);
    void progressChanged(int solutionsFound);

private slots:
    void executeQuery();

private:
    QString m_name;
    QString m_module;
    QVariantList m_arguments;
    QAtomicInt m_cancelled;
};

} // namespace QmlProlog

#endif // QMLPROLOGASYNCWORKER_H
