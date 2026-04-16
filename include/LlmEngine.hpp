#pragma once

#include "LlmWorker.hpp"

#include <QObject>
#include <QString>
#include <QThread>
#include <QQmlEngine>

#include <memory>

class LlmEngine : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool modelLoaded READ modelLoaded NOTIFY modelLoadedChanged)
    Q_PROPERTY(QString lastResponse READ lastResponse NOTIFY lastResponseChanged)
    Q_PROPERTY(QString modelInfo READ modelInfo NOTIFY modelInfoChanged)

public:
    explicit LlmEngine(QObject* parent = nullptr);
    ~LlmEngine() override;

    bool busy() const
    {
        return m_busy;
    }
    bool modelLoaded() const
    {
        return m_modelLoaded;
    }
    QString lastResponse() const
    {
        return m_lastResponse;
    }
    QString modelInfo() const
    {
        return m_modelInfo;
    }

    Q_INVOKABLE void loadModel(const QString& path, int nCtx = 2048);
    Q_INVOKABLE void send(const QString& userMessage);
    Q_INVOKABLE void abort();
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE void setSystemPrompt(const QString& prompt);

signals:
    void busyChanged();
    void modelLoadedChanged();
    void lastResponseChanged();
    void modelInfoChanged();
    void tokenGenerated(const QString& token);
    void generationFinished(const QString& fullResponse);
    void errorOccurred(const QString& error);

    void requestLoad(const QString& path, int nCtx);
    void requestGenerate(const QString& prompt, int maxTokens);

private slots:
    void onModelLoaded(bool success, const QString& info);
    void onTokenReceived(const QString& token);
    void onFinished(const QString& fullResponse);
    void onError(const QString& error);

private:
    QString buildPrompt(const QString& userMessage);

    QThread m_workerThread;
    std::unique_ptr<LlmWorker> m_worker = nullptr;

    bool m_busy = false;
    bool m_modelLoaded = false;
    QString m_lastResponse = { };
    QString m_modelInfo = { };

    QString m_systemPrompt = "Du bist ein hilfreicher Assistent.";
    struct Message
    {
        QString role;
        QString content;
    };
    QList<Message> m_chatHistory;
};
