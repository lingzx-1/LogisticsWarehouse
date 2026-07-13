#include "dberror.h"

QString DbError::friendly(const QString& rawError)
{
    if (rawError.isEmpty()) {
        return "数据库操作失败";
    }

    const QString lower = rawError.toLower();
    if (lower.contains("duplicate") || lower.contains("1062")) {
        return "保存失败：编号或唯一字段已经存在";
    }
    if (lower.contains("foreign key") || lower.contains("1451") || lower.contains("1452")) {
        return "操作失败：该数据仍被其他业务记录引用";
    }
    if (lower.contains("syntax") || lower.contains("1064")) {
        return "数据库语法不兼容，请检查初始化脚本或 MySQL 版本";
    }
    if (lower.contains("access denied") || lower.contains("1045")) {
        return "数据库登录失败，请检查 config.ini 中的账号和密码";
    }
    if (lower.contains("unknown database") || lower.contains("1049")) {
        return "数据库不存在，请先执行初始化脚本";
    }
    if (lower.contains("can't connect") || lower.contains("2003")) {
        return "无法连接 MySQL 服务，请确认服务已启动";
    }

    return rawError;
}
