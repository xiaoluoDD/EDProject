#ifndef MULTIHEADER_H
#define MULTIHEADER_H

#include <QHeaderView>
#include <QPainter>

class MultiHeaderView : public QHeaderView
{
    Q_OBJECT

public:
    explicit MultiHeaderView(Qt::Orientation orientation, QWidget *parent = nullptr);
    
    // 设置父级表头信息：列索引、跨列数、文本
    void setParentHeader(int column, int span, const QString &text);
    
    // 清除所有父级表头
    void clearParentHeaders();

protected:
    void paintEvent(QPaintEvent *e) override;
    void paintSection(QPainter *painter, const QRect &rect, int logicalIndex) const override;
    QSize sectionSizeFromContents(int logicalIndex) const override;

private:
    struct ParentHeader {
        int column;
        int span;
        QString text;
    };
    
    QList<ParentHeader> m_parentHeaders;
    int m_parentHeaderHeight;
};

#endif // MULTIHEADER_H

