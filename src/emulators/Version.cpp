#include "Version.h"

#include <QStringList>

namespace Emulators {
namespace {

struct Parts {
    qulonglong epoch = 0;
    QString version;
    QString release;
};

Parts split(QString text)
{
    Parts parts;
    text = text.trimmed();
    const qsizetype colon = text.indexOf(QLatin1Char(':'));
    if (colon > 0) {
        bool number = false;
        const qulonglong epoch = text.left(colon).toULongLong(&number);
        if (number) {
            parts.epoch = epoch;
            text = text.mid(colon + 1);
        }
    }
    if (text.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
        qsizetype skip = 1;
        if (skip < text.size() && text.at(skip) == QLatin1Char('.'))
            ++skip;
        if (skip < text.size() && text.at(skip).isDigit())
            text = text.mid(skip);
    }
    parts.version = text;
    return parts;
}

// Runs of digits and runs of letters; everything else separates.
QStringList tokens(const QString& text)
{
    QStringList result;
    QString current;
    for (const QChar c : text) {
        if (!c.isLetterOrNumber()) {
            if (!current.isEmpty())
                result.append(current);
            current.clear();
        } else if (!current.isEmpty() && current.back().isDigit() != c.isDigit()) {
            result.append(current);
            current = c;
        } else {
            current += c;
        }
    }
    if (!current.isEmpty())
        result.append(current);
    return result;
}

int compareNumbers(QString a, QString b)
{
    while (a.size() > 1 && a.startsWith(QLatin1Char('0')))
        a.remove(0, 1);
    while (b.size() > 1 && b.startsWith(QLatin1Char('0')))
        b.remove(0, 1);
    if (a.size() != b.size())
        return a.size() < b.size() ? -1 : 1;
    return a.compare(b);
}

int compareTokens(const QStringList& a, const QStringList& b)
{
    for (qsizetype i = 0; i < qMax(a.size(), b.size()); ++i) {
        // 1.0 against 1.0.1 is older; 1.0 against 1.0rc1 is newer.
        if (i >= a.size())
            return b.at(i).front().isDigit() ? (compareNumbers(b.at(i), QStringLiteral("0")) ? -1 : 0) : 1;
        if (i >= b.size())
            return a.at(i).front().isDigit() ? (compareNumbers(a.at(i), QStringLiteral("0")) ? 1 : 0) : -1;
        const bool aNumber = a.at(i).front().isDigit(), bNumber = b.at(i).front().isDigit();
        if (aNumber != bNumber)
            return aNumber ? 1 : -1;
        const int order = aNumber ? compareNumbers(a.at(i), b.at(i))
                                  : a.at(i).compare(b.at(i), Qt::CaseInsensitive);
        if (order != 0)
            return order;
    }
    return 0;
}

} // namespace

int compareVersions(const QString& a, const QString& b)
{
    Parts left = split(a), right = split(b);
    // As in pacman, no epoch means zero.
    if (left.epoch != right.epoch)
        return left.epoch < right.epoch ? -1 : 1;

    // "-1" is a package release only at the end and only as digits;
    // RPCS3's 0.0.44-20787 is matched the same way on both sides.
    const auto takeRelease = [](Parts& parts) {
        const qsizetype dash = parts.version.lastIndexOf(QLatin1Char('-'));
        if (dash <= 0)
            return;
        bool number = false;
        parts.version.mid(dash + 1).toDouble(&number);
        if (number) {
            parts.release = parts.version.mid(dash + 1);
            parts.version.truncate(dash);
        }
    };
    takeRelease(left);
    takeRelease(right);

    const int order = compareTokens(tokens(left.version), tokens(right.version));
    if (order != 0 || left.release.isEmpty() || right.release.isEmpty())
        return order;
    return compareTokens(tokens(left.release), tokens(right.release));
}

} // namespace Emulators
