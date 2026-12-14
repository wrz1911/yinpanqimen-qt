# 神煞归属

本项目不要把“神煞”当成一个单一概念。当前分三类：

## 1. 通用八字神煞 → tyme

位置：

```text
libqimen/third_party/tyme4cpp/tyme/bazi/bazi_shensha.h
libqimen/third_party/tyme4cpp/tyme/bazi/bazi_shensha.cpp
```

命名空间：

```cpp
tyme::bazi::shensha
```

内容：

- 63 组规则 / 1008 条查法；
- 天乙贵人、太极、文昌、国印、禄神、羊刃、桃花、驿马、华盖、将星、空亡、孤辰、寡宿、亡神、劫煞等；
- 输入 `Pillar`（干/支/干支/纳音）；
- 输出 6 槽：四柱 + 大运 + 流年；
- 不依赖 qimen/app。

通用性依据：这些是八字/命理通用神煞，不是奇门九宫或金口诀课体专属。

## 2. 金口诀课体神煞 → libqimen

位置：

```text
libqimen/include/qimen/engine/jinkou_shensha.h
libqimen/src/engine/jinkou_shensha.cpp
```

包括：

- 金口诀的月将/贵神/人元/地分组合；
- 天德、月德、往亡、飞廉、生气、死气、丧车、三丘、四墓、天鬼、禄倒、马倒、劫煞、地煞、望门、五鬼、截命、截路、飞符、四空、旬空等课体规则；
- 与金口诀盘面位置强相关。

**留在 libqimen**：它们是金口诀产品规则，不是通用八字神煞。

## 3. 术语释义 → libqimen content

位置：

```text
libqimen/src/content/data.cpp
```

`shen_sha_tips()` 保存中文名、查法说明、吉凶、古籍原文。

这是 UI/术语数据，不是算法。规则表迁入 tyme 后，content 仍由 libqimen 提供文案。

## 4. app

app 只负责显示：

- `app/render/mingli_tables.cpp` 显示四柱/大运/流年神煞；
- `app/panels/jinkou_view.cpp` 显示金口诀神煞；
- `app/dialogs/term_dialog.cpp` 查释义。

app 没有自己的神煞判定规则。

## 迁移记录

```text
libqimen/constants/shensha_rules       -> tyme::bazi::shensha::rules()
libqimen/engine/shensha.cpp 判定逻辑   -> tyme::bazi::shensha::compute()
libqimen/engine/shensha.cpp            -> 仅保留 BaziPillar -> Pillar 适配
```

qimen 的公共 `compute_shensha` 签名保持不变，现有调用方不需要改。
