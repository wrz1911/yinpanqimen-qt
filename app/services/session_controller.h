// 阴盘奇门遁甲 · Qt Widgets 应用
// 会话状态 → 排盘 → 通知（唯一重排入口）
#pragma once

#include <QDateTime>
#include <QObject>
#include <QString>

#include <array>
#include <optional>

#include "qimen/engine/chart_data_factory.h"
#include "qimen/engine/xinpan.h"

class SessionController : public QObject {
    Q_OBJECT
public:
    explicit SessionController(QObject* parent = nullptr);

    const qimen::ChartData& chart() const { return chart_; }
    const qimen::ChartDataOptions& options() const { return options_; }
    const QString& chartError() const { return chart_error_; }
    qimen::PanType panType() const { return options_.pan_type; }
    QDateTime time() const { return time_; }
    QDateTime mingLiTime() const { return mingli_time_.isValid() ? mingli_time_ : time_; }
    int selectedPalace() const { return selected_palace_; }

    void setPanType(qimen::PanType type);
    void setTime(const QDateTime& time);
    void setMingLiTime(const QDateTime& time);
    void setYongShen(const QString& value);
    void setNianMing(const QString& value);
    void setChuanRenParams(const QString& yongShen, const QString& guiRen,
                           const QString& nianMing, const QString& shiKe,
                           const QString& ziJu);
    void stepTime(int direction);
    void goNow();
    void setCustomJuIndex(int index);
    int customJuIndex() const;
    void setSelectedPalace(int palace);
    void setShanXiangDegree(int degree);
    void setShanXiangYear(int year);
    void setShanXiangVariant(int variant);
    int shanXiangDegree() const { return options_.degree; }
    int shanXiangYear() const { return options_.shanxiang_year; }
    int shanXiangVariant() const { return options_.shanxiang_variant; }
    void setShiKe(const QString& value);
    void setGuiRen(const QString& value);
    void setZiJu(const QString& value);
    void setGender(const QString& value);
    void setName(const QString& value);
    void setJiangMode(int mode);
    void setJinKouDiFen(int index);
    void setXinPanFill(const qimen::XinPanFillResult& fill);
    void setXinPanCell(int palace, const qimen::XinPanCell& cell);
    void restoreXinPan(const std::optional<qimen::XinPanFillResult>& fill,
                       const std::array<std::optional<qimen::XinPanCell>, 9>& cells);
    const std::optional<qimen::XinPanFillResult>& xinPanFill() const { return xinpan_fill_; }
    const std::array<std::optional<qimen::XinPanCell>, 9>& xinPanCells() const {
        return xinpan_cells_;
    }
    void clearXinPan();
    void applyOptions(const qimen::ChartDataOptions& options);
    void refresh();

signals:
    void chartChanged();
    void selectionChanged(int palace);
    void notice(const QString& text);

private:
    void rebuild();

    qimen::ChartDataOptions options_;
    QDateTime time_;
    QDateTime mingli_time_;
    qimen::ChartData chart_;
    QString chart_error_;
    int selected_palace_ = 0;
    int jin_kou_di_fen_ = -1;
    int custom_ju_index_ = 0;
    std::optional<qimen::XinPanFillResult> xinpan_fill_;
    std::array<std::optional<qimen::XinPanCell>, 9> xinpan_cells_{};
};
