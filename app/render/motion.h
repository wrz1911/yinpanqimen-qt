#pragma once

#include <algorithm>
#include <cmath>

// 通用缓动/弹簧动画数学。实现只依赖标准库，不包含任何第三方源码。
namespace qimen::motion {

// CSS 风格 cubic-bezier 曲线：控制点 (x1,y1)、(x2,y2)，端点 (0,0)/(1,1)。
struct Bezier {
    float x1, y1, x2, y2;

    // 输入时间比例 x（0..1），返回缓动值。
    float operator()(float x) const {
        if (!(x > 0.0f)) return 0.0f;
        if (!(x < 1.0f)) return 1.0f;

        // 三次贝塞尔在单轴上的分量：B(t) = 3(1-t)^2 t p1 + 3(1-t)t^2 p2 + t^3
        const auto axis = [](double t, double p1, double p2) {
            const double u = 1.0 - t;
            return 3.0 * u * u * t * p1 + 3.0 * u * t * t * p2 + t * t * t;
        };

        // 先单调二分求 x(t)=x 的 t，再取 y(t)。输入区间小，32 次足够。
        double lo = 0.0;
        double hi = 1.0;
        double t = x;
        for (int i = 0; i < 32; ++i) {
            const double v = axis(t, x1, x2);
            if (std::abs(v - x) < 1e-6) break;
            if (v < x) lo = t;
            else hi = t;
            t = (lo + hi) * 0.5;
        }
        return static_cast<float>(axis(t, y1, y2));
    }
};

// 阻尼弹簧：response 为阶跃 99% 覆盖时间（秒），bounce 为 0..1 的过冲量。
struct Spring {
    double value = 0.0;
    double velocity = 0.0;

    void advance(double target, double dt, double response, double bounce = 0.0) {
        if (!std::isfinite(target) || !std::isfinite(response) || !std::isfinite(bounce) ||
            std::isnan(dt)) {
            return;
        }
        if (response <= 0.0 || std::isinf(dt)) {
            if (response <= 0.0 || dt > 0.0) {
                value = target;
                velocity = 0.0;
            }
            return;
        }
        if (dt <= 0.0 || (value == target && velocity == 0.0)) return;

        const double omega = 6.64 / response;
        const double offset = value - target;
        const double zeta = 1.0 - std::clamp(bounce, 0.0, 0.999);
        if (zeta >= 0.999) {
            // 临界阻尼：指数收敛，无振荡。
            const double decay = std::exp(-omega * dt);
            const double carry = velocity + omega * offset;
            value = target + (offset + carry * dt) * decay;
            velocity = (velocity - omega * carry * dt) * decay;
            return;
        }

        // 欠阻尼：衰减余弦 + 正弦项。
        const double wd = omega * std::sqrt(1.0 - zeta * zeta);
        const double decay = std::exp(-zeta * omega * dt);
        const double c = std::cos(wd * dt);
        const double s = std::sin(wd * dt);
        const double a = offset;
        const double b = (velocity + zeta * omega * offset) / wd;
        value = target + decay * (a * c + b * s);
        velocity = decay * ((b * wd - zeta * omega * a) * c -
                            (a * wd + zeta * omega * b) * s);
    }
};

namespace ease {
inline constexpr Bezier standard{0.2f, 0.0f, 0.0f, 1.0f};
inline constexpr Bezier emphasized{0.05f, 0.7f, 0.1f, 1.0f};
inline constexpr Bezier exit{0.3f, 0.0f, 0.8f, 0.15f};
inline constexpr Bezier linear{0.0f, 0.0f, 1.0f, 1.0f};
}  // namespace ease

}  // namespace qimen::motion
