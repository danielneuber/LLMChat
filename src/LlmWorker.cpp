#include "LlmWorker.hpp"

#include <QByteArray>

LlmWorker::LlmWorker(QObject* parent)
    : QObject(parent)
{
}

LlmWorker::~LlmWorker()
{
    // Resources must be freed on the worker thread via cleanup().
    // If cleanup() was called correctly this is a no-op.
    cleanup();
}

void LlmWorker::cleanup()
{
    if (m_sampler)
    {
        llama_sampler_free(m_sampler);
        m_sampler = nullptr;
    }
    if (m_context)
    {
        llama_free(m_context);
        m_context = nullptr;
    }
    if (m_model)
    {
        llama_model_free(m_model);
        m_model = nullptr;
    }
    llama_backend_free();
}

void LlmWorker::loadModel(const QString& modelPath, int nCtx)
{
    llama_backend_init();

    llama_model_params model_params = llama_model_default_params();
    m_model = llama_model_load_from_file(modelPath.toStdString().c_str(), model_params);

    if (!m_model)
    {
        emit errorOccurred("Modell konnte nicht geladen werden.");
        return;
    }

    llama_context_params ctx_params = llama_context_default_params();
    ctx_params.n_ctx = nCtx;
    ctx_params.n_batch = 512;
    m_context = llama_init_from_model(m_model, ctx_params);

    if (!m_context)
    {
        emit errorOccurred("Kontext konnte nicht erstellt werden.");
        llama_model_free(m_model);
        return;
    }

    m_sampler = llama_sampler_chain_init(llama_sampler_chain_default_params());
    llama_sampler_chain_add(m_sampler, llama_sampler_init_temp(0.7f));
    llama_sampler_chain_add(m_sampler, llama_sampler_init_min_p(0.05f, 1));
    llama_sampler_chain_add(m_sampler, llama_sampler_init_dist(42));

    emit modelLoaded(true, "Model loaded");
}

void LlmWorker::generate(const QString& prompt, int maxTokens)
{
    if (!m_model || !m_context)
    {
        emit errorOccurred("Modell nicht geladen.");
        return;
    }
    m_abort = false;

    // Tokenisieren
    const llama_vocab* vocab = llama_model_get_vocab(m_model);
    const QByteArray utf8 = prompt.toUtf8();
    std::vector<llama_token> tokens(utf8.size() + 128);
    const int n = llama_tokenize(vocab, utf8.constData(), utf8.size(), tokens.data(), tokens.size(), true, true);
    tokens.resize(n);

    // Prefill
    // llama_kv_cache_clear(m_context);
    llama_batch batch = llama_batch_get_one(tokens.data(), n);
    if (llama_decode(m_context, batch) != 0)
    {
        emit errorOccurred("Decode fehlgeschlagen");
        return;
    }

    // Token-Generation-Loop
    QString fullResponse;
    for (int i = 0; i < maxTokens && !m_abort; i++)
    {
        llama_token id = llama_sampler_sample(m_sampler, m_context, -1);
        if (llama_vocab_is_eog(vocab, id))
        {
            emit generationFinished(fullResponse);
            return;
        }

        char buf[256];
        const int len = llama_token_to_piece(vocab, id, buf, sizeof(buf), 0, true);
        QString piece = QString::fromUtf8(buf, len);
        fullResponse += piece;
        emit tokenGenerated(piece);

        const llama_batch next = llama_batch_get_one(&id, 1);
        llama_decode(m_context, next);
    }

    emit generationFinished(fullResponse);
}

void LlmWorker::abort() { }
