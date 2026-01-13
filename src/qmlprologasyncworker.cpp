#include "qmlprolog/qmlprologasyncworker.h"
#include <QDebug>

namespace QmlProlog {

PrologAsyncWorker::PrologAsyncWorker(QObject* parent)
    : QObject(parent)
    , m_cancelled(0)
{
}

void PrologAsyncWorker::setQuery(const QString& name, const QString& module, const QVariantList& args)
{
    m_name = name;
    m_module = module;
    m_arguments = args;
}

void PrologAsyncWorker::start()
{
    // TODO: Implement in Phase 4
    qDebug() << "PrologAsyncWorker::start() - not yet implemented";
}

void PrologAsyncWorker::cancel()
{
    m_cancelled.storeRelease(1);
}

void PrologAsyncWorker::executeQuery()
{
    // TODO: Implement in Phase 4
    qDebug() << "PrologAsyncWorker::executeQuery() - not yet implemented";
}

} // namespace QmlProlog
