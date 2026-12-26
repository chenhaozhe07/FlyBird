#include "aboutpanel.h"

#include "stageconstants.h"
#include "uiwidgets.h"

#include <QApplication>
#include <QFont>
#include <QGraphicsTextItem>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

namespace {

// 卡片：与设置 / 得分记录面板一致的米白圆角卡片，稍微放大以容纳五条角色分工
const QRectF kCard(20, 40, 360, 520);
constexpr qreal kContentLeft   = 46.0;    // kCard.left() + 26
constexpr qreal kTextWidth     = 308.0;   // kCard.width() - 52
constexpr qreal kEntriesTop    = 116.0;
constexpr qreal kEntriesBottom = 478.0;   // 底部 slogan 与返回按钮之上

QFont uiFont(int pointSize, bool bold = false)
{
    QFont font = QApplication::font();
    font.setPointSize(pointSize);
    font.setBold(bold);
    return font;
}

// 忠实转述《6人桌面版Flybird游戏项目角色分配》中的「角色 / 成员 / 核心职责」三列
struct MemberInfo {
    const char* header;
    const char* duty;
};

const MemberInfo kMembers[] = {
    { "项目经理（兼需求）　陈昊哲",
      "定需求（小鸟跳跃、障碍物规则等）、排 OOP 开发流程，协调跨角色协作、控进度风险" },
    { "OOP 架构师（兼资深开发）　仲雯",
      "拆游戏实体（Bird / Obstacle 等）、画 UML 类图、定类间关系，指导开发落地 OOP 特性" },
    { "桌面端开发工程师　刘一霖 · 田浩铭",
      "按类图写代码：一人负责 Bird + 输入，一人负责 Obstacle + 碰撞 / 得分，落实封装与多态" },
    { "资源设计师　周忠泽",
      "设计小鸟 / 管道 / 背景等资源，按 OOP 模块拆分供对应类调用，适配窗口分辨率" },
    { "测试工程师　李泽轩",
      "按 OOP 模块测功能与类间交互，测桌面系统兼容性、提 Bug" }
};

} // namespace

AboutPanel::AboutPanel(QGraphicsItem* parent)
    : QGraphicsObject(parent)
{
    setData(kUiItemDataKey, QString::fromLatin1(kUiItemMark));
    setAcceptedMouseButtons(Qt::LeftButton);   // 吃掉点击，避免穿透到背后的主菜单
    setZValue(200);

    m_title = new QGraphicsTextItem(QStringLiteral("关于我们"), this);
    m_title->setFont(uiFont(16, true));
    m_title->setDefaultTextColor(QColor(214, 74, 45));

    m_subtitle = new QGraphicsTextItem(QStringLiteral("6 人桌面版 FlyBird · 项目角色分工"), this);
    m_subtitle->setFont(uiFont(9));
    m_subtitle->setDefaultTextColor(QColor(120, 110, 96));

    for (const MemberInfo& info : kMembers) {
        Entry entry;
        entry.header = new QGraphicsTextItem(QString::fromUtf8(info.header), this);
        entry.header->setFont(uiFont(10, true));
        entry.header->setDefaultTextColor(QColor(48, 62, 78));

        entry.duty = new QGraphicsTextItem(QString::fromUtf8(info.duty), this);
        entry.duty->setDefaultTextColor(QColor(104, 108, 118));
        entry.duty->setTextWidth(kTextWidth);
        m_entries.append(entry);
    }

    m_footer = new QGraphicsTextItem(
        QStringLiteral("需求 → 设计 → 编码 → 测试　·　HUST-CS　·　V1.0"), this);
    m_footer->setFont(uiFont(8));
    m_footer->setDefaultTextColor(QColor(140, 134, 122));

    m_backButton = new UiButton(QStringLiteral("返回"), this);
    m_backButton->setSize(QSizeF(210, 34));
    connect(m_backButton, &UiButton::clicked, this, [this]() {
        emit closed();
    });

    // 标题 / 副标题 / 页脚 / 按钮：水平居中，纵向固定在卡片内
    m_title->setPos((Stage::SceneWidth - m_title->boundingRect().width()) / 2.0,
                    kCard.top() + 12);
    m_subtitle->setPos((Stage::SceneWidth - m_subtitle->boundingRect().width()) / 2.0,
                       kCard.top() + 42);
    m_footer->setPos((Stage::SceneWidth - m_footer->boundingRect().width()) / 2.0,
                     kEntriesBottom + 4);
    m_backButton->setPos((Stage::SceneWidth - m_backButton->boundingRect().width()) / 2.0,
                         kCard.bottom() - 16 - m_backButton->boundingRect().height());

    // 职责文字按实际换行高度自适应：先按 8pt / 8px 间距排，装不下就逐步收紧，
    // 保证不同字体 / DPI 下都不会压到页脚与返回按钮。
    int   dutySize = 8;
    qreal gap      = 8.0;
    for (int attempt = 0; attempt < 5; ++attempt) {
        const qreal endY = layoutEntries(dutySize, gap);
        if (endY <= kEntriesBottom) {
            break;
        }
        if (dutySize > 7) {
            --dutySize;
        }
        gap = qMax(2.0, gap - 2.0);
    }

    setVisible(false);
}

qreal AboutPanel::layoutEntries(int dutyPointSize, qreal gap)
{
    m_entryRects.clear();
    qreal y = kEntriesTop;

    for (const Entry& entry : m_entries) {
        entry.duty->setFont(uiFont(dutyPointSize));
        entry.duty->setTextWidth(kTextWidth);

        const qreal headerH = entry.header->boundingRect().height();
        const qreal dutyH   = entry.duty->boundingRect().height();
        const qreal h       = 8.0 + headerH + 2.0 + dutyH + 8.0;

        m_entryRects.append(QRectF(kCard.left() + 16, y, kCard.width() - 32, h));
        entry.header->setPos(kContentLeft, y + 8.0);
        entry.duty->setPos(kContentLeft, y + 8.0 + headerH + 2.0);

        y += h + gap;
    }
    update();
    return y - gap;
}

QRectF AboutPanel::boundingRect() const
{
    return QRectF(0, 0, Stage::SceneWidth, Stage::SceneHeight);
}

void AboutPanel::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*)
{
    painter->setRenderHint(QPainter::Antialiasing, true);

    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, 145));
    painter->drawRect(boundingRect());

    QPainterPath card;
    card.addRoundedRect(kCard, 14, 14);
    painter->setBrush(QColor(255, 250, 240, 250));
    painter->setPen(QPen(QColor(90, 78, 60), 2));
    painter->drawPath(card);

    // 标题下的分隔线
    painter->setPen(QPen(QColor(214, 198, 172), 1));
    painter->drawLine(QPointF(kCard.left() + 24, kCard.top() + 68),
                      QPointF(kCard.right() - 24, kCard.top() + 68));

    // 每条角色分工的浅色底 + 左侧绿色标记条
    painter->setPen(Qt::NoPen);
    for (const QRectF& r : m_entryRects) {
        painter->setBrush(QColor(255, 255, 255, 205));
        painter->drawRoundedRect(r, 8, 8);
        painter->setBrush(QColor(110, 186, 118));
        painter->drawRoundedRect(QRectF(r.left() + 6, r.top() + 8, 3, r.height() - 16), 1.5, 1.5);
    }
}

void AboutPanel::open()
{
    setVisible(true);
}

void AboutPanel::closePanel()
{
    setVisible(false);
}
