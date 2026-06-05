#pragma once

#include <QObject>
#include <QString>

#include "llama.h"

class LlmWorker : public QObject
{
    Q_OBJECT

public:
    explicit LlmWorker(QObject* parent = nullptr);
    ~LlmWorker() override;

public slots:
    void loadModel(const QString& modelPath, int nCtx = 2048);
    void generate(const QString& prompt, int maxTokens);
    void abort();
    void cleanup();

signals:
    void modelLoaded(bool success, const QString& info);
    void tokenGenerated(const QString& token);
    void generationFinished(const QString& fullResponse);
    void errorOccurred(const QString& error);

private:
    llama_model* m_model = nullptr;
    llama_context* m_context = nullptr;
    llama_sampler* m_sampler = nullptr;
    bool m_abort = false;
};
