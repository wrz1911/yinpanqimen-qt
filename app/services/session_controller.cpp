#include "session_controller.h"

#include <QDate>
#include <QTime>

#include <algorithm>

#include "qimen/constants/names.h"
#include "qimen/constants/sihai.h"
#include "qimen/utf8.h"

SessionController::SessionController(QObject* parent)
    : QObject(parent), time_(QDateTime::currentDateTime()) {
    options_.time.year = time_.date().year();
    options_.time.month = time_.date().month();
    options_.time.day = time_.date().day();
    options_.time.hour = time_.time().hour();
    options_.time.minute = time_.time().minute();
    options_.now_year = time_.date().year();
    mingli_time_ = time_;
    rebuild();
}

void SessionController::setPanType(qimen::PanType type) {
    if (options_.pan_type == type) return;
    options_.pan_type = type;
    if (type != qimen::PanType::Xin) {
        xinpan_fill_.reset();
        xinpan_cells_.fill(std::nullopt);
    }
    selected_palace_ = 0;
    rebuild();
    emit selectionChanged(0);
}

void SessionController::setTime(const QDateTime& time) {
    if (!time.isValid()) return;
    if (options_.pan_type == qimen::PanType::Xin) {
        xinpan_fill_.reset();
        xinpan_cells_.fill(std::nullopt);
    }
    time_ = time;
    options_.time.year = time.date().year();
    options_.time.month = time.date().month();
    options_.time.day = time.date().day();
    options_.time.hour = time.time().hour();
    options_.time.minute = time.time().minute();
    rebuild();
}

void SessionController::setMingLiTime(const QDateTime& time) {
    if (!time.isValid()) return;
    mingli_time_ = time;
    if (options_.pan_type == qimen::PanType::MingLi) rebuild();
}

void SessionController::setYongShen(const QString& value) {
    const std::string text = value.toStdString();
    if (!options_.yong_shen.has_value() && text.empty()) return;
    if (options_.yong_shen.has_value() && *options_.yong_shen == text) return;
    if (text.empty()) options_.yong_shen.reset();
    else options_.yong_shen = text;
    rebuild();
}

void SessionController::setNianMing(const QString& value) {
    const std::string text = value.toStdString();
    if (!options_.nian_ming.has_value() && text.empty()) return;
    if (options_.nian_ming.has_value() && *options_.nian_ming == text) return;
    if (text.empty()) options_.nian_ming.reset();
    else options_.nian_ming = text;
    rebuild();
}

void SessionController::setChuanRenParams(const QString& yongShen, const QString& guiRen,
                                           const QString& nianMing, const QString& shiKe,
                                           const QString& ziJu) {
    const auto setOpt = [](std::optional<std::string>& slot, const QString& value) {
        if (value.isEmpty()) slot.reset();
        else slot = value.toStdString();
    };
    setOpt(options_.yong_shen, yongShen);
    setOpt(options_.nian_ming, nianMing);
    options_.gui_ren = guiRen.toStdString();
    options_.shi_ke = shiKe.toStdString();
    options_.zi_ju = ziJu.toStdString();
    rebuild();
}

void SessionController::stepTime(int direction) {
    const int minutes = options_.pan_type == qimen::PanType::Ke ? 10 : 120;
    if (options_.pan_type == qimen::PanType::MingLi) {
        setMingLiTime(mingLiTime().addSecs(direction * minutes * 60));
        return;
    }
    setTime(time_.addSecs(direction * minutes * 60));
}

void SessionController::goNow() {
    if (options_.pan_type == qimen::PanType::MingLi) {
        setMingLiTime(QDateTime::currentDateTime());
        return;
    }
    setTime(QDateTime::currentDateTime());
}

int SessionController::customJuIndex() const { return custom_ju_index_; }

void SessionController::setCustomJuIndex(int index) {
    custom_ju_index_ = qBound(0, index, 18);
    if (custom_ju_index_ == 0) {
        options_.custom_ju = 0;
        options_.custom_ju_yinyang.reset();
    } else if (custom_ju_index_ <= 9) {
        // 阴9…阴1
        options_.custom_ju = 10 - custom_ju_index_;
        options_.custom_ju_yinyang = "阴";
    } else {
        // 阳1…阳9
        options_.custom_ju = custom_ju_index_ - 9;
        options_.custom_ju_yinyang = "阳";
    }
    rebuild();
}

void SessionController::setSelectedPalace(int palace) {
    if (palace < 0 || palace > 9) palace = 0;
    if (palace == 5) palace = 0;
    if (selected_palace_ == palace) return;
    selected_palace_ = palace;
    emit selectionChanged(selected_palace_);
}

void SessionController::setShanXiangDegree(int degree) {
    degree = qBound(0, degree, 359);
    if (options_.degree == degree) return;
    options_.degree = degree;
    rebuild();
}

void SessionController::setShanXiangYear(int year) {
    if (year < 1900 || year > 2200) return;
    if (options_.shanxiang_year == year) return;
    options_.shanxiang_year = year;
    rebuild();
}

void SessionController::setShanXiangVariant(int variant) {
    variant = qBound(0, variant, 12);
    if (options_.shanxiang_variant == variant) return;
    options_.shanxiang_variant = variant;
    rebuild();
}

void SessionController::setShiKe(const QString& value) {
    const std::string text = value.toStdString();
    if (options_.shi_ke == text) return;
    options_.shi_ke = text;
    rebuild();
}

void SessionController::setGuiRen(const QString& value) {
    const std::string text = value.toStdString();
    if (options_.gui_ren == text) return;
    options_.gui_ren = text;
    rebuild();
}

void SessionController::setZiJu(const QString& value) {
    const std::string text = value.toStdString();
    if (options_.zi_ju == text) return;
    options_.zi_ju = text;
    rebuild();
}

void SessionController::setGender(const QString& value) {
    const std::string text = value.toStdString();
    if (options_.gender == text) return;
    options_.gender = text;
    rebuild();
}

void SessionController::setJiangMode(int mode) {
    mode = mode == 0 ? 0 : 1;
    if (options_.jinkou_jiang_mode == mode) return;
    options_.jinkou_jiang_mode = mode;
    rebuild();
}

void SessionController::setName(const QString& value) {
    const std::string text = value.toStdString();
    if (text.empty()) {
        if (!options_.name.has_value()) return;
        options_.name.reset();
    } else {
        if (options_.name && *options_.name == text) return;
        options_.name = text;
    }
    rebuild();
}

void SessionController::setXinPanFill(const qimen::XinPanFillResult& fill) {
    xinpan_fill_ = fill;
    xinpan_cells_.fill(std::nullopt);
    rebuild();
}

void SessionController::setXinPanCell(int palace, const qimen::XinPanCell& cell) {
    if (palace < 1 || palace > 9 || palace == 5) return;
    xinpan_cells_[static_cast<std::size_t>(palace - 1)] = cell;
    xinpan_fill_.reset();
    rebuild();
}

void SessionController::clearXinPan() {
    if (!xinpan_fill_ &&
        std::ranges::none_of(xinpan_cells_, [](const auto& c) { return c.has_value(); })) {
        return;
    }
    xinpan_fill_.reset();
    xinpan_cells_.fill(std::nullopt);
    rebuild();
}

void SessionController::applyOptions(const qimen::ChartDataOptions& options) {
    options_ = options;
    time_ = QDateTime(QDate(options.time.year, options.time.month, options.time.day),
                      QTime(options.time.hour, options.time.minute, options.time.second));
    if (options.mingli_time) {
        const auto& b = *options.mingli_time;
        mingli_time_ = QDateTime(QDate(b.year, b.month, b.day), QTime(b.hour, b.minute, b.second));
    } else {
        mingli_time_ = time_;
    }
    selected_palace_ = 0;
    jin_kou_di_fen_ = -1;
    xinpan_fill_.reset();
    xinpan_cells_.fill(std::nullopt);
    rebuild();
    emit selectionChanged(0);
}

void SessionController::refresh() { rebuild(); }

void SessionController::setJinKouDiFen(int index) {
    if (index < 0 || index > 11 || index == jin_kou_di_fen_) return;
    jin_kou_di_fen_ = index;
    rebuild();
}

void SessionController::rebuild() {
    options_.now_year = time_.date().year();
    if (options_.pan_type == qimen::PanType::MingLi) {
        const auto t = mingLiTime();
        options_.mingli_time = qimen::CivilTime{t.date().year(), t.date().month(), t.date().day(),
                                                t.time().hour(), t.time().minute(), 0};
    } else {
        options_.mingli_time.reset();
    }
    if (options_.pan_type == qimen::PanType::Shi) {
        const auto panel = qimen::create_jinkou_panel(
            options_, options_.jinkou_jiang_mode,
            jin_kou_di_fen_ >= 0 ? std::optional<int>(jin_kou_di_fen_) : std::nullopt);
        chart_ = panel ? *panel : qimen::ChartData{};
    } else {
        const auto chart = qimen::create_chart_data(options_);
        chart_ = chart ? *chart : qimen::ChartData{};
        if (options_.pan_type == qimen::PanType::Xin) {
            // 心盘也能起金口诀：只借用它的 jin_kou 数据，九宫保留心盘背景。
            const auto jk = qimen::create_jinkou_panel(
                options_, options_.jinkou_jiang_mode,
                jin_kou_di_fen_ >= 0 ? std::optional<int>(jin_kou_di_fen_) : std::nullopt);
            if (jk && jk->jin_kou) chart_.jin_kou = jk->jin_kou;
        }
    }

    if (options_.pan_type == qimen::PanType::Xin && xinpan_fill_) {
        for (int g = 1; g <= 9; ++g) {
            auto& palace = chart_.palaces[static_cast<std::size_t>(g - 1)];
            const auto& cell = xinpan_fill_->cells[static_cast<std::size_t>(g - 1)];
            palace.palace_number = g;
            palace.deity = cell.deity.empty() ? std::nullopt : std::optional<std::string>(cell.deity);
            palace.heaven_stem = cell.heaven_text().empty()
                                     ? std::nullopt
                                     : std::optional<std::string>(cell.heaven_text());
            palace.earth_stem = cell.earth_text().empty()
                                    ? std::nullopt
                                    : std::optional<std::string>(cell.earth_text());
            palace.star = cell.star.empty() ? std::nullopt : std::optional<std::string>(cell.star);
            palace.gate = cell.gate.empty() ? std::nullopt : std::optional<std::string>(cell.gate);
            palace.hidden_stem = xinpan_fill_->an_gan[static_cast<std::size_t>(g - 1)].empty()
                                     ? std::nullopt
                                     : std::optional<std::string>(
                                           xinpan_fill_->an_gan[static_cast<std::size_t>(g - 1)]);
            palace.heaven_state = qimen::sihai::for_palace_stem(g, qimen::utf8::first(cell.heaven_text()));
            palace.heaven_state2 = qimen::sihai::for_palace_stem(g, qimen::utf8::at_str(cell.heaven_text(), 1));
            palace.earth_state = qimen::sihai::for_palace_stem(g, qimen::utf8::first(cell.earth_text()));
            palace.earth_state2 = qimen::sihai::for_palace_stem(g, qimen::utf8::at_str(cell.earth_text(), 1));
            chart_.hidden_stems[static_cast<std::size_t>(g - 1)] =
                xinpan_fill_->an_gan[static_cast<std::size_t>(g - 1)];
        }
    }

    if (options_.pan_type == qimen::PanType::Xin) {
        for (int g = 1; g <= 9; ++g) {
            const auto& manual = xinpan_cells_[static_cast<std::size_t>(g - 1)];
            if (!manual) continue;
            auto& palace = chart_.palaces[static_cast<std::size_t>(g - 1)];
            palace.palace_number = g;
            palace.deity = manual->deity.empty() ? std::nullopt
                                                  : std::optional<std::string>(manual->deity);
            palace.heaven_stem = manual->heaven_text().empty()
                                     ? std::nullopt
                                     : std::optional<std::string>(manual->heaven_text());
            palace.earth_stem = manual->earth_text().empty()
                                    ? std::nullopt
                                    : std::optional<std::string>(manual->earth_text());
            palace.star = manual->star.empty() ? std::nullopt
                                               : std::optional<std::string>(manual->star);
            palace.gate = manual->gate.empty() ? std::nullopt
                                               : std::optional<std::string>(manual->gate);
            palace.heaven_state = qimen::sihai::for_palace_stem(
                g, qimen::utf8::first(manual->heaven_text()));
            palace.heaven_state2 = qimen::sihai::for_palace_stem(
                g, qimen::utf8::at_str(manual->heaven_text(), 1));
            palace.earth_state = qimen::sihai::for_palace_stem(
                g, qimen::utf8::first(manual->earth_text()));
            palace.earth_state2 = qimen::sihai::for_palace_stem(
                g, qimen::utf8::at_str(manual->earth_text(), 1));
        }
    }

    emit notice(QString());
    emit chartChanged();
}
