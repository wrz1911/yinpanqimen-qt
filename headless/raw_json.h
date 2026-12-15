// 阴盘奇门遁甲 · libqimen 原始结果到 JSON 的逐字段映射
#pragma once

#include "json.h"

#include "qimen/engine/bazi.h"
#include "qimen/engine/chuanren.h"
#include "qimen/engine/mingli.h"
#include "qimen/engine/shanxiang.h"
#include "qimen/engine/xinpan.h"
#include "qimen/model/chart_request.h"
#include "qimen/model/chart_result.h"
#include "qimen/time/tyme_bridge.h"

namespace qimen::headless::raw {

json::Json to_json(const CivilTime& time);
json::Json to_json(const ChartRequest& request);
json::Json to_json(const time::SolarContext& context);
json::Json to_json(const time::ChuanRenContext& context);
json::Json to_json(const ChartResult& result);
json::Json to_json(const ChuanRenRequest& request);
json::Json to_json(const ChuanRenResult& result);
json::Json to_json(const BaZiRequest& request);
json::Json to_json(const BaziChart& chart);
json::Json to_json(const BaZiDaYunResult& result);
json::Json to_json(const MingLiRequest& request);
json::Json to_json(const MingLiResult& result);
json::Json to_json(const ShanXiangItem& item);
json::Json to_json(const ShanXiangPalace& palace);
json::Json to_json(const ShanXiangExpect& expect);
json::Json to_json(const XinPanCell& cell);
json::Json to_json(const XinPanFillInput& input);
json::Json to_json(const XinPanFillResult& result);

}  // namespace qimen::headless::raw
