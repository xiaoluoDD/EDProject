#ifndef MODELMANAGER_H
#define MODELMANAGER_H

#include <QObject>
#include <QString>
#include <QList>
#include <QMap>

class ModelManager : public QObject
{
    Q_OBJECT

public:
    explicit ModelManager(QObject *parent = nullptr);

    // 车型信息结构
    struct ModelInfo {
        QString assemblyNumber;  // 装配编号
        QString code;        // 车型代码
        QString name;        // 车型名称
        int quantity;        // 数量
        QString color;       // 颜色（十六进制格式，如#FF0000）
        
        ModelInfo() : quantity(0), color("#D0FFD0") {} // 默认颜色：浅绿色
        ModelInfo(const QString &c, const QString &n, int q, const QString &col = "#D0FFD0",
                  const QString &assemblyNum = QString())
            : assemblyNumber(assemblyNum), code(c), name(n), quantity(q), color(col) {}
    };

    // 添加车型
    bool addModel(const QString &code, const QString &name, int quantity, const QString &color = "#90EE90",
                  const QString &assemblyNumber = QString());
    
    // 移除车型
    bool removeModel(const QString &code);
    
    // 更新车型数量
    bool updateModelQuantity(const QString &code, int quantity);
    
    // 更新车型信息（名称和数量）
    bool updateModel(const QString &code, const ModelInfo &updatedModel);
    
    // 获取车型信息
    ModelInfo getModelInfo(const QString &code) const;
    
    // 获取所有车型
    QList<ModelInfo> getAllModels() const;
    
    // 获取车型代码列表（用于下拉框）
    QStringList getModelCodes() const;
    
    // 获取车型显示文本（代码+名称）
    QString getModelDisplayText(const QString &code) const;
    
    // 检查车型是否存在
    bool hasModel(const QString &code) const;
    
    // 清空所有车型
    void clearAllModels();
    
    // 获取车型总数
    int getModelCount() const;

signals:
    void modelAdded(const ModelInfo &model);
    void modelRemoved(const QString &code);
    void modelUpdated(const ModelInfo &model);
    void modelsCleared();
    void modelCountChanged(int count);

private:
    QMap<QString, ModelInfo> m_models;
    int m_modelCount;
    
    void emitModelCountChanged();
};

#endif // MODELMANAGER_H
