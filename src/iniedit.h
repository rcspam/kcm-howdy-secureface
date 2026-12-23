/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once

#include <QByteArray>
#include <QByteArrayList>
#include <QMap>

#include <algorithm>

// Changes values in the text of Howdy's config.ini and leaves every other line
// as it is. mINI, which loads the file, drops the lines it cannot parse when it
// writes, such as a stamp rule without "=". Lines are read the way Python's
// configparser reads them for Howdy.
namespace IniEdit
{

// section -> key -> value
using Changes = QMap<QByteArray, QMap<QByteArray, QByteArray>>;

inline QByteArray withValues(const QByteArray &content, const Changes &changes)
{
    const bool endsWithNewline = content.isEmpty() || content.endsWith('\n');
    QByteArrayList lines = content.split('\n');
    if (endsWithNewline) {
        lines.removeLast();
    }

    QByteArrayList output;
    Changes missing = changes;
    QByteArray section;
    // where the missing keys of the current section go: after its last value
    qsizetype insertAt = 0;
    // indentation of the last key, -1 when no value can be continued
    int keyIndent = -1;
    bool dropContinuation = false;

    const auto addMissingKeys = [&output, &missing, &section, &insertAt] {
        const auto keys = missing.take(section);
        for (auto it = keys.cbegin(); it != keys.cend(); ++it) {
            output.insert(insertAt++, it.key() + " = " + it.value());
        }
    };

    for (const QByteArray &line : std::as_const(lines)) {
        const QByteArray trimmed = line.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith('#') || trimmed.startsWith(';')) {
            output.append(line);
            continue;
        }

        const int indent = line.indexOf(trimmed);
        if (keyIndent >= 0 && indent > keyIndent) {
            // a line of the value above
            if (!dropContinuation) {
                output.append(line);
                insertAt = output.size();
            }
            continue;
        }
        keyIndent = -1;

        const int headerEnd = trimmed.lastIndexOf(']');
        if (trimmed.startsWith('[') && headerEnd > 1) {
            addMissingKeys();
            section = trimmed.mid(1, headerEnd - 1);
            output.append(line);
            insertAt = output.size();
            continue;
        }

        const auto delimiter = std::find_if(line.cbegin(), line.cend(), [](char c) { return c == '=' || c == ':'; });
        keyIndent = indent;
        dropContinuation = false;
        QByteArray newLine = line;
        if (delimiter != line.cend()) {
            const qsizetype at = delimiter - line.cbegin();
            // configparser ignores the case of the keys
            const QByteArray key = line.left(at).trimmed().toLower();
            const auto values = changes.value(section);
            if (values.contains(key)) {
                qsizetype valueAt = at + 1;
                while (valueAt < line.size() && (line.at(valueAt) == ' ' || line.at(valueAt) == '\t')) {
                    ++valueAt;
                }
                newLine = line.left(valueAt);
                if (valueAt == at + 1 && at > 0 && line.at(at - 1) == ' ') {
                    newLine += ' ';
                }
                newLine += values.value(key);
                if (line.endsWith('\r')) {
                    newLine += '\r';
                }
                dropContinuation = true;
                missing[section].remove(key);
            }
        }
        output.append(newLine);
        insertAt = output.size();
    }
    addMissingKeys();

    // sections the file does not have
    for (auto it = missing.cbegin(); it != missing.cend(); ++it) {
        if (it.value().isEmpty()) {
            continue;
        }
        if (!output.isEmpty() && !output.last().trimmed().isEmpty()) {
            output.append(QByteArray());
        }
        output.append('[' + it.key() + ']');
        for (auto value = it.value().cbegin(); value != it.value().cend(); ++value) {
            output.append(value.key() + " = " + value.value());
        }
    }

    QByteArray result = output.join('\n');
    if (endsWithNewline && !output.isEmpty()) {
        result += '\n';
    }
    return result;
}

}
