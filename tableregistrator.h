#ifndef TABLEREGISTRATOR_H
#define TABLEREGISTRATOR_H

#include <QString>
#include <QVector>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

enum MessageType {
    MsgPing = 0,
    MsgOk = 1,
    MsgUpload = 2,
    MsgExport = 3,
    MsgCsvData = 4
};

enum class FieldType {
    Int64,
    String,
    Double,
    Bool
};

struct FieldInfo {
    QString name;
    FieldType type;
};

class TableRegistrator {
    QString m_tableName;
    QVector<FieldInfo> m_fields;

public:
    void init(const QString& tableName) {
        m_tableName = tableName;
        m_fields.clear();
    }

    void addField(const QString& columnName, FieldType type) {
        m_fields.append({columnName, type});
    }

    bool createIfNotExists() {
        if (m_tableName.isEmpty() || m_fields.isEmpty()) return false;

        QString sql = QString("CREATE TABLE IF NOT EXISTS %1 (").arg(m_tableName);
        for (int i = 0; i < m_fields.size(); ++i) {
            sql += "\"" + m_fields[i].name + "\" ";
            switch (m_fields[i].type) {
            case FieldType::Int64:  sql += "BIGINT"; break;
            case FieldType::String: sql += "TEXT"; break;
            case FieldType::Double: sql += "DOUBLE PRECISION"; break;
            case FieldType::Bool:   sql += "BOOLEAN"; break;
            }
            if (i < m_fields.size() - 1) sql += ", ";
        }
        sql += ");";

        QSqlQuery query;
        if (!query.exec(sql)) {
            qDebug() << query.lastError().text();
            return false;
        }
        return true;
    }
};



#endif // TABLEREGISTRATOR_H
