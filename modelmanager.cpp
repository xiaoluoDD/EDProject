#include "modelmanager.h"
#include "logger.h"

ModelManager::ModelManager(QObject *parent)
    : QObject(parent), m_modelCount(0)
{
}

bool ModelManager::addModel(const QString &code, const QString &name, int quantity, const QString &color,
                            const QString &assemblyNumber)
{
    if (code.isEmpty() || name.isEmpty() || quantity <= 0) {
        qCWarning(logData) << QString("添加车型失败 - 代码:%1, 名称:%2, 数量:%3").arg(code).arg(name).arg(quantity);
        return false;
    }
    
    if (m_models.contains(code)) {
        qCWarning(logData) << QString("车型代码已存在: %1").arg(code);
        return false;
    }
    
    ModelInfo model(code, name, quantity, color, assemblyNumber);
    m_models.insert(code, model);
    m_modelCount++;
    
    qCInfo(logData) << QString("添加车型成功 - 代码:%1, 名称:%2, 数量:%3, 颜色:%4").arg(code).arg(name).arg(quantity).arg(color);
    
    emit modelAdded(model);
    emitModelCountChanged();
    
    return true;
}

bool ModelManager::removeModel(const QString &code)
{
    if (!m_models.contains(code)) {
        qCWarning(logData) << QString("车型代码不存在: %1").arg(code);
        return false;
    }
    
    m_models.remove(code);
    m_modelCount--;
    
    qCInfo(logData) << QString("移除车型成功 - 代码:%1").arg(code);
    
    emit modelRemoved(code);
    emitModelCountChanged();
    
    return true;
}

bool ModelManager::updateModelQuantity(const QString &code, int quantity)
{
    if (!m_models.contains(code)) {
        qCWarning(logData) << QString("车型代码不存在: %1").arg(code);
        return false;
    }
    
    if (quantity <= 0) {
        qCWarning(logData) << QString("数量必须大于0: %1").arg(quantity);
        return false;
    }
    
    ModelInfo &model = m_models[code];
    model.quantity = quantity;
    
    qCInfo(logData) << QString("更新车型数量成功 - 代码:%1, 新数量:%2").arg(code).arg(quantity);
    
    emit modelUpdated(model);
    
    return true;
}

bool ModelManager::updateModel(const QString &code, const ModelInfo &updatedModel)
{
    if (!m_models.contains(code)) {
        qCWarning(logData) << QString("车型代码不存在: %1").arg(code);
        return false;
    }
    
    if (updatedModel.name.isEmpty() || updatedModel.quantity <= 0) {
        qCWarning(logData) << QString("更新车型失败 - 名称或数量无效: 名称:%1, 数量:%2").arg(updatedModel.name).arg(updatedModel.quantity);
        return false;
    }
    
    // 更新车型信息
    ModelInfo &model = m_models[code];
    QString oldName = model.name;
    int oldQuantity = model.quantity;
    
    model.name = updatedModel.name;
    model.quantity = updatedModel.quantity;
    model.color = updatedModel.color;  // 保持颜色，如果提供了新颜色则更新
    model.assemblyNumber = updatedModel.assemblyNumber;
    
    qCInfo(logData) << QString("更新车型成功 - 代码:%1, 名称:%2->%3, 数量:%4->%5")
                    .arg(code).arg(oldName).arg(model.name).arg(oldQuantity).arg(model.quantity);
    
    emit modelUpdated(model);
    
    return true;
}

ModelManager::ModelInfo ModelManager::getModelInfo(const QString &code) const
{
    if (m_models.contains(code)) {
        return m_models.value(code);
    }
    return ModelInfo();
}

QList<ModelManager::ModelInfo> ModelManager::getAllModels() const
{
    return m_models.values();
}

QStringList ModelManager::getModelCodes() const
{
    return m_models.keys();
}

QString ModelManager::getModelDisplayText(const QString &code) const
{
    if (m_models.contains(code)) {
        const ModelInfo &model = m_models.value(code);
        return QString("%1 - %2").arg(model.code).arg(model.name);
    }
    return code;
}

bool ModelManager::hasModel(const QString &code) const
{
    return m_models.contains(code);
}

void ModelManager::clearAllModels()
{
    qCInfo(logData) << QString("清空所有车型，当前数量:%1").arg(m_modelCount);
    
    m_models.clear();
    m_modelCount = 0;
    
    emit modelsCleared();
    emitModelCountChanged();
    
    qCInfo(logData) << "所有车型已清空";
}

int ModelManager::getModelCount() const
{
    return m_modelCount;
}

void ModelManager::emitModelCountChanged()
{
    emit modelCountChanged(m_modelCount);
}
