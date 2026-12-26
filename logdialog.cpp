// =============================================================================
// logdialog.cpp — 「后台记录」弹窗实现
// =============================================================================
//
// 【布局树】
//   QDialog（620×440，模态）
//   └─ QVBoxLayout（边距 16/16/16/14，间距 10）
//      ├─ m_view（QPlainTextEdit，只读，12px，继承全局雅黑字体）
//      └─ QHBoxLayout：「记录保存于本地 tinylog.txt」 ─ 弹簧 ─ [关闭]
//
// 【函数一览】
//   LogDialog()  把传入的文本塞进只读文本框，并接好「关闭」按钮
// =============================================================================

#include "logdialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

// 构造：只读文本框展示日志 + 底部提示（随保存开关变化）+ 关闭按钮
LogDialog::LogDialog(const QString &text, bool saveEnabled, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("后台记录"));
    setModal(true);
    resize(500, 400);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 14);
    mainLayout->setSpacing(10);

    // 只读日志文本框（继承全局字体，不单独指定 font-family）
    m_view = new QPlainTextEdit(this);
    m_view->setReadOnly(true);
    m_view->setPlainText(text);
    // 不写 font-family：继承全局字体（微软雅黑）。
    // 注意：不要写逗号分隔的字体列表（如 Consolas,'Microsoft YaHei',monospace）——
    // Qt 首次解析多字体回退列表要花约 0.5 秒，会让第一次打开本弹窗明显变慢。
    m_view->setStyleSheet(
        "QPlainTextEdit{background:#fbfbfb;border:1px solid #e2e2e2;border-radius:6px;"
        "padding:8px;font-size:12px;}");
    mainLayout->addWidget(m_view);

    // 底部：说明 + 关闭按钮
    auto *btnRow = new QHBoxLayout;
    auto *hint = new QLabel(saveEnabled
        ? QStringLiteral("记录保存于本地 tinylog.txt")
        : QStringLiteral("取消记录保存"), this);
    hint->setStyleSheet("color:#9a9a9a;font-size:12px;");
    btnRow->addWidget(hint);
    btnRow->addStretch();

    auto *closeBtn = new QPushButton(QStringLiteral("关闭"), this);
    closeBtn->setFixedWidth(76);
    btnRow->addWidget(closeBtn);
    mainLayout->addLayout(btnRow);

    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
}
