# ED2和ED3可视化界面系统逻辑详细解析

## 目录
1. [可视化界面布局结构](#1-可视化界面布局结构)
2. [位置移动逻辑](#2-位置移动逻辑)
3. [表格记录逻辑](#3-表格记录逻辑)
4. [TCP指令通讯协议](#4-tcp指令通讯协议)
5. [数据流程总览](#5-数据流程总览)

---

## 1. 可视化界面布局结构

### 1.1 UI布局设计

**四宫格布局：**
```
┌─────────────────────┬─────────────────────┐
│  ED2产线可视化       │  ED2数据记录         │
│  (左上角)            │  (右上角)            │
├─────────────────────┼─────────────────────┤
│  ED3产线可视化       │  ED3数据记录         │
│  (左下角)            │  (右下角)            │
└─────────────────────┴─────────────────────┘
```

### 1.2 ED2/ED3生产线可视化布局（U型布局）

**物理布局：**
```
上排（Top Row）：
[出口标签] [位置0] [位置1] [位置2] ... [位置14] [空白]
  红色      灰色    灰色    灰色         灰色

下排（Bottom Row）：
[入口标签] [位置29] [位置28] [位置27] ... [位置15] [空白]
  青色      灰色     灰色     灰色          灰色
```

**位置编号映射：**
- **上排（从左到右）**：出口标签 + 位置0-14（共15个位置）
- **下排（从左到右）**：入口标签 + 位置29-15（倒序，共15个位置）

**关键点：**
- 入口位置：**位置29**（下排最左边，入口标签右侧）
- 出口位置：**位置0**（上排最左边，出口标签右侧）
- 总共30个位置：0-29
- 数据流动方向：入口(29) → 28 → 27 → ... → 15 → 14 → 13 → ... → 1 → 出口(0)

### 1.3 数据结构

**位置数据结构（PositionData）：**
```cpp
struct PositionData {
    QString modelType;    // 车型名称（如"峰兰达"）
    int quantity;         // 数量
    QString color;        // 颜色（用于显示背景色）
    bool isEmpty;         // 是否为空
    int position;         // 位置编号（0-29）
};
```

**存储方式：**
- 使用数组 `m_positionData[30]` 存储30个位置的数据
- 使用数组 `m_positionLabels[30]` 存储30个位置的UI标签

---

## 2. 位置移动逻辑

### 2.1 数据进入流程（addDataAtEntry）

**触发条件：**
- TCP接收到入口操作（状态1=0x01 或 状态2=0x01）
- 车型代码已绑定

**执行步骤：**

1. **检查是否满员**
   ```cpp
   bool allFull = true;
   for (int i = 0; i < 30; ++i) {
       if (m_positionData[i].isEmpty) {
           allFull = false;
           break;
       }
   }
   ```
   - 如果所有30个位置都满了，先移除出口位置(0)的数据

2. **移动现有数据（moveDataForward）**
   ```cpp
   // 从位置0开始，将位置i+1的数据移动到位置i
   for (int i = 0; i < 29; ++i) {
       m_positionData[i] = m_positionData[i + 1];
       // 更新UI显示
   }
   ```
   - 效果：所有数据向出口方向移动一格
   - 位置29被清空，为新数据做准备

3. **在入口位置添加新数据**
   ```cpp
   m_positionData[29] = PositionData(modelType, quantity, color);
   updateLabelDisplay(m_positionLabels[29], modelType, quantity, color);
   ```
   - 在位置29（入口位置）添加新数据
   - 更新UI标签显示（显示车型名称，使用绑定的颜色）

**数据流动示例：**
```
初始状态：
位置: [0] [1] [2] ... [28] [29]
数据: [A] [B] [C] ... [Y]  [空]

执行moveDataForward后：
位置: [0] [1] [2] ... [28] [29]
数据: [B] [C] [D] ... [空] [空]

添加新数据Z到位置29：
位置: [0] [1] [2] ... [28] [29]
数据: [B] [C] [D] ... [空] [Z]
```

### 2.2 数据退出流程（removeDataAtExit）

**触发条件：**
- TCP接收到出口操作（状态2=0x01，空托送出）
- 或入口操作时所有位置已满

**执行步骤：**

1. **检查出口位置是否有数据**
   ```cpp
   if (!m_positionData[0].isEmpty) {
       // 位置0有数据，可以移除
   }
   ```

2. **保存要发出的数据**
   ```cpp
   QString modelType = m_positionData[0].modelType;
   QString quantity = QString::number(m_positionData[0].quantity);
   ```

3. **清空出口位置**
   ```cpp
   m_positionData[0] = PositionData(); // 清空
   m_positionLabels[0]->setText("");   // 清空UI
   ```

4. **发出数据退出信号**
   ```cpp
   emit dataExited(modelType, quantity);
   ```
   - 信号会触发 `onED2DataExited` 或 `onED3DataExited`
   - 创建"物品取出"记录并添加到数据模型

**数据流动示例：**
```
移除前：
位置: [0] [1] [2] ... [28] [29]
数据: [A] [B] [C] ... [Y]  [Z]

移除位置0的数据A后：
位置: [0] [1] [2] ... [28] [29]
数据: [空] [B] [C] ... [Y] [Z]
```

### 2.3 完整数据流动路径

**U型流动路径：**
```
入口(29) → 28 → 27 → 26 → ... → 16 → 15
                                    ↓
出口(0)  ← 1  ← 2  ← 3  ← ... ← 13 ← 14
```

**详细路径：**
```
位置29（入口，下排最左）
  ↓
位置28（下排）
  ↓
位置27（下排）
  ↓
...
  ↓
位置15（下排最右）
  ↓
位置14（上排最右）
  ↓
位置13（上排）
  ↓
...
  ↓
位置1（上排）
  ↓
位置0（出口，上排最左）
```

---

## 3. 表格记录逻辑

### 3.1 数据模型结构

**TrayRecord结构：**
```cpp
struct TrayRecord {
    QDateTime recordTime;    // 记录时间
    QString lineName;         // 生产线名称 ("ED2生产线" / "ED3生产线")
    QString position;         // 位置 ("入口" / "出口")
    QString trayType;         // 托盘类型 ("满托盘" / "空托盘")
    QString modelType;        // 车型名称
    QString operation;        // 操作类型 ("满托送入" / "满托送出" / "空托送入" / "空托送出")
};
```

### 3.2 记录创建流程

**入口操作记录：**
```cpp
// 当TCP接收到入口操作时
DataModel::TrayRecord record;
record.recordTime = QDateTime::currentDateTime();
record.lineName = "ED2生产线";  // 或 "ED3生产线"
record.position = "入口";
record.trayType = "满托盘";      // 或 "空托盘"
record.modelType = modelInfo.name;  // 从ModelManager获取
record.operation = "满托送入";    // 或 "空托送入"

// 添加到数据模型
m_dataModel->addRecord(record);  // ED2
m_dataModelED3->addRecord(record); // ED3
```

**出口操作记录：**
```cpp
// 当数据从出口移除时
void MainWindow::onED2DataExited(const QString &modelType, const QString &quantity)
{
    DataModel::TrayRecord exitRecord;
    exitRecord.recordTime = QDateTime::currentDateTime();
    exitRecord.lineName = "ED2生产线";
    exitRecord.position = "出口";
    exitRecord.trayType = "满托盘";
    exitRecord.modelType = modelType;
    exitRecord.operation = "物品取出";
    
    m_dataModel->addRecord(exitRecord);
}
```

### 3.3 表格显示逻辑

**表格列结构：**
```
列0: 记录时间 (150px)
列1: 车型代码 (80px)
列2: 车型名称 (100px)
列3: 数量 (60px)
列4: 状态 (80px)
```

**状态映射：**
```cpp
if (record.operation.contains("送入") || record.operation.contains("投入")) {
    status = "进入";
} else if (record.operation.contains("送出") || record.operation.contains("取出")) {
    status = "取出";
} else {
    status = record.operation;
}
```

**表格更新流程：**
```
1. DataModel::addRecord(record)
   ↓
2. 发出信号: recordAdded(record)
   ↓
3. MainWindow::onRecordAdded(record) 或 onED3RecordAdded(record)
   ↓
4. addTableRow(record) 或 addED3TableRow(record)
   ↓
5. 在表格中插入新行，填充数据
   ↓
6. 保存到数据库（如果不是加载数据）
```

### 3.4 数据库存储

**独立的数据表：**
- `ed2_tray_records` - ED2的数据记录表
- `ed3_tray_records` - ED3的数据记录表

**保存逻辑：**
```cpp
void MainWindow::saveTrayRecordToDatabase(const DataModel::TrayRecord &record)
{
    // 根据lineName确定保存到哪个表
    QString lineName = "ED2";
    if (record.lineName.contains("ED3", Qt::CaseInsensitive)) {
        lineName = "ED3";
    }
    
    // 保存到对应的表
    m_database->saveTrayRecord(dbRecord, lineName);
}
```

**加载逻辑：**
```cpp
// 启动时分别从两个表加载
QList<TrayRecord> ed2Records = m_database->loadTrayRecords("ED2");
QList<TrayRecord> ed3Records = m_database->loadTrayRecords("ED3");

// 分别添加到对应的数据模型
for (const TrayRecord &record : ed2Records) {
    m_dataModel->addRecord(trayRecord);
}
for (const TrayRecord &record : ed3Records) {
    m_dataModelED3->addRecord(trayRecord);
}
```

---

## 4. TCP指令通讯协议

### 4.1 数据包格式

**总长度：70字节**

```
字节位置    内容                    说明
─────────────────────────────────────────────
0-3        60 00 42 00            固定头部（协议标识）
4          状态1                   满托盘状态（第5字节）
5          状态2                   空托盘状态（第6字节）
6-7        车型代码1 (滑槽1)       高低位颠倒组合
8-9        车型代码2 (滑槽2)       高低位颠倒组合
10-37      (其他数据，未使用)
38-39      值3                     空托盘相关（第39-40字节）
40-41      值4                     空托盘相关（第41-42字节）
42-69      (其他数据，未使用)
```

### 4.2 状态码定义

**状态1（第5字节）- 满托盘相关：**
- `0x00`：无操作
- `0x01`：满托送入（入口操作）
- `0x04`：满托送出（出口操作）

**状态2（第6字节）- 空托盘相关：**
- `0x00`：无操作
- `0x01`：空托送入（入口操作）
- `0x04`：空托送出（出口操作）

**特殊处理：**
- 如果状态2 = `0x01`（空托送出），优先处理出口操作，不处理入口操作

### 4.3 车型代码解析

**满托盘车型代码（第7-8字节）：**
```cpp
unsigned char byte7 = data.at(6);   // 第7字节（低字节）
unsigned char byte8 = data.at(7);   // 第8字节（高字节）
unsigned int value1 = (byte8 << 8) | byte7;  // 高低位颠倒组合
// value1 就是车型代码（十进制）
```

**空托盘车型代码（第39-40字节）：**
```cpp
unsigned char byte39 = data.at(38);  // 第39字节（低字节）
unsigned char byte40 = data.at(39); // 第40字节（高字节）
unsigned int value3 = (byte40 << 8) | byte39;  // 高低位颠倒组合
// value3 就是车型代码（十进制）
```

**示例：**
```
如果第7-8字节是: 01 00
解析: value1 = (0x00 << 8) | 0x01 = 1（十进制）
车型代码 = 1
```

### 4.4 数据解析流程

**TcpClient::processHexData() 流程：**

```
1. 验证数据长度（必须是70字节）
   ↓
2. 验证头部（前4字节必须是 60 00 42 00）
   ↓
3. 解析状态1（第5字节）
   - 如果状态1 != 0x00，解析第7-8字节（车型代码1）
   ↓
4. 解析状态2（第6字节）
   - 如果状态2 != 0x00，解析第39-40字节（车型代码3）
   ↓
5. 防重复处理检查（5秒内相同状态不重复处理）
   ↓
6. 发出信号: dataParsed(status1, value1, value2, status2, value3, value4, timestamp)
   ↓
7. 发送应答: E0 00
```

### 4.5 数据处理流程

**MainWindow::onTcpDataParsed() 流程：**

```
1. 优先检查出口操作（status2 == 0x01）
   - 如果是，从ED2和ED3可视化界面移除出口数据
   - 返回，不处理入口操作
   ↓
2. 处理状态1（满托盘相关）
   - 检查车型代码是否绑定
   - 如果已绑定：
     a. 创建ED2和ED3的记录
     b. 添加到各自的数据模型
     c. 如果是入口操作，更新可视化界面
   - 如果未绑定，弹出警告
   ↓
3. 处理状态2（空托盘相关）
   - 同状态1的处理流程
   ↓
4. 更新状态栏
```

### 4.6 TCP指令示例

**示例1：满托盘送入（入口操作）**
```hex
60 00 42 00 01 00 01 00 02 00 [其余62字节填充00]
```

解析：
- 头部：`60 00 42 00` ✓
- 状态1：`01` = 满托送入
- 状态2：`00` = 无操作
- 车型代码1：`01 00` → `0x0001` = 1（十进制）
- 车型代码2：`02 00` → `0x0002` = 2（十进制）

效果：
- ED2和ED3同时添加记录：车型代码1的满托盘送入
- 同时更新ED2和ED3的可视化界面（在入口位置29添加数据）

**示例2：空托盘送入（入口操作）**
```hex
60 00 42 00 00 01 00 00 00 00 [其余60字节填充00，第39-40字节为 05 00]
```

解析：
- 头部：`60 00 42 00` ✓
- 状态1：`00` = 无操作
- 状态2：`01` = 空托送入
- 值3（第39-40字节）：`05 00` → `0x0005` = 5（十进制）

效果：
- ED2和ED3同时添加记录：车型代码5的空托盘送入
- 同时更新ED2和ED3的可视化界面

**示例3：空托盘送出（出口操作）**
```hex
60 00 42 00 00 01 00 00 00 00 [其余60字节填充00]
```

解析：
- 状态2：`01` = 空托送出（特殊处理）

效果：
- 从ED2和ED3可视化界面的出口位置(0)移除数据
- 创建"物品取出"记录

**应答格式：**
```
服务器收到数据后，立即返回: E0 00
```

---

## 5. 数据流程总览

### 5.1 完整数据流程图

```
┌─────────────────────────────────────────────────────────────┐
│                    TCP数据接收                                │
│              (70字节数据包，固定头部 60 00 42 00)              │
└───────────────────────┬─────────────────────────────────────┘
                        ↓
        ┌───────────────────────────────┐
        │   TcpClient::processHexData() │
        │   - 验证数据格式              │
        │   - 解析状态码和车型代码      │
        │   - 防重复处理（5秒）         │
        └───────────────┬───────────────┘
                        ↓
        ┌───────────────────────────────┐
        │   发出信号: dataParsed()       │
        └───────────────┬───────────────┘
                        ↓
        ┌───────────────────────────────┐
        │ MainWindow::onTcpDataParsed()│
        └───────────────┬───────────────┘
                        ↓
        ┌───────────────┴───────────────┐
        │                               │
        ↓                               ↓
┌───────────────┐              ┌───────────────┐
│  入口操作     │              │  出口操作     │
│ (status=0x01) │              │ (status2=0x01)│
└───────┬───────┘              └───────┬───────┘
        │                               │
        ↓                               ↓
┌───────────────────────┐     ┌───────────────────────┐
│ 1. 检查车型代码绑定   │     │ 1. 从可视化界面移除   │
│ 2. 创建ED2和ED3记录   │     │    出口位置(0)的数据  │
│ 3. 添加到数据模型     │     │ 2. 发出dataExited信号 │
│ 4. 更新可视化界面     │     │ 3. 创建"物品取出"记录 │
│    (位置29添加数据)   │     │ 4. 添加到数据模型     │
│ 5. 保存位置数据到DB   │     │ 5. 保存位置数据到DB   │
└───────────────────────┘     └───────────────────────┘
        │                               │
        └───────────────┬───────────────┘
                        ↓
        ┌───────────────────────────────┐
        │   数据模型发出信号              │
        │   recordAdded(record)          │
        └───────────────┬───────────────┘
                        ↓
        ┌───────────────────────────────┐
        │   MainWindow::onRecordAdded()  │
        │   或 onED3RecordAdded()        │
        └───────────────┬───────────────┘
                        ↓
        ┌───────────────────────────────┐
        │   addTableRow()               │
        │   或 addED3TableRow()         │
        │   - 在表格中插入新行           │
        │   - 填充数据                  │
        └───────────────┬───────────────┘
                        ↓
        ┌───────────────────────────────┐
        │   保存到数据库                 │
        │   saveTrayRecordToDatabase()   │
        │   - ED2 → ed2_tray_records     │
        │   - ED3 → ed3_tray_records     │
        └───────────────────────────────┘
```

### 5.2 ED2和ED3独立运行机制

**关键点：**
1. **独立的数据模型**
   - `m_dataModel` - ED2的数据模型
   - `m_dataModelED3` - ED3的数据模型

2. **独立的可视化界面**
   - `ed2LineWidget` - ED2的可视化界面
   - `ed3LineWidget` - ED3的可视化界面

3. **独立的表格显示**
   - `tableWidget_data` - ED2的数据表格
   - `tableWidget_ed3_data` - ED3的数据表格

4. **独立的数据库表**
   - `ed2_tray_records` - ED2的数据记录表
   - `ed3_tray_records` - ED3的数据记录表
   - `ed2_position_data` - ED2的位置数据表（30个位置）
   - `ed3_position_data` - ED3的位置数据表（30个位置）

5. **同步的TCP数据处理**
   - 同一个TCP数据包同时更新ED2和ED3
   - 相同的处理逻辑，但数据存储独立

### 5.3 数据持久化

**启动时加载：**
```
1. 加载车型信息（共用 model_infos 表）
   ↓
2. 加载ED2数据记录（从 ed2_tray_records）
   ↓
3. 加载ED3数据记录（从 ed3_tray_records）
   ↓
4. 加载ED2位置数据（从 ed2_position_data）
   ↓
5. 加载ED3位置数据（从 ed3_position_data）
   ↓
6. 恢复可视化界面显示
```

**运行时保存：**
```
1. 数据记录保存（实时）
   - 每次添加记录时保存到对应表
   
2. 位置数据保存（实时）
   - 每次入口操作后保存位置数据
   - 每次出口操作后保存位置数据
```

---

## 6. 关键代码位置

### 6.1 可视化界面相关
- **布局设置**: `ed2linewidget.cpp::setupUI()`
- **数据进入**: `ed2linewidget.cpp::addDataAtEntry()`
- **数据退出**: `ed2linewidget.cpp::removeDataAtExit()`
- **数据移动**: `ed2linewidget.cpp::moveDataForward()`

### 6.2 TCP通讯相关
- **数据接收**: `tcpclient.cpp::onDataReceived()`
- **数据解析**: `tcpclient.cpp::processHexData()`
- **数据处理**: `mainwindow.cpp::onTcpDataParsed()`

### 6.3 数据模型相关
- **记录添加**: `datamodel.cpp::addRecord()`
- **表格更新**: `mainwindow.cpp::addTableRow()` / `addED3TableRow()`
- **数据库保存**: `mainwindow.cpp::saveTrayRecordToDatabase()`

### 6.4 数据库相关
- **保存记录**: `database.cpp::saveTrayRecord()`
- **加载记录**: `database.cpp::loadTrayRecords()`
- **保存位置**: `database.cpp::savePositionData()`
- **加载位置**: `database.cpp::loadPositionData()`

---

## 7. 总结

### 7.1 核心特点

1. **U型布局**：30个位置，入口在位置29，出口在位置0
2. **独立运行**：ED2和ED3完全独立，数据互不干扰
3. **同步处理**：TCP数据同时更新ED2和ED3
4. **实时保存**：所有操作实时保存到数据库
5. **数据持久化**：启动时自动恢复所有数据

### 7.2 数据流向

```
TCP数据 → 解析 → 同时处理ED2和ED3
                ↓
        ┌───────┴───────┐
        ↓               ↓
    ED2数据模型      ED3数据模型
        ↓               ↓
    ED2可视化        ED3可视化
        ↓               ↓
    ED2表格          ED3表格
        ↓               ↓
    ED2数据库表      ED3数据库表
```

---

**文档版本**: 1.0  
**最后更新**: 2025-01-XX  
**作者**: AI Assistant

