#pragma once

#if defined(QIMEN_VULKAN_BACKDROP)

#include <QColor>
#include <QRhiWidget>

class QShader;
class QRhiBuffer;
class QRhiGraphicsPipeline;
class QRhiShaderResourceBindings;

// Linux 专属：用 Qt RHI（Vulkan 后端）绘制盘面背景的柔和渐变与暗角。
// 只做背景，不接管盘面符号/文字；BoardWidget 设为透明叠在它上面。
class BackdropWidget : public QRhiWidget {
public:
    explicit BackdropWidget(QWidget* parent = nullptr);
    static bool available();

protected:
    void initialize(QRhiCommandBuffer* cb) override;
    void render(QRhiCommandBuffer* cb) override;
    void releaseResources() override;

private:
    void update_colors();

    QShader* vs_ = nullptr;
    QShader* fs_ = nullptr;
    QRhiBuffer* ubuf_ = nullptr;
    QRhiGraphicsPipeline* pipeline_ = nullptr;
    QRhiShaderResourceBindings* srb_ = nullptr;
    QColor top_;
    QColor bottom_;
    float vignette_ = 0.06f;
};

#endif
