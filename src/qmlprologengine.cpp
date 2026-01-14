#include "qmlprolog/qmlprologengine.h"
#include <SWI-cpp2.h>
#include <SWI-Prolog.h>
#include <QDebug>

namespace QmlProlog {

// Static members
bool PrologEngine::s_mainEngineInitialized = false;
QMutex PrologEngine::s_globalMutex;
PrologEngine* PrologEngine::s_firstEngine = nullptr;

PrologEngine::PrologEngine(QObject* parent)
    : QObject(parent)
    , m_engine(nullptr)
    , m_initialized(false)
{
}

PrologEngine::~PrologEngine()
{
    shutdown();
}

bool PrologEngine::initialize(const QStringList& args)
{
    QMutexLocker globalLocker(&s_globalMutex);

    if (m_initialized) {
        qWarning() << "Prolog engine already initialized";
        return true;
    }

    try {
        // First engine needs to initialize the main Prolog system
        if (!s_mainEngineInitialized) {
            // Prepare arguments for Prolog initialization
            QStringList defaultArgs = QStringList() << "qmlprolog" << "--quiet";
            QStringList allArgs = defaultArgs + args;

            std::vector<char*> argv;
            QList<QByteArray> argData;

            for (const QString& arg : allArgs) {
                argData.append(arg.toUtf8());
            }
            for (QByteArray& data : argData) {
                argv.push_back(data.data());
            }

            int argc = argv.size();
            char** argvPtr = argv.data();

            // Initialize main Prolog system
            if (!PL_initialise(argc, argvPtr)) {
                setError("Failed to initialize main Prolog system");
                return false;
            }

            s_mainEngineInitialized = true;
            m_engine = PL_ENGINE_MAIN;  // Use the main engine
        } else {
            // Create a new engine instance
            PL_thread_attr_t attr;
            memset(&attr, 0, sizeof(attr));
            attr.flags = PL_THREAD_NO_DEBUG;

            m_engine = PL_create_engine(&attr);
            if (!m_engine) {
                setError("Failed to create Prolog engine");
                return false;
            }
        }

        m_initialized = true;

        // Register as first engine if not set
        if (!s_firstEngine) {
            s_firstEngine = this;
        }

        emit initializedChanged();
        qDebug() << "Prolog engine initialized successfully";
        return true;
    }
    catch (const PlException& ex) {
        setError(QString("Prolog exception during initialization: %1")
                .arg(QString::fromStdString(ex.as_string())));
        return false;
    }
    catch (...) {
        setError("Unknown exception during Prolog engine initialization");
        return false;
    }
}

void PrologEngine::shutdown()
{
    QMutexLocker locker(&m_mutex);

    if (!m_initialized) {
        return;
    }

    try {
        // Unregister if this is the first engine
        QMutexLocker globalLocker(&s_globalMutex);
        if (s_firstEngine == this) {
            s_firstEngine = nullptr;
        }
        globalLocker.unlock();

        // Don't destroy the main engine, only secondary engines
        if (m_engine && m_engine != PL_ENGINE_MAIN) {
            PL_destroy_engine(m_engine);
        }
        m_engine = nullptr;
        m_initialized = false;
        emit initializedChanged();
        qDebug() << "Prolog engine shut down";
    }
    catch (const PlException& ex) {
        qWarning() << "Exception during shutdown:" << QString::fromStdString(ex.as_string());
    }
}

bool PrologEngine::consult(const QString& filePath)
{
    if (!m_initialized) {
        setError("Engine not initialized");
        return false;
    }

    QMutexLocker locker(&m_mutex);

    try {
        // Set this engine as current
        int rc = PL_set_engine(m_engine, nullptr);
        if (rc != PL_ENGINE_SET) {
            setError("Failed to set engine context");
            return false;
        }

        // Load the file
        PlCall("consult", PlTermv(PlAtom(filePath.toStdString().c_str())));
        qDebug() << "Consulted file:" << filePath;
        return true;
    }
    catch (const PlException& ex) {
        setError(QString("Failed to consult file: %1").arg(QString::fromStdString(ex.as_string())));
        return false;
    }
}

bool PrologEngine::consultString(const QString& prologCode)
{
    if (!m_initialized) {
        setError("Engine not initialized");
        return false;
    }

    QMutexLocker locker(&m_mutex);

    try {
        // Set this engine as current
        int rc = PL_set_engine(m_engine, nullptr);
        if (rc != PL_ENGINE_SET) {
            setError("Failed to set engine context");
            return false;
        }

        // Use load_string to load Prolog code from string
        PlCall("load_files", PlTermv(PlCompound("stream",
            PlTermv(PlTerm_string(prologCode.toStdString())))));
        return true;
    }
    catch (const PlException& ex) {
        setError(QString("Failed to load Prolog code: %1").arg(QString::fromStdString(ex.as_string())));
        return false;
    }
}

void PrologEngine::setError(const QString& error)
{
    m_lastError = error;
    emit errorOccurred(error);
    qWarning() << "Prolog engine error:" << error;
}

PrologEngine* PrologEngine::defaultEngine()
{
    QMutexLocker locker(&s_globalMutex);
    return s_firstEngine;
}

} // namespace QmlProlog
