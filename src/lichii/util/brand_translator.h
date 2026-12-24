// SPDX-FileCopyrightText: Copyright 2026 KARichii contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstring>
#include <QString>
#include <QTranslator>

/// Shows this program's own name where a text says "Lichii". The texts in the source stay as Lichii
/// has them, so its updates merge without a conflict in every one, and its translations still fit.
/// Install it after the language's translator: Qt asks the newest one first. A text that means Lichii
/// itself must not go through tr().
class BrandTranslator final : public QTranslator {
public:
    /// language is asked for the text first. It must outlive this object, and must not be loaded
    /// again while this one is installed.
    explicit BrandTranslator(const QTranslator* language_ = nullptr) : language{language_} {}

    /// Qt skips the language change event for a translator that says it is empty.
    bool isEmpty() const override {
        return false;
    }

    QString translate(const char* context, const char* source_text, const char* disambiguation,
                      int n) const override {
        if (source_text == nullptr || std::strstr(source_text, "Lichii") == nullptr) {
            return {};
        }
        // The release notes are Lichii's own, so their title keeps its name.
        if (std::strstr(source_text, " new in Lichii") != nullptr ||
            std::strstr(source_text, " New in Lichii") != nullptr) {
            return {};
        }
        QString text;
        if (language != nullptr) {
            text = language->translate(context, source_text, disambiguation, n);
        }
        if (text.isNull()) {
            text = QString::fromUtf8(source_text);
        }
        return text.replace(QStringLiteral("Lichii"), QStringLiteral("KARichii"));
    }

private:
    const QTranslator* language;
};
