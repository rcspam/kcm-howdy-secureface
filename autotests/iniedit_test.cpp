/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include <QTest>

#include "iniedit.h"

class IniEditTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void keepsEveryOtherLine()
    {
        const QByteArray before =
            "# Howdy config file\n"
            "\n"
            "[video]\n"
            "# The certainty of the detected face\n"
            "certainty = 3.5\n"
            "device_path = /dev/v4l/by-path/pci-0000:00:14.0-usb-0:6:1.2-video-index0\n"
            "a line nobody understands\n"
            "\n"
            "[rubberstamps]\n"
            "enabled = false\n"
            "stamp_rules =\n"
            "\tnod\t\t5s\t\tfailsafe\n"
            "\thotkey\t\t10s\t\tfailsafe     key=esc\n"
            "\n"
            "[debug]\n"
            "end_report = false\n";
        QByteArray after = before;
        after.replace("certainty = 3.5", "certainty = 3.4");
        QCOMPARE(IniEdit::withValues(before, {{"video", {{"certainty", "3.4"}}}}), after);
        QCOMPARE(IniEdit::withValues(before, {}), before);
    }

    void changesOnlyTheNamedSection()
    {
        QCOMPARE(IniEdit::withValues("[a]\nenabled = false\n[b]\nenabled = false\n", {{"b", {{"enabled", "true"}}}}),
                 QByteArray("[a]\nenabled = false\n[b]\nenabled = true\n"));
    }

    void doesNotTakeAStampOptionForAKey()
    {
        // "min_distance" would be a key if the indented line was read alone
        const QByteArray ini = "[rubberstamps]\nstamp_rules =\n\tmin_distance=12\n";
        QCOMPARE(IniEdit::withValues(ini, {{"rubberstamps", {{"min_distance", "1"}}}}),
                 QByteArray("[rubberstamps]\nstamp_rules =\n\tmin_distance=12\nmin_distance = 1\n"));
    }

    void keepsTheStyleOfTheLine()
    {
        QCOMPARE(IniEdit::withValues("[a]\nx=1\nY : 2\nz =\n", {{"a", {{"x", "3"}, {"y", "4"}, {"z", "5"}}}}),
                 QByteArray("[a]\nx=3\nY : 4\nz = 5\n"));
        QCOMPARE(IniEdit::withValues("[a]\r\nx = 1\r\n", {{"a", {{"x", "3"}}}}), QByteArray("[a]\r\nx = 3\r\n"));
        // no newline at the end of the file
        QCOMPARE(IniEdit::withValues("[a]\nx = 1", {{"a", {{"x", "3"}}}}), QByteArray("[a]\nx = 3"));
    }

    void ignoresCommentedKeys()
    {
        QCOMPARE(IniEdit::withValues("[a]\n# x = 1\n;x = 1\nx = 1\n", {{"a", {{"x", "2"}}}}),
                 QByteArray("[a]\n# x = 1\n;x = 1\nx = 2\n"));
    }

    void addsMissingKeysAndSections()
    {
        QCOMPARE(IniEdit::withValues("[a]\nx = 1\n\n[b]\ny = 1\n", {{"a", {{"new", "2"}}}, {"c", {{"z", "3"}}}}),
                 QByteArray("[a]\nx = 1\nnew = 2\n\n[b]\ny = 1\n\n[c]\nz = 3\n"));
        QCOMPARE(IniEdit::withValues("", {{"a", {{"x", "1"}}}}), QByteArray("[a]\nx = 1\n"));
        QCOMPARE(IniEdit::withValues("[a]\n", {{"a", {{"x", "1"}}}}), QByteArray("[a]\nx = 1\n"));
    }

    void replacesAValueOfSeveralLines()
    {
        QCOMPARE(IniEdit::withValues("[a]\nx =\n\tone\n\ttwo\ny = 1\n", {{"a", {{"x", "3"}}}}),
                 QByteArray("[a]\nx = 3\ny = 1\n"));
    }
};

QTEST_GUILESS_MAIN(IniEditTest)

#include "iniedit_test.moc"
