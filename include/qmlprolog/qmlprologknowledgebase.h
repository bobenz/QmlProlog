#ifndef QMLPROLOGKNOWLEDGEBASE_H
#define QMLPROLOGKNOWLEDGEBASE_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QQmlEngine>

namespace QmlProlog {

class PrologEngine;

/**
 * @brief Knowledge base management for Prolog
 */
class PrologKnowledgeBase : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(PrologEngine* engine READ engine WRITE setEngine NOTIFY engineChanged)

public:
    explicit PrologKnowledgeBase(QObject* parent = nullptr);

    PrologEngine* engine() const { return m_engine; }
    void setEngine(PrologEngine* engine);

public slots:
    bool loadFile(const QString& filePath);
    bool loadString(const QString& prologCode);
    bool assertFact(const QString& fact, const QString& module = QString());
    bool retractFact(const QString& fact, const QString& module = QString());
    bool retractAll(const QString& functor, int arity = -1);
    QStringList listPredicates(const QString& module = QString());
    bool createModule(const QString& moduleName);

signals:
    void engineChanged();
    void fileLoaded(const QString& filePath);
    void errorOccurred(const QString& error);

private:
    PrologEngine* m_engine;
};

} // namespace QmlProlog

#endif // QMLPROLOGKNOWLEDGEBASE_H
