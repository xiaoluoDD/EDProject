#include "agtslottabledelegate.h"
#include <QPainter>
#include <QStyleOptionViewItem>
#include <QStyle>
#include <QPalette>
#include <QColor>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHash>
#include <QVector>
#include <QtGlobal>
#include <QDateTime>

namespace {

constexpr int kAgtDateTimeColumn = 3;
constexpr qint64 kThreeMinutesSecs = 3 * 60;

/** 从滑槽号得到分组前缀：1001~1099 -> 10，1101~1199 -> 11，其它为 slot/100 */
int slotPrefixFromRow(const QTableWidget *tw, int row)
{
    if (!tw || row < 0 || row >= tw->rowCount()) {
        return -1;
    }
    QTableWidgetItem *it = tw->item(row, 0);
    if (!it) {
        return -1;
    }
    bool ok = false;
    const int slot = it->text().toInt(&ok);
    if (!ok || slot <= 0) {
        return -1;
    }
    return slot / 100;
}

/** 解析第 kAgtDateTimeColumn 列，与 MainWindow::addAgtSlotRecordToTable 中 toString 格式一致 */
static QDateTime dateTimeFromRow(const QTableWidget *tw, int row)
{
    if (!tw || row < 0 || row >= tw->rowCount()) {
        return QDateTime();
    }
    const QTableWidgetItem *it = tw->item(row, kAgtDateTimeColumn);
    if (!it) {
        return QDateTime();
    }
    const QString s = it->text().trimmed();
    if (s.isEmpty()) {
        return QDateTime();
    }
    QDateTime dt = QDateTime::fromString(s, QStringLiteral("yyyy-MM-dd hh:mm:ss"));
    if (!dt.isValid()) {
        dt = QDateTime::fromString(s, Qt::ISODate);
    }
    return dt;
}

/** 表格自上而下：row 较新、rowBelow 较旧；若两者时间差绝对值超过 3 分钟返回 true（解析失败则不据此切分） */
static bool exceedsThreeMinuteGapSamePrefix10Or11(const QTableWidget *tw, int rowNewer, int rowBelowOlder)
{
    const int pa = slotPrefixFromRow(tw, rowNewer);
    const int pb = slotPrefixFromRow(tw, rowBelowOlder);
    if (pa != pb || (pa != 10 && pa != 11)) {
        return false;
    }
    const QDateTime tNew = dateTimeFromRow(tw, rowNewer);
    const QDateTime tOld = dateTimeFromRow(tw, rowBelowOlder);
    if (!tNew.isValid() || !tOld.isValid()) {
        return false;
    }
    const qint64 secs = qAbs(tNew.secsTo(tOld));
    return secs > kThreeMinutesSecs;
}

/** 滑槽号+日期时间指纹；分组依赖第0列与第3列，变化时需重算 */
static QString tableSlotColumnFingerprint(const QTableWidget *tw)
{
    QString fp;
    const int n = tw->rowCount();
    fp.reserve(qMax(0, n) * 24 + 8);
    fp += QString::number(n);
    fp += QLatin1Char('#');
    for (int r = 0; r < n; ++r) {
        fp += QLatin1Char('|');
        if (const QTableWidgetItem *it0 = tw->item(r, 0)) {
            fp += it0->text();
        }
        fp += QLatin1Char(';');
        if (const QTableWidgetItem *it3 = tw->item(r, kAgtDateTimeColumn)) {
            fp += it3->text();
        }
    }
    return fp;
}

struct ParityCache {
    QVector<int> parity;
    QString fingerprint;
};

static QHash<quintptr, ParityCache> g_parityByTable;

void recomputeParity(const QTableWidget *tw, ParityCache &cache)
{
    const int n = tw->rowCount();
    cache.parity.resize(n);
    if (n == 0) {
        return;
    }

    /*
     * 从表格底部向上切色带：前缀变化换带；同前缀连续满 3 行换带；
     * 若相邻两行（较新行 r 与下方较旧行 r+1）前缀同为 10 或同为 11，且日期时间相差超过 3 分钟，也换带。
     * 新纪录 insertRow(0) 时用底部锚定，避免整表下移时原「三个一组」被拆开。
     */
    int groupIndex = 0;
    int rowsInStripe = 0;
    int prevPrefix = -999999;

    for (int r = n - 1; r >= 0; --r) {
        const int p = slotPrefixFromRow(tw, r);
        if (r == n - 1) {
            rowsInStripe = 1;
            cache.parity[r] = groupIndex % 2;
            prevPrefix = p;
            continue;
        }
        if (p != prevPrefix) {
            ++groupIndex;
            rowsInStripe = 1;
        } else if (exceedsThreeMinuteGapSamePrefix10Or11(tw, r, r + 1)) {
            ++groupIndex;
            rowsInStripe = 1;
        } else {
            ++rowsInStripe;
            if (rowsInStripe > 3) {
                ++groupIndex;
                rowsInStripe = 1;
            }
        }
        cache.parity[r] = groupIndex % 2;
        prevPrefix = p;
    }
}

/** 当前行使用灰色背景时为 true */
bool useAlternateColorForRow(const QTableWidget *tw, int row)
{
    if (!tw || row < 0) {
        return false;
    }
    const quintptr key = reinterpret_cast<quintptr>(tw);
    ParityCache &cache = g_parityByTable[key];
    const QString fp = tableSlotColumnFingerprint(tw);
    if (cache.fingerprint != fp) {
        recomputeParity(tw, cache);
        cache.fingerprint = fp;
    }
    if (row >= cache.parity.size()) {
        return false;
    }
    return cache.parity[row] == 1;
}

} // namespace

AgtSlotTableDelegate::AgtSlotTableDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void AgtSlotTableDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                                  const QModelIndex &index) const
{
    QStyleOptionViewItem opt = option;

    const int row = index.row();
    QTableWidget *table = nullptr;
    // Qt6.7+: qobject_cast 从 const QObject* 不能得到非 const 指针，需 const_cast
    if (const QWidget *cw = option.widget) {
        QWidget *w = const_cast<QWidget *>(cw);
        table = qobject_cast<QTableWidget *>(w);
        if (!table && w->parentWidget()) {
            table = qobject_cast<QTableWidget *>(w->parentWidget());
        }
    }

    bool useAlternateColor = false;
    if (table) {
        useAlternateColor = useAlternateColorForRow(table, row);
    } else {
        const int groupIndex = row / 3;
        useAlternateColor = (groupIndex % 2 == 1);
    }

    QColor bgColor;
    if (opt.state & QStyle::State_Selected) {
        bgColor = opt.palette.color(QPalette::Highlight);
    } else if (useAlternateColor) {
        bgColor = QColor(240, 240, 240);
    } else {
        bgColor = Qt::white;
    }

    painter->fillRect(option.rect, bgColor);

    opt.backgroundBrush = QBrush(bgColor);
    QStyledItemDelegate::paint(painter, opt, index);
}
