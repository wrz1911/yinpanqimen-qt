#include "theme.h"

#include "native_style.h"
#include "label_role_filter.h"

#include <QApplication>
#include <QTimer>
#include <QEvent>
#include <QFontDatabase>
#include <QPalette>
#include <QStyleHints>
#include <QStyleFactory>

namespace {

QString pickFamily(const QStringList& candidates) {
    const auto families = QFontDatabase::families();
    for (const auto& c : candidates) {
        if (families.contains(c)) return c;
    }
    return QApplication::font().family();
}

}  // namespace

Theme& Theme::instance() {
    static Theme theme;
    return theme;
}

void Theme::initialize() {
    if (initialized_) return;
    initialized_ = true;
    qApp->setStyle(new NativeStyle);
    qApp->installEventFilter(new LabelRoleFilter(qApp));

    // 跟随系统字体；KDE 的字体由 Qt 平台主题放进 QApplication::font()。
    // 只有平台没有给出字体时才回退到 CJK 字体栈。
    uiFont_ = QApplication::font().family();
    if (uiFont_.isEmpty()) {
        uiFont_ = pickFamily({"Noto Sans CJK SC", "Noto Sans SC", "MiSans",
                              "Microsoft YaHei UI", "PingFang SC", "Source Han Sans SC",
                              "WenQuanYi Micro Hei"});
    }
    // 标题用宋体族（东方气质），找不到时回退到界面字体，不强制安装字体。
    {
        const auto families = QFontDatabase::families();
        for (const auto& candidate : {"Noto Serif CJK SC", "Source Han Serif SC", "Songti SC",
                                      "STSong", "Noto Serif SC", "SimSun"}) {
            if (families.contains(QString::fromLatin1(candidate))) {
                titleFamily_ = QString::fromLatin1(candidate);
                break;
            }
        }
    }
    if (titleFamily_.isEmpty()) titleFamily_ = uiFont_;
    systemPalette_ = QApplication::palette();
    systemPaletteReady_ = true;
    qApp->installEventFilter(this);

    if (auto* hints = QGuiApplication::styleHints()) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
        connect(hints, &QStyleHints::colorSchemeChanged, this,
                [this](Qt::ColorScheme color_scheme) {
                    if (mode_ != Mode::Auto) return;
                    if (color_scheme == Qt::ColorScheme::Dark) {
                        dark_ = true;
                    } else if (color_scheme == Qt::ColorScheme::Light) {
                        dark_ = false;
                    } else {
                        dark_ = systemDark();
                    }
                    scheme_ = dark_ ? Scheme::Dark : Scheme::Ivory;
                    apply();
                });
#endif
    }

    setMode(Mode::Auto);
}

void Theme::setMode(Mode mode) {
    mode_ = mode;
    dark_ = (mode_ == Mode::Auto) ? systemDark() : (mode_ == Mode::Dark);
    scheme_ = dark_ ? Scheme::Dark : Scheme::Ivory;
    apply();
}

bool Theme::systemDark() const {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    if (auto* hints = QGuiApplication::styleHints()) {
        const Qt::ColorScheme color_scheme = hints->colorScheme();
        if (color_scheme == Qt::ColorScheme::Dark) return true;
        if (color_scheme == Qt::ColorScheme::Light) return false;
    }
#endif
    const QColor window = systemPalette_.color(QPalette::Window);
    return window.isValid() && window.lightness() < 128;
}


void Theme::cycleMode() {
    switch (mode_) {
        case Mode::Auto: setMode(Mode::Light); break;
        case Mode::Light: setMode(Mode::Dark); break;
        case Mode::Dark: setMode(Mode::Auto); break;
    }
}

QString Theme::modeText() const {
    switch (mode_) {
        case Mode::Auto: return QStringLiteral("主题：跟随系统");
        case Mode::Light: return QStringLiteral("主题：象牙白");
        case Mode::Dark: return QStringLiteral("主题：暗夜黑");
    }
    return {};
}

void Theme::applySemanticColors() {
    // 五行分两套：
    // - wuxing()     盘面/大字（≥22px）：高饱和、鲜明，WCAG 大字门槛 3:1；
    // - wuxingText() 命理表小字（10–13px）：压深到正文门槛 4.5:1。
    // 上一版把两套合成一套"传统颜料色"，导致盘面五行发暗、土/金色相难分。
    if (!dark_) {
        p_.xianTian = QColor("#3A6EA5");
        p_.houTian = QColor("#9A5B13");
        // 盘面：色相拉开 + 明度错开（土深棕 / 金亮金），全部 ≥3.3:1
        p_.wood = QColor("#0F9D48");
        p_.fire = QColor("#D93025");
        p_.earth = QColor("#7A3E1A");
        p_.metal = QColor("#AD8200");
        p_.water = QColor("#2E7DD1");
        // 文字：全部 ≥4.7:1
        p_.woodText = QColor("#2E7D4F");
        p_.fireText = QColor("#B32A20");
        p_.earthText = QColor("#7A4420");
        p_.metalText = QColor("#8A6A00");
        p_.waterText = QColor("#245A9C");
        p_.xing = QColor("#8E2A9E");   // 击刑
        p_.mu = QColor("#9A4A08");     // 入墓
        p_.xingMu = QColor("#0A6FA8"); // 刑+墓
        p_.po = QColor("#C0392B");     // 门迫
        p_.kong = QColor("#6F685D");   // 空亡
        p_.ma = QColor("#C0392B");     // 马星
    } else {
        p_.xianTian = QColor("#7BA7FF");
        p_.houTian = QColor("#FFA85C");
        p_.wood = QColor("#4ADE80");
        p_.fire = QColor("#F87171");
        p_.earth = QColor("#D99A6C");
        p_.metal = QColor("#FACC15");
        p_.water = QColor("#60A5FA");
        p_.woodText = QColor("#6EE7A0");
        p_.fireText = QColor("#FCA5A5");
        p_.earthText = QColor("#E8B58E");
        p_.metalText = QColor("#FDE047");
        p_.waterText = QColor("#93C5FD");
        p_.xing = QColor("#D08CE8");
        p_.mu = QColor("#E8945A");
        p_.xingMu = QColor("#57B9FF");
        p_.po = QColor("#E0705F");
        p_.kong = QColor("#8E877B");
        p_.ma = QColor("#E0705F");
    }
}

void Theme::rebuildPalette() {
    if (scheme_ == Scheme::Ivory) {
        // 象牙白：中性浅灰白，只在纸面留一点暖意，不能发黄。
        p_.window = QColor("#F6F5F3");
        p_.surface = QColor("#FDFDFB");
        p_.card = QColor("#FFFFFF");
        p_.surfaceSubtle = QColor("#EEEDEA");
        p_.border = QColor("#E6E4E0");
        p_.boardBorder = QColor("#C8C4BD");
        p_.boardGrid = QColor("#EAE8E4");
        p_.textPrimary = QColor("#1D1C1A");
        p_.textSecondary = QColor("#6E6B65");
        p_.textTertiary = QColor("#8C8881");
        p_.textQuaternary = QColor("#A8A49C");
        p_.gold = QColor("#8A6418");
        p_.theme = QColor("#C23A44");
    } else {
        // 暗夜黑：中性深灰黑，避免发棕。
        p_.window = QColor("#121214");
        p_.surface = QColor("#18181B");
        p_.card = QColor("#202024");
        p_.surfaceSubtle = QColor("#2A2A2F");
        p_.border = QColor("#34343A");
        p_.boardBorder = QColor("#55555C");
        p_.boardGrid = QColor("#34343A");
        p_.textPrimary = QColor("#F0F0F2");
        p_.textSecondary = QColor("#A7A7AE");
        p_.textTertiary = QColor("#8B8B92");
        p_.textQuaternary = QColor("#77777E");
        p_.gold = QColor("#D9B36A");
        p_.theme = QColor("#E0646E");
    }
    applySemanticColors();
}

void Theme::apply() {
    rebuildPalette();

    QPalette pal = (isSystemMode() && systemPaletteReady_) ? systemPalette_
                                                            : QApplication::palette();
    pal.setColor(QPalette::Window, p_.window);
    pal.setColor(QPalette::WindowText, p_.textPrimary);
    pal.setColor(QPalette::Base, p_.surface);
    pal.setColor(QPalette::AlternateBase, p_.surfaceSubtle);
    pal.setColor(QPalette::Text, p_.textPrimary);
    pal.setColor(QPalette::Button, p_.surface);
    pal.setColor(QPalette::ButtonText, p_.textPrimary);
    pal.setColor(QPalette::Highlight, p_.theme);
    pal.setColor(QPalette::HighlightedText, QColor("#FFFFFF"));
    pal.setColor(QPalette::ToolTipBase, p_.surface);
    pal.setColor(QPalette::ToolTipText, p_.textPrimary);
    applying_ = true;
    QApplication::setPalette(pal);
    // paletteChanged 可能以 queued 方式到达：保持标志到下一轮事件循环，
    // 避免「自己设置 palette → 再次 apply」形成无限重绘。
    QTimer::singleShot(0, this, [this] { applying_ = false; });

    emit changed();
}

bool Theme::eventFilter(QObject* object, QEvent* event) {
    if (object != qApp || applying_) {
        return QObject::eventFilter(object, event);
    }
    if (event->type() == QEvent::ApplicationFontChange) {
        const QString family = QApplication::font().family();
        if (!family.isEmpty()) {
            uiFont_ = family;
            apply();
        }
    }
    return QObject::eventFilter(object, event);
}

QColor Theme::wuxing(qimen::WuXing wx) const {
    switch (wx) {
        case qimen::WuXing::Wood: return p_.wood;
        case qimen::WuXing::Fire: return p_.fire;
        case qimen::WuXing::Earth: return p_.earth;
        case qimen::WuXing::Metal: return p_.metal;
        case qimen::WuXing::Water: return p_.water;
        case qimen::WuXing::None: return p_.textPrimary;
    }
    return p_.textPrimary;
}

QColor Theme::wuxingText(qimen::WuXing wx) const {
    switch (wx) {
        case qimen::WuXing::Wood: return p_.woodText;
        case qimen::WuXing::Fire: return p_.fireText;
        case qimen::WuXing::Earth: return p_.earthText;
        case qimen::WuXing::Metal: return p_.metalText;
        case qimen::WuXing::Water: return p_.waterText;
        case qimen::WuXing::None: return p_.textPrimary;
    }
    return p_.textPrimary;
}

QColor Theme::sihai(qimen::SiHai siHai) const {
    switch (siHai) {
        case qimen::SiHai::Xing: return p_.xing;
        case qimen::SiHai::Mu: return p_.mu;
        case qimen::SiHai::XingMu: return p_.xingMu;
        case qimen::SiHai::Po: return p_.po;
        case qimen::SiHai::Kong: return p_.kong;
        case qimen::SiHai::Ma: return p_.ma;
        case qimen::SiHai::None: return p_.textPrimary;
    }
    return p_.textPrimary;
}

QFont Theme::uiFont(int pixelSize, int weight) const {
    QFont f(uiFont_);
    f.setPixelSize(pixelSize);
    f.setWeight(static_cast<QFont::Weight>(weight));
    return f;
}

QFont Theme::titleFont(int pixelSize, int weight) const {
    QFont f(titleFamily_.isEmpty() ? uiFont_ : titleFamily_);
    f.setPixelSize(pixelSize);
    f.setWeight(static_cast<QFont::Weight>(weight));
    return f;
}

QFont Theme::symbolFont(int pixelSize) const {
    QFont f(uiFont_);
    f.setPixelSize(pixelSize);
    f.setWeight(QFont::Medium);
    return f;
}

QFont Theme::monoFont(int pixelSize) const {
    QFont f("Cascadia Mono");
    if (!QFontDatabase::families().contains("Cascadia Mono")) {
        f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    }
    f.setPixelSize(pixelSize);
    return f;
}
