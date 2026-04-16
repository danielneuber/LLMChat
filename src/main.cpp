#include "LlmEngine.hpp"
#include "EmbeddingStore.hpp"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QUrl>

int main(int argc, char** argv)
{
    const QString model_path = "/Users/daniel/Developer/AI/llama.cpp/build/models/qwen2.5-3b-instruct-q4_k_m.gguf";
    // const QString prompt = "Erkläre kurz, was ein HMI ist.";

    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    engine.addImportPath(":/.");

    std::unique_ptr<EmbeddingStore> embeddingStore = std::make_unique<EmbeddingStore>();
    std::unique_ptr<LlmEngine> llmEngine = std::make_unique<LlmEngine>();
    std::unique_ptr<LlmEngine> llmAutocompleteEngine = std::make_unique<LlmEngine>();
    llmAutocompleteEngine->setSystemPrompt("You are a single-word autocomplete engine. "
                                           "The user sends an incomplete sentence. "
                                           "Reply with exactly one word that would naturally continue it. "
                                           "No punctuation, no explanation, no sentence — one word only.");

    llmEngine->loadModel(model_path);
    llmAutocompleteEngine->loadModel(model_path);

    qmlRegisterSingletonInstance<LlmEngine>("LlmHMIChat", 1, 0, "LlmEngine", llmEngine.get());
    qmlRegisterSingletonInstance<LlmEngine>("LlmHMIChat", 1, 0, "LlmAutocompleteEngine", llmAutocompleteEngine.get());

    const QUrl url(QStringLiteral("qrc:/qml/Main.qml"));

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject* obj, const QUrl& objUrl)
        {
            if (!obj && url == objUrl)
            {
                QCoreApplication::exit(-1);
            }
        },
        Qt::QueuedConnection);
    engine.load(url);

    return QGuiApplication::exec();
}
