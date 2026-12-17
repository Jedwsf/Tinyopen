// =============================================================================
// settingsdialog.h — 「设置」弹窗
// =============================================================================
//
// 【界面结构】
//   ┌────────────────────────────────────┐
//   │ 启动间隔  [  200 毫秒 ⌃⌄ ]          │
//   │ 后台记录  [ ] 保存后台记录到 tinylog.txt│
//   │ 每次启动某个文件前，固定等待这段时间。│
//   │ ────────────────────────────────   │
//   │ 更多新功能正在开发中                │
//   │ 版本 1.x.x                         │
//   │                     [确定]  [取消]  │
//   └────────────────────────────────────┘
//
// 【职责】
//   编辑「启动间隔」和「是否保存后台记录」两个设置项，并展示当前版本号。
//   设置项本身由 ConfigStore 持有和保存，本类不碰文件。
//
// 【类结构】
//   公有    ：构造(delayMs, saveLog, parent) / delayMs() / saveLog()
//   成员    ：m_delaySpin（QSpinBox，0～60000 毫秒，步进 50）
//             m_saveLogCheck（QCheckBox，是否保存后台记录）
//
// 【典型调用】
//     SettingsDialog dlg(m_config->delayMs(), m_config->saveLog(), this);
//     if (dlg.exec() == QDialog::Accepted) {
//         m_config->setDelayMs(dlg.delayMs());
//         m_config->setSaveLog(dlg.saveLog());
//     }
// =============================================================================

#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>

class QSpinBox;
class QCheckBox;

// 设置弹窗
class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    // delayMs 为当前的启动间隔初始值；saveLog 为当前是否保存后台记录
    explicit SettingsDialog(int delayMs, bool saveLog, QWidget *parent = nullptr);

    int delayMs() const;   // 取用户设置的启动间隔
    bool saveLog() const;  // 取用户是否勾选了保存后台记录

private:
    QSpinBox  *m_delaySpin    = nullptr;   // 启动间隔（毫秒）
    QCheckBox *m_saveLogCheck = nullptr;   // 是否保存后台记录
};

#endif // SETTINGSDIALOG_H
