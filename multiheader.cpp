#include "multiheader.h"
#include <QPainter>
#include <QStyleOptionHeader>
#include <QStyle>
#include <QPaintEvent>

MultiHeaderView::MultiHeaderView(Qt::Orientation orientation, QWidget *parent)
    : QHeaderView(orientation, parent)
    , m_parentHeaderHeight(25)
{
    // 设置表头的最小高度为两级表头的高度
    setMinimumHeight(m_parentHeaderHeight * 2);
    // 设置默认高度
    setDefaultSectionSize(m_parentHeaderHeight);
}

void MultiHeaderView::setParentHeader(int column, int span, const QString &text)
{
    // 移除已存在的相同列的父级表头
    for (int i = m_parentHeaders.size() - 1; i >= 0; --i) {
        if (m_parentHeaders[i].column == column) {
            m_parentHeaders.removeAt(i);
        }
    }
    
    ParentHeader header;
    header.column = column;
    header.span = span;
    header.text = text;
    m_parentHeaders.append(header);
    
    update();
}

void MultiHeaderView::clearParentHeaders()
{
    m_parentHeaders.clear();
    setMinimumHeight(m_parentHeaderHeight);
    update();
}

void MultiHeaderView::paintEvent(QPaintEvent *e)
{
    // 先调用基类绘制子级表头（会自动调整位置）
    QHeaderView::paintEvent(e);
    
    // 然后绘制父级表头
    if (!m_parentHeaders.isEmpty()) {
        QPainter painter(viewport());
        painter.setRenderHint(QPainter::Antialiasing);
        
        for (const ParentHeader &parentHeader : m_parentHeaders) {
            int startColumn = parentHeader.column;
            int endColumn = parentHeader.column + parentHeader.span - 1;
            
            // 获取起始和结束列的位置（需要考虑滚动偏移）
            int startX = sectionPosition(startColumn);
            int endX = sectionPosition(endColumn) + sectionSize(endColumn);
            
            // 转换为viewport坐标
            int viewportStartX = startX - offset();
            int viewportEndX = endX - offset();
            
            QRect parentRect(viewportStartX, 0, viewportEndX - viewportStartX, m_parentHeaderHeight);
            
            // 只绘制可见的部分
            if (parentRect.right() >= 0 && parentRect.left() <= viewport()->width()) {
                QStyleOptionHeader option;
                option.initFrom(this);
                option.rect = parentRect;
                option.text = parentHeader.text;
                option.section = startColumn;
                option.state = QStyle::State_Enabled | QStyle::State_Raised;
                option.textAlignment = Qt::AlignCenter;
                
                if (startColumn == endColumn) {
                    option.position = QStyleOptionHeader::OnlyOneSection;
                } else {
                    option.position = QStyleOptionHeader::Beginning;
                }
                
                style()->drawControl(QStyle::CE_Header, &option, &painter, this);
                
                // 绘制边框，包围父级表头和所有包含的子列
                int totalHeight = height(); // 整个表头的高度（包括父级和子级）
                QRect borderRect(viewportStartX, 0, viewportEndX - viewportStartX, totalHeight);
                
                // 设置画笔为实线边框
                QPen pen(Qt::black, 2, Qt::SolidLine);
                painter.setPen(pen);
                painter.setBrush(Qt::NoBrush);
                
                // 绘制矩形边框
                painter.drawRect(borderRect);
            }
        }
    }
}

void MultiHeaderView::paintSection(QPainter *painter, const QRect &rect, int logicalIndex) const
{
    if (!rect.isValid()) {
        return;
    }
    
    // 调整rect，使子级表头绘制在父级表头下方
    QRect subHeaderRect = rect;
    if (!m_parentHeaders.isEmpty()) {
        subHeaderRect.setTop(rect.top() + m_parentHeaderHeight);
        subHeaderRect.setHeight(rect.height() - m_parentHeaderHeight);
    }
    
    // 调用基类方法绘制子级表头
    QHeaderView::paintSection(painter, subHeaderRect, logicalIndex);
}

QSize MultiHeaderView::sectionSizeFromContents(int logicalIndex) const
{
    QSize size = QHeaderView::sectionSizeFromContents(logicalIndex);
    size.setHeight(size.height() + m_parentHeaderHeight);
    return size;
}

