#ifndef DATAMODEL_H
#define DATAMODEL_H

#include <QObject>
#include <QDateTime>
#include <QString>

class DataModel : public QObject
{
    Q_OBJECT

public:
    explicit DataModel(QObject *parent = nullptr);

    // 数据记录结构
    struct TrayRecord {
        QDateTime recordTime;    // 记录时间
        QString lineName;        // 生产线名称 (ED2线/ED3线)
        QString position;        // 位置 (入口/出口)
        QString trayType;        // 托盘类型 (满托盘/空托盘)
        QString modelType;       // 车型
        QString operation;       // 操作类型 (投入/送出)
        
        TrayRecord() = default;
        TrayRecord(const QDateTime &time, const QString &line, const QString &pos,
                  const QString &type, const QString &model, const QString &op)
            : recordTime(time), lineName(line), position(pos), 
              trayType(type), modelType(model), operation(op) {}
    };

    // 添加记录
    void addRecord(const TrayRecord &record);
    
    // 获取所有记录
    QList<TrayRecord> getAllRecords() const;
    
    // 清空记录
    void clearRecords();
    
    // 获取记录数量
    int getRecordCount() const;
    
    // 根据条件筛选记录
    QList<TrayRecord> getFilteredRecords(const QString &lineName = QString(),
                                        const QString &position = QString(),
                                        const QString &trayType = QString()) const;

signals:
    void recordAdded(const TrayRecord &record);
    void recordsCleared();
    void recordCountChanged(int count);

private:
    QList<TrayRecord> m_records;
    int m_recordCount;
};

#endif // DATAMODEL_H
