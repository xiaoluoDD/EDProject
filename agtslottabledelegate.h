#ifndef AGTSLOTTABLEDELEGATE_H
#define AGTSLOTTABLEDELEGATE_H

#include <QStyledItemDelegate>

/**
 * @brief AGT滑槽记录表格的自定义委托，按「滑槽号百位前缀(10xx/11xx) + 每最多3条」划分背景色带
 * 前缀变化时强制新色带，避免 PLC 漏发导致整表错位；同前缀内仍每3行交替
 */
class AgtSlotTableDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit AgtSlotTableDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
              const QModelIndex &index) const override;
};

#endif // AGTSLOTTABLEDELEGATE_H
