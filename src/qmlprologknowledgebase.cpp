#include "qmlprolog/qmlprologknowledgebase.h"
#include "qmlprolog/qmlprologengine.h"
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
    if (!m_engine) {
        qWarning() << "No engine set";
        return false;
    }
    return m_engine->consult(filePath);
}

bool PrologKnowledgeBase::loadString(const QString& prologCode)
{
    if (!m_engine) {
        qWarning() << "No engine set";
        return false;
    }
    return m_engine->consultString(prologCode);
}

bool PrologKnowledgeBase::assertFact(const QString& fact, const QString& module)
{
    // TODO: Implement in Phase 3
    Q_UNUSED(fact);
    Q_UNUSED(module);
    qDebug() << "assertFact() - not yet implemented";
    return false;
}

bool PrologKnowledgeBase::retractFact(const QString& fact, const QString& module)
{
    // TODO: Implement in Phase 3
    Q_UNUSED(fact);
    Q_UNUSED(module);
    qDebug() << "retractFact() - not yet implemented";
    return false;
}

bool PrologKnowledgeBase::retractAll(const QString& functor, int arity)
{
    // TODO: Implement in Phase 3
    Q_UNUSED(functor);
    Q_UNUSED(arity);
    qDebug() << "retractAll() - not yet implemented";
    return false;
}

QStringList PrologKnowledgeBase::listPredicates(const QString& module)
{
    // TODO: Implement in Phase 3
    Q_UNUSED(module);
    qDebug() << "listPredicates() - not yet implemented";
    return QStringList();
}

bool PrologKnowledgeBase::createModule(const QString& moduleName)
{
    // TODO: Implement in Phase 3
    Q_UNUSED(moduleName);
    qDebug() << "createModule() - not yet implemented";
    return false;
}

} // namespace QmlProlog
