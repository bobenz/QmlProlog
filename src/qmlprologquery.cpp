#include "qmlprolog/qmlprologquery.h"
#include "qmlprolog/qmlprologengine.h"
#include <QDebug>

namespace QmlProlog {

PrologQuery::PrologQuery(QObject* parent)
    : QObject(parent)
    , m_engine(nullptr)
    , m_running(false)
    , m_hasMore(false)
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
    }
}

bool PrologQuery::execute()
{
    // TODO: Implement in Phase 2
    qDebug() << "PrologQuery::execute() - not yet implemented";
    return false;
}

QVariant PrologQuery::next()
{
    // TODO: Implement in Phase 2
    qDebug() << "PrologQuery::next() - not yet implemented";
    return QVariant();
}

void PrologQuery::close()
{
    // TODO: Implement in Phase 2
}

void PrologQuery::executeAsync()
{
    // TODO: Implement in Phase 4
    qDebug() << "PrologQuery::executeAsync() - not yet implemented";
}

} // namespace QmlProlog
