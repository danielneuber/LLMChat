#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include <QString>
#include <QStringList>

class EmbeddingStore
{
public:
    struct Chunk
    {
        QString text;
        std::vector<float> embedding;
    };

    void addChung(const QString& text, const std::vector<float>& embedding)
    {
        m_chunks.push_back({ text, embedding });
    }

    QStringList search(const std::vector<float>& query, int topK = 3) const
    {
        std::vector<std::pair<float, int>> scores;

        for (size_t i = 0; i < m_chunks.size(); i++)
        {
            float sim = cosineSimilarity(query, m_chunks[i].embedding);
            scores.push_back({ sim, i });
        }

        std::sort(scores.begin(), scores.end(), [](auto& a, auto& b) { return a.first > b.first; });

        QStringList results;
        for (int i = 0; i < std::min(topK, static_cast<int>(scores.size())); i++)
        {
            results.append(m_chunks[scores[i].second].text);
        }

        return results;
    }

private:
    static float cosineSimilarity(const std::vector<float>& a, const std::vector<float>& b)
    {
        float dot = 0;
        float na = 0;
        float nb = 0;

        for (size_t i = 0; i < a.size(); i++)
        {
            dot += a[i] * b[i];
            na += a[i] * a[i];
            nb += b[i] * b[i];
        }

        return dot / (std::sqrt(na) * std::sqrt(nb) + 1e-8f);
    }

    std::vector<Chunk> m_chunks;
};
