// =============================================================================
// settingsdialog.cpp — 「设置」弹窗实现
// =============================================================================
//
// 【布局树】
//   QDialog
//   └─ QVBoxLayout（边距 20/18/20/16，间距 14）
//      ├─ QFormLayout：「启动间隔」→ QSpinBox（0～60000ms，步进 50，后缀「 毫秒」）
//      │              「后台记录」→ QCheckBox（保存后台记录到 tinylog.txt）
//      ├─ 说明文字（灰色小字，自动换行）
//      ├─ 分隔线（QFrame::HLine）
//      ├─ 「更多新功能正在开发中」
//      ├─ 版本号标签（内容取自下面的 VERSION 宏）
//      ├─ addStretch()
//      └─ QHBoxLayout：[弹簧] [确定] [取消]
//
// 【函数一览】
//   SettingsDialog()  搭出界面，把传入的 delayMs / saveLog 填进控件
//   delayMs()         返回 SpinBox 当前值，供调用方写回 ConfigStore
//   saveLog()         返回 QCheckBox 勾选状态，供调用方写回 ConfigStore
//
// 【版本号】
//   统一由本文件顶部的 VERSION 宏维护；以后改版本号只改这一处。
// =============================================================================

// 程序版本号（设置窗口底部展示）
#define VERSION "版本 1.3.4"

#include "settingsdialog.h"

#include <QLabel>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFrame>

// 构造：搭建「启动间隔」+「保存后台记录」+ 说明 + 版本号 + 确定/取消
SettingsDialog::SettingsDialog(int delayMs, bool saveLog, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("设置"));
    setModal(true);
    setMinimumWidth(300);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 18, 20, 16);
    mainLayout->setSpacing(14);

    // ---------- 启动间隔 ----------
    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setSpacing(10);

    m_delaySpin = new QSpinBox(this);
    m_delaySpin->setRange(0, 60000);                 // 0 ~ 60 秒
    m_delaySpin->setSingleStep(50);                  // 步进 50ms
    m_delaySpin->setSuffix(QStringLiteral(" 毫秒"));
    m_delaySpin->setValue(delayMs);
    m_delaySpin->setFixedWidth(140);

    form->addRow(QStringLiteral("启动间隔"), m_delaySpin);

    // 是否保存后台记录（默认不勾选 = 只记内存）
    m_saveLogCheck = new QCheckBox(QStringLiteral("保存后台记录到 tinylog.txt"), this);
    m_saveLogCheck->setChecked(saveLog);
    form->addRow(QStringLiteral("后台记录"), m_saveLogCheck);

    mainLayout->addLayout(form);

    // 说明文字     先删掉，感觉没有必要
    //auto *hint = new QLabel(QStringLiteral("每次启动某个文件前，固定等待这段时间再执行。"), this);
    //hint->setWordWrap(true);
    //hint->setStyleSheet("color:#8a8a8a;font-size:12px;");
    //mainLayout->addWidget(hint);

    // 分隔线
    auto *line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("color:#e2e2e2;");
    mainLayout->addWidget(line);

    // 新功能提示
    auto *devLabel = new QLabel(QStringLiteral("更多新功能正在开发中"), this);
    devLabel->setStyleSheet("color:#9a9a9a;font-size:12px;");
    mainLayout->addWidget(devLabel);

    // 版本号
    auto *verLabel = new QLabel(QStringLiteral(VERSION), this);
    verLabel->setStyleSheet("color:#9a9a9a;font-size:12px;");
    mainLayout->addWidget(verLabel);

    mainLayout->addStretch();

    // ---------- 按钮 ----------
    auto *btnRow = new QHBoxLayout;
    btnRow->addStretch();
    auto *okBtn = new QPushButton(QStringLiteral("确定"), this);
    auto *cancelBtn = new QPushButton(QStringLiteral("取消"), this);
    okBtn->setDefault(true);
    okBtn->setFixedWidth(76);
    cancelBtn->setFixedWidth(76);
    btnRow->addWidget(okBtn);
    btnRow->addWidget(cancelBtn);
    mainLayout->addLayout(btnRow);

    connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

// 取用户设置的启动间隔（毫秒）
int SettingsDialog::delayMs() const
{
    return m_delaySpin->value();
}

// 取用户是否勾选了「保存后台记录」
bool SettingsDialog::saveLog() const
{
    return m_saveLogCheck->isChecked();
}
