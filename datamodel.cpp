#include "datamodel.h"
#include "logger.h"

DataModel::DataModel(QObject *parent)
    : QObject(parent), m_recordCount(0)
{
}

void DataModel::addRecord(const TrayRecord &record)
{
    qCInfo(logData) << QString("添加新记录 - 车型:%1, 生产线:%2, 位置:%3, 托盘类型:%4")
                    .arg(record.modelType).arg(record.lineName).arg(record.position).arg(record.trayType);
    
    m_records.append(record);
    m_recordCount++;
    
    emit recordAdded(record);
    emit recordCountChanged(m_recordCount);
    
    qCDebug(logData) << QString("记录添加完成，当前记录总数:%1").arg(m_recordCount);
}

QList<DataModel::TrayRecord> DataModel::getAllRecords() const
{
    return m_records;
}

void DataModel::clearRecords()
{
    qCInfo(logData) << QString("清空所有记录，当前记录数:%1").arg(m_recordCount);
    
    m_records.clear();
    m_recordCount = 0;
    
    emit recordsCleared();
    emit recordCountChanged(m_recordCount);
    
    qCInfo(logData) << "所有记录已清空";
}

int DataModel::getRecordCount() const
{
    return m_recordCount;
}

QList<DataModel::TrayRecord> DataModel::getFilteredRecords(const QString &lineName,
                                                          const QString &position,
                                                          const QString &trayType) const
{
    QList<TrayRecord> filteredRecords;
    
    for (const auto &record : m_records) {
        bool match = true;
        
        if (!lineName.isEmpty() && record.lineName != lineName) {
            match = false;
        }
        if (!position.isEmpty() && record.position != position) {
            match = false;
        }
        if (!trayType.isEmpty() && record.trayType != trayType) {
            match = false;
        }
        
        if (match) {
            filteredRecords.append(record);
        }
    }
    
    return filteredRecords;
}
