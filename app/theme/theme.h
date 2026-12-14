// 阴盘奇门遁甲 · Qt Widgets 应用
// 主题与调色板
#pragma once

#include <QColor>
#include <QFont>
#include <QObject>
#include <QString>
#include <QPalette>

#include "qimen/types.h"

class Theme : public QObject {
    Q_OBJECT
public:
    enum class Mode { Auto, Light, Dark };
    // 通用 UI 配色；五行/四害等术数语义色不受影响。
    enum class Scheme { Ivory, Dark };

    static Theme& instance();

    void initialize();

    Mode mode() const { return mode_; }
    void setMode(Mode mode);
    void cycleMode();
    QString modeText() const;


    bool isDark() const { return dark_; }

    QColor window() const { return p_.window; }
    QColor surface() const { return p_.surface; }
    QColor card() const { return p_.card; }
    QColor surfaceSubtle() const { return p_.surfaceSubtle; }
    QColor border() const { return p_.border; }
    QColor boardBorder() const { return p_.boardBorder; }
    QColor boardGrid() const { return p_.boardGrid; }
    QColor textPrimary() const { return p_.textPrimary; }
    QColor textSecondary() const { return p_.textSecondary; }
    QColor textTertiary() const { return p_.textTertiary; }
    QColor textQuaternary() const { return p_.textQuaternary; }
    QColor gold() const { return p_.gold; }
    QColor theme() const { return p_.theme; }
    QColor xianTian() const { return p_.xianTian; }
    QColor houTian() const { return p_.houTian; }
    QColor wuxing(qimen::WuXing wx) const;
    // 文字用五行色：小字号（命理表 10–13px）需 ≥4.5:1，比盘面色更深。
    QColor wuxingText(qimen::WuXing wx) const;
    // 文字阴影：先画偏移的模糊半透明层，再画原色。
    QColor textShadow() const { return dark_ ? QColor(0, 0, 0, 105) : QColor(30, 27, 23, 72); }
    // 阴影参数按字号分档（用户预设）：大字扩散 11 / 浓度 105；小字按同比例收一档，
    // 否则 11px 小字在大扩散下会糊成一团。
    // offset = 0：阴影以文字为中心向四周均匀扩散（halo），不是向下投影。
    // 实测扫描（.tmp/rt/scan.png）：r14/a90 已淡到几乎不可见，r11/a105 是上限附近。
    int textShadowBlur(int px) const { return px >= 22 ? 11 : 5; }
    int textShadowAlpha(int px) const { return px >= 22 ? 105 : 90; }
    int textShadowOffset(int /*px*/) const { return 0; }
    QColor sihai(qimen::SiHai siHai) const;

    QString uiFontFamily() const { return uiFont_; }
    QString titleFontFamily() const { return titleFamily_; }
    QFont uiFont(int pixelSize = 14, int weight = QFont::Normal) const;
    QFont titleFont(int pixelSize = 20, int weight = QFont::DemiBold) const;
    QFont symbolFont(int pixelSize) const;
    QFont monoFont(int pixelSize = 12) const;

signals:
    void changed();

protected:
    bool eventFilter(QObject* object, QEvent* event) override;

private:
    Theme() = default;
    void apply();
    void rebuildPalette();
    bool systemDark() const;
    void applySemanticColors();
    bool isSystemMode() const { return mode_ == Mode::Auto; }

    struct Palette {
        QColor window;
        QColor surface;
        QColor card;
        QColor surfaceSubtle;
        QColor border;
        QColor boardBorder;
        QColor boardGrid;
        QColor textPrimary;
        QColor textSecondary;
        QColor textTertiary;
        QColor textQuaternary;
        QColor gold;
        QColor theme;
        QColor xianTian;
        QColor houTian;
        QColor wood, fire, earth, metal, water;
        QColor woodText, fireText, earthText, metalText, waterText;
        QColor xing, mu, xingMu, po, kong, ma;
    };

    Mode mode_ = Mode::Auto;
    Scheme scheme_ = Scheme::Ivory;
    bool dark_ = false;
    Palette p_;
    QString uiFont_;
    QString titleFamily_;
    QPalette systemPalette_;
    bool systemPaletteReady_ = false;
    bool initialized_ = false;
    bool applying_ = false;
};
