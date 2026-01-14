#ifndef QMLPROLOGENGINE_H
#define QMLPROLOGENGINE_H

#include <QObject>
#include <QString>
#include <QMutex>
#include <QQmlEngine>
#include <memory>

// Include SWI-Prolog header for PL_engine_t type
#include <SWI-Prolog.h>

namespace QmlProlog {

/**
 * @brief Prolog engine manager - supports multiple instances
 *
 * Each QmlPrologEngine instance manages its own independent Prolog engine
 * created via PL_create_engine(). This allows multiple isolated Prolog
 * contexts to coexist in the same application.
 *
 * Usage in QML:
 * @code
 * PrologEngine {
 *     id: engine
 *     Component.onCompleted: initialize()
 * }
 * @endcode
 */
class PrologEngine : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool initialized READ isInitialized NOTIFY initializedChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY errorOccurred)

public:
    explicit PrologEngine(QObject* parent = nullptr);
    ~PrologEngine() override;

    bool isInitialized() const { return m_initialized; }
    QString lastError() const { return m_lastError; }

    // Get the engine handle (for internal use by queries)
    PL_engine_t engineHandle() const { return m_engine; }
    QMutex* engineMutex() { return &m_mutex; }

    // Get the default (first) engine instance
    static PrologEngine* defaultEngine();

public slots:
    bool initialize(const QStringList& args = QStringList());
    void shutdown();
    bool consult(const QString& filePath);
    bool consultString(const QString& prologCode);

signals:
    void initializedChanged();
    void errorOccurred(const QString& error);

private:
    void setError(const QString& error);

    PL_engine_t m_engine;
    QMutex m_mutex;
    bool m_initialized;
    QString m_lastError;

    static bool s_mainEngineInitialized;
    static QMutex s_globalMutex;
    static PrologEngine* s_firstEngine;
};

} // namespace QmlProlog

#endif // QMLPROLOGENGINE_H
