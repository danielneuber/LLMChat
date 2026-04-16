#include "LlmEngine.hpp"

LlmEngine::LlmEngine(QObject* parent)
    : QObject(parent)
    , m_worker(std::make_unique<LlmWorker>())
{
    m_worker->moveToThread(&m_workerThread);

    connect(this, &LlmEngine::requestLoad, m_worker.get(), &LlmWorker::loadModel);
    connect(this, &LlmEngine::requestGenerate, m_worker.get(), &LlmWorker::generate);
    connect(m_worker.get(), &LlmWorker::modelLoaded, this, &LlmEngine::onModelLoaded);
    connect(m_worker.get(), &LlmWorker::tokenGenerated, this, &LlmEngine::onTokenReceived);
    connect(m_worker.get(), &LlmWorker::generationFinished, this, &LlmEngine::onFinished);
    connect(m_worker.get(), &LlmWorker::errorOccurred, this, &LlmEngine::onError);

    m_workerThread.start();
}

LlmEngine::~LlmEngine()
{
    QMetaObject::invokeMethod(m_worker.get(), "cleanup", Qt::BlockingQueuedConnection);
    m_workerThread.quit();
    m_workerThread.wait();
}

void LlmEngine::loadModel(const QString& path, int nCtx)
{
    emit requestLoad(path, nCtx);
}

void LlmEngine::send(const QString& userMessage)
{
    if (m_busy || !m_modelLoaded)
    {
        return;
    }

    m_busy = true;
    emit busyChanged();

    m_chatHistory.append({ "user", userMessage });
    QString prompt = buildPrompt(userMessage);
    m_lastResponse.clear();
    emit requestGenerate(prompt, 512);
}

void LlmEngine::abort()
{
    m_worker->abort();
}

void LlmEngine::clearHistory()
{
    m_chatHistory.clear();
}

void LlmEngine::setSystemPrompt(const QString& prompt)
{
    m_systemPrompt = prompt;
}

QString LlmEngine::buildPrompt(const QString& userMessage)
{
    QString prompt;
    prompt += "<|im_start|>system\n" + m_systemPrompt + "<|im_end|>\n";
    for (const auto& msg : m_chatHistory)
    {
        prompt += "<|im_start|>" + msg.role + "\n" + msg.content + "<|im_end|>\n";
    }
    prompt += "<|im_start|>assistant\n";
    return prompt;
}

void LlmEngine::onModelLoaded(bool success, const QString& info)
{
    m_modelLoaded = success;
    m_modelInfo = info;
    emit modelLoadedChanged();
    emit modelInfoChanged();
}

void LlmEngine::onTokenReceived(const QString& token)
{
    m_lastResponse += token;
    emit tokenGenerated(token);
    emit lastResponseChanged();
}

void LlmEngine::onFinished(const QString& fullResponse)
{
    m_lastResponse = fullResponse;
    m_chatHistory.append({ "assistant", fullResponse });
    m_busy = false;
    emit lastResponseChanged();
    emit busyChanged();
    emit generationFinished(fullResponse);
}

void LlmEngine::onError(const QString& error)
{
    m_busy = false;
    emit busyChanged();
    emit errorOccurred(error);
}
