// =============================================================================
// core/launcher.cpp — 启动器实现
// =============================================================================
//
// 【打开流程（launch）—— 合并成单条主干】
//   1) 空路径                → 记「失败：路径为空」
//   2) isUrl = looksLikeUrl(path)，只判断一次
//   3) 文件（!isUrl）才检查存在性；网址跳过
//   4) 等待启动间隔（只调一次）
//   5) 算目标 target：
//        网址 → normalizeUrl（补协议，绝不转分隔符）
//        文件 → toNativeSeparators（转 \ ）
//   6) 一次 ShellExecuteW 打开；网址不传参数/目录，文件传
//   7) 成功 → 记「成功（默认程序）目标：…」
//   8) 失败 → 文件再用记事本兜底；仍失败记「无关联程序或路径无效」
//
//   三处差异全部用 isUrl 三元表达式消掉，不再分成两个大分支。
//
// 【核心 API】
//   ShellExecuteW(...) 返回值 > 32 表示成功；<= 32 是错误码。
//   统一传 SW_SHOWNORMAL，保证目标窗口正常显示而不是最小化。
//
// 【函数一览】
//   Launcher()          保存 logger / config 指针
//   ensureDisplayName() 取日志用的显示名（displayName 为空则退回文件名）
//   waitLaunchDelay()   按设置里的启动间隔 msleep（0 表示不等待）
//   launch()            打开单个条目，返回是否成功
//   launchGroup()       按顺序打开一个分组里的全部条目
// =============================================================================

#include "launcher.h"
#include "logger.h"

#include <QDir>
#include <QFileInfo>
#include <QThread>

#ifdef Q_OS_WIN
#  include <windows.h>
#  include <shellapi.h>
#endif

// 构造：只保存日志器与配置的指针（启动时用于写日志、读启动间隔）
Launcher::Launcher(Logger *logger, ConfigStore *config, QObject *parent)
    : QObject(parent), m_logger(logger), m_config(config)
{
}

// 取显示名：优先用条目自带的 displayName，为空时退回文件名（仅用于日志显示）
QString Launcher::ensureDisplayName(const FileEntry &entry) const
{
    if (!entry.displayName.trimmed().isEmpty())
        return entry.displayName;
    return QFileInfo(entry.path).fileName();
}

// 按设置里的「启动间隔」等待一段时间（0 表示不等待）
void Launcher::waitLaunchDelay() const
{
    const int delay = m_config ? m_config->delayMs() : 0;
    if (delay > 0)
        QThread::msleep(static_cast<unsigned long>(delay));
}

// 启动单个条目（本地文件 / 网址），返回是否成功；过程与结果均写入日志。
//
// 【合并思路】
//   网址和文件最终都走 ShellExecuteW，所以主干合并成一条流程，
//   只在三处用 isUrl 消掉差异：
//     1) 目标字符串：网址只补协议；文件要转成本地路径分隔符
//     2) 参数/工作目录：网址不给；文件给
//     3) 存在性检查：网址不是本地文件，不检查
//   失败日志仍按错误码细分原因：网址提示协议未关联，
//   文件按 SE_ERR_ACCESSDENIED / SE_ERR_NOASSOC 区分权限与无关联程序。
bool Launcher::launch(const FileEntry &entry, const QString &groupName)
{
    const QString name = ensureDisplayName(entry);
    const QString path = entry.path;

    // 1. 空路径
    if (path.trimmed().isEmpty()) {
        m_logger->fail(QString("分组[%1] 条目[%2] 启动失败").arg(groupName, name),
                       QStringLiteral("路径为空"));
        return false;
    }

    // 2. 只判断一次，后面用 isUrl 消差异
    const bool isUrl = looksLikeUrl(path);

    // 3. 本地文件才查存在性（网址不是文件，查了必然失败）
    if (!isUrl) {
        const QFileInfo fi(path);
        if (!fi.exists()) {
            m_logger->fail(QString("分组[%1] 打开 %2 失败 路径：%3").arg(groupName, name, path),
                           QStringLiteral("文件不存在或路径无效"));
            return false;
        }
    }

    // 4. 启动间隔
    waitLaunchDelay();

#ifdef Q_OS_WIN
    // 5. 统一算出「要打开的目标」
    //    网址：只补协议，绝不转分隔符（否则 https:// 会变成 https:\\）
    //    文件：必须转成本地分隔符
    const QString target = isUrl ? normalizeUrl(path)
                                 : QDir::toNativeSeparators(path);

    // 6. 网址不传参数和工作目录；文件传
    const QString args = isUrl ? QString() : entry.arguments.trimmed();
    const std::wstring wTarget = target.toStdWString();
    const std::wstring wArgs   = args.toStdWString();
    const std::wstring wDir    = isUrl ? std::wstring()
        : QDir::toNativeSeparators(QFileInfo(path).absolutePath()).toStdWString();

    // 7. 一次 ShellExecuteW 打开两种目标
    HINSTANCE r = ::ShellExecuteW(nullptr, L"open", wTarget.c_str(),
                                  args.isEmpty() ? nullptr : wArgs.c_str(),
                                  wDir.empty() ? nullptr : wDir.c_str(),
                                  SW_SHOWNORMAL);
    const INT_PTR code = reinterpret_cast<INT_PTR>(r);

    if (code > 32) {
        m_logger->success(QString("分组[%1] 打开 %2 （默认程序）目标：%3")
                              .arg(groupName, name, target));
        return true;
    }

    // 8. 本地文件失败 → 记事本兜底（网址没兜底意义）
    //    npCode 提到块外，下面的失败分支要靠它细分错误原因
    INT_PTR npCode = 0;
    if (!isUrl) {
        HINSTANCE np = ::ShellExecuteW(nullptr, L"open", L"notepad.exe",
                                       wTarget.c_str(), nullptr, SW_SHOWNORMAL);
        npCode = reinterpret_cast<INT_PTR>(np);
        if (npCode > 32) {
            m_logger->notepad(QString("分组[%1] %2 无默认程序，已用记事本打开 路径：%3")
                                  .arg(groupName, name, path));
            return true;
        }
    }

    // 9. 失败日志：按错误码细分原因（排障时能看出是权限、无关联还是路径问题）
    QString reason;
    if (isUrl) {
        reason = QStringLiteral("无法调用默认浏览器（可能未关联 http/https 协议）");
    } else if (code == SE_ERR_ACCESSDENIED || npCode == SE_ERR_ACCESSDENIED) {
        reason = QStringLiteral("权限不足，无法打开");
    } else if (code == SE_ERR_NOASSOC) {
        reason = QStringLiteral("无默认程序且记事本启动失败");
    } else {
        reason = QStringLiteral("无默认程序且记事本启动失败（可能权限不足或路径异常）");
    }
    m_logger->fail(QString("分组[%1] 打开 %2 失败 目标：%3").arg(groupName, name, target), reason);
    return false;
#else
    m_logger->fail(QString("分组[%1] 打开 %2 失败 目标：%3").arg(groupName, name, path),
                   QStringLiteral("当前平台暂不支持"));
    return false;
#endif
}

// 逐个启动分组内的全部文件
void Launcher::launchGroup(const GroupEntry &group)
{
    for (const FileEntry &e : group.files)
        launch(e, group.name);
}
