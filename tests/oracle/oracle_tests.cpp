#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>

#include <array>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "qimen/engine/bazi.h"
#include "qimen/engine/chart_data_factory.h"
#include "qimen/engine/chart_engine.h"
#include "qimen/engine/chuanren.h"
#include "qimen/engine/jinkou.h"
#include "qimen/engine/shanxiang.h"
#include "qimen/engine/shensha.h"

namespace {

int failures = 0;

void expect(bool condition, const std::string& label) {
    if (!condition) {
        ++failures;
        std::cerr << "FAIL: " << label << '\n';
    }
}

QString qs(const std::string& value) {
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

QString field(const QString& id, const QString& path) {
    return id + QStringLiteral("/") + path;
}

void checkString(const std::string& actual, const QJsonValue& expected, const QString& where) {
    const QString left = qs(actual);
    const QString right = expected.toString();
    expect(left == right, where.toStdString() + ": got [" + left.toStdString() +
                              "] want [" + right.toStdString() + "]");
}

void checkInt(int actual, const QJsonValue& expected, const QString& where) {
    expect(actual == expected.toInt(), where.toStdString() + ": got " +
                                           std::to_string(actual) + " want " +
                                           std::to_string(expected.toInt()));
}

void checkBool(bool actual, const QJsonValue& expected, const QString& where) {
    expect(actual == expected.toBool(),
           where.toStdString() + ": got " + (actual ? "true" : "false") + " want " +
               (expected.toBool() ? "true" : "false"));
}

template <typename Container>
void checkStrings(const Container& actual, const QJsonArray& expected, const QString& where) {
    expect(static_cast<qsizetype>(actual.size()) == expected.size(),
           where.toStdString() + "/size: got " +
               std::to_string(static_cast<long long>(actual.size())) + " want " +
               std::to_string(static_cast<long long>(expected.size())));
    int index = 0;
    for (const auto& value : actual) {
        if (index >= expected.size()) break;
        checkString(value, expected.at(index), where + QStringLiteral("/") + QString::number(index));
        ++index;
    }
}

void checkOptionalSlots(const std::array<std::optional<std::string>, 13>& actual,
                        const QJsonArray& expected, const QString& where) {
    expect(expected.size() == 12, where.toStdString() + "/size");
    for (int i = 0; i < 12 && i < expected.size(); ++i) {
        const QString path = where + QStringLiteral("/%1").arg(i + 1);
        const QJsonValue value = expected.at(i);
        if (value.isNull()) {
            expect(!actual[static_cast<std::size_t>(i + 1)].has_value(),
                   path.toStdString() + ": expected absent");
        } else {
            expect(actual[static_cast<std::size_t>(i + 1)].has_value(),
                   path.toStdString() + ": expected present");
            if (actual[static_cast<std::size_t>(i + 1)]) {
                checkString(*actual[static_cast<std::size_t>(i + 1)], value, path);
            }
        }
    }
}

QJsonObject loadOracle() {
    QFile file(QStringLiteral(QIMEN_SOURCE_DIR "/tests/data/rule_oracle.json"));
    if (!file.open(QIODevice::ReadOnly)) {
        expect(false, "open tests/data/rule_oracle.json");
        return {};
    }
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        expect(false, std::string("parse rule_oracle.json: ") + error.errorString().toStdString());
        return {};
    }
    const QJsonObject root = document.object();
    expect(root.value(QStringLiteral("formatVersion")).toInt() == 1,
           "rule_oracle.json formatVersion");
    return root;
}

void testQimenSection(const QJsonObject& root, const QString& section,
                      qimen::PanType pan_type) {
    for (const QJsonValue& value : root.value(section).toArray()) {
        const QJsonObject item = value.toObject();
        const QString id = item.value(QStringLiteral("id")).toString();
        qimen::ChartRequest request;
        request.year = item.value(QStringLiteral("year")).toInt();
        request.month = item.value(QStringLiteral("month")).toInt();
        request.day = item.value(QStringLiteral("day")).toInt();
        request.hour = item.value(QStringLiteral("hour")).toInt();
        request.minute = item.value(QStringLiteral("minute")).toInt();
        request.pan_type = pan_type;
        const auto result = qimen::compute_chart(request);
        expect(result.has_value(), field(id, QStringLiteral("compute_chart")).toStdString());
        if (!result) continue;
        const QJsonObject expected = item.value(QStringLiteral("expect")).toObject();

        checkString(result->ju_label, expected.value(QStringLiteral("ju_label")),
                    field(id, QStringLiteral("ju_label")));
        checkInt(result->ju_num, expected.value(QStringLiteral("ju_num")),
                 field(id, QStringLiteral("ju_num")));
        checkString(result->yin_yang, expected.value(QStringLiteral("yin_yang")),
                    field(id, QStringLiteral("yin_yang")));
        checkString(result->jieqi, expected.value(QStringLiteral("jieqi")),
                    field(id, QStringLiteral("jieqi")));
        checkString(result->yue_jiang, expected.value(QStringLiteral("yue_jiang")),
                    field(id, QStringLiteral("yue_jiang")));

        const std::array<std::string, 4> si_zhu = {
            result->si_zhu.year.gan_zhi, result->si_zhu.month.gan_zhi,
            result->si_zhu.day.gan_zhi, result->si_zhu.hour.gan_zhi};
        checkStrings(si_zhu, expected.value(QStringLiteral("si_zhu")).toArray(),
                     field(id, QStringLiteral("si_zhu")));
        const QJsonValue minute = expected.value(QStringLiteral("minute"));
        if (minute.isNull() || minute.isUndefined()) {
            expect(!result->si_zhu.minute.has_value(),
                   field(id, QStringLiteral("minute/absent")).toStdString());
        } else {
            expect(result->si_zhu.minute.has_value(),
                   field(id, QStringLiteral("minute/present")).toStdString());
            if (result->si_zhu.minute) {
                checkString(*result->si_zhu.minute, minute, field(id, QStringLiteral("minute")));
            }
        }
        checkString(result->xs.gz, expected.value(QStringLiteral("xs")),
                    field(id, QStringLiteral("xs")));
        checkString(result->kw.gz, expected.value(QStringLiteral("kw")),
                    field(id, QStringLiteral("kw")));

        const QJsonObject ma = expected.value(QStringLiteral("ma")).toObject();
        checkString(result->ma.zhi, ma.value(QStringLiteral("zhi")),
                    field(id, QStringLiteral("ma/zhi")));
        checkInt(result->ma.palace, ma.value(QStringLiteral("palace")),
                 field(id, QStringLiteral("ma/palace")));
        checkString(result->ma.position_id, ma.value(QStringLiteral("position_id")),
                    field(id, QStringLiteral("ma/position_id")));

        const QJsonObject zf = expected.value(QStringLiteral("zf")).toObject();
        checkString(result->zf.name, zf.value(QStringLiteral("name")),
                    field(id, QStringLiteral("zf/name")));
        checkString(result->zf.short_name, zf.value(QStringLiteral("short_name")),
                    field(id, QStringLiteral("zf/short_name")));
        checkInt(result->zf.palace, zf.value(QStringLiteral("palace")),
                 field(id, QStringLiteral("zf/palace")));
        const QJsonObject zs = expected.value(QStringLiteral("zs")).toObject();
        checkString(result->zs.name, zs.value(QStringLiteral("name")),
                    field(id, QStringLiteral("zs/name")));
        checkString(result->zs.short_name, zs.value(QStringLiteral("short_name")),
                    field(id, QStringLiteral("zs/short_name")));
        checkInt(result->zs.palace, zs.value(QStringLiteral("palace")),
                 field(id, QStringLiteral("zs/palace")));
        checkBool(result->is_fu_all, expected.value(QStringLiteral("is_fu_all")),
                  field(id, QStringLiteral("is_fu_all")));
        checkBool(result->is_y, expected.value(QStringLiteral("is_y")),
                  field(id, QStringLiteral("is_y")));
        checkInt(result->dgg, expected.value(QStringLiteral("dgg")), field(id, QStringLiteral("dgg")));
        checkInt(result->sgg, expected.value(QStringLiteral("sgg")), field(id, QStringLiteral("sgg")));
        checkInt(result->mg, expected.value(QStringLiteral("mg")), field(id, QStringLiteral("mg")));

        const QJsonObject palaces = expected.value(QStringLiteral("palaces")).toObject();
        for (int g = 1; g <= 9; ++g) {
            const QString path = QStringLiteral("palaces/%1").arg(g);
            const QJsonValue palace_value = palaces.value(QString::number(g));
            if (!palace_value.isObject()) {
                expect(!result->palaces[static_cast<std::size_t>(g)].has_value(),
                       field(id, path + QStringLiteral("/absent")).toStdString());
                continue;
            }
            expect(result->palaces[static_cast<std::size_t>(g)].has_value(),
                   field(id, path + QStringLiteral("/present")).toStdString());
            if (!result->palaces[static_cast<std::size_t>(g)]) continue;
            const qimen::PalaceResult& actual = *result->palaces[static_cast<std::size_t>(g)];
            const QJsonObject expected_palace = palace_value.toObject();
            checkString(actual.shen, expected_palace.value(QStringLiteral("shen")),
                        field(id, path + QStringLiteral("/shen")));
            checkString(actual.tian, expected_palace.value(QStringLiteral("tian")),
                        field(id, path + QStringLiteral("/tian")));
            checkString(actual.di, expected_palace.value(QStringLiteral("di")),
                        field(id, path + QStringLiteral("/di")));
            checkString(actual.xing, expected_palace.value(QStringLiteral("xing")),
                        field(id, path + QStringLiteral("/xing")));
            checkString(actual.men, expected_palace.value(QStringLiteral("men")),
                        field(id, path + QStringLiteral("/men")));
            checkString(actual.an_gan, expected_palace.value(QStringLiteral("an_gan")),
                        field(id, path + QStringLiteral("/an_gan")));
            checkBool(actual.kong, expected_palace.value(QStringLiteral("kong")),
                      field(id, path + QStringLiteral("/kong")));
            checkBool(actual.ma, expected_palace.value(QStringLiteral("ma")),
                      field(id, path + QStringLiteral("/ma")));
            checkBool(actual.tx, expected_palace.value(QStringLiteral("tx")),
                      field(id, path + QStringLiteral("/tx")));
            checkBool(actual.tm, expected_palace.value(QStringLiteral("tm")),
                      field(id, path + QStringLiteral("/tm")));
            checkBool(actual.dx, expected_palace.value(QStringLiteral("dx")),
                      field(id, path + QStringLiteral("/dx")));
            checkBool(actual.dm, expected_palace.value(QStringLiteral("dm")),
                      field(id, path + QStringLiteral("/dm")));
            checkBool(actual.mp, expected_palace.value(QStringLiteral("mp")),
                      field(id, path + QStringLiteral("/mp")));
        }
    }
}

void testShensha(const QJsonObject& root) {
    for (const QJsonValue& value : root.value(QStringLiteral("shensha")).toArray()) {
        const QJsonObject item = value.toObject();
        const QString id = item.value(QStringLiteral("id")).toString();
        qimen::BaZiRequest request;
        request.year = item.value(QStringLiteral("year")).toInt();
        request.month = item.value(QStringLiteral("month")).toInt();
        request.day = item.value(QStringLiteral("day")).toInt();
        request.hour = item.value(QStringLiteral("hour")).toInt();
        request.minute = item.value(QStringLiteral("minute")).toInt();
        request.gender = item.value(QStringLiteral("gender")).toString().toStdString();
        request.now_year = 2026;
        const auto bazi = qimen::compute_bazi(request);
        expect(bazi.has_value(), field(id, QStringLiteral("compute_bazi")).toStdString());
        if (!bazi) continue;
        const QJsonObject expected = item.value(QStringLiteral("expect")).toObject();
        std::vector<std::string> pillars;
        pillars.reserve(bazi->pillars.size());
        for (const auto& pillar : bazi->pillars) pillars.push_back(pillar.gz);
        checkStrings(pillars, expected.value(QStringLiteral("pillars")).toArray(),
                     field(id, QStringLiteral("pillars")));

        const std::string yun_gz = item.value(QStringLiteral("yun_gz")).toString().toStdString();
        const std::string ln_gz = item.value(QStringLiteral("ln_gz")).toString().toStdString();
        const auto sha = qimen::compute_shensha(bazi->pillars, request.gender, yun_gz, ln_gz);
        const QJsonArray pillar_sha = expected.value(QStringLiteral("pillar_sha")).toArray();
        for (int i = 0; i < 4; ++i) {
            if (i >= pillar_sha.size()) break;
            checkStrings(sha[static_cast<std::size_t>(i)], pillar_sha.at(i).toArray(),
                         field(id, QStringLiteral("pillar_sha/%1").arg(i)));
        }
        checkStrings(sha[4], expected.value(QStringLiteral("yun_sha")).toArray(),
                     field(id, QStringLiteral("yun_sha")));
        checkStrings(sha[5], expected.value(QStringLiteral("ln_sha")).toArray(),
                     field(id, QStringLiteral("ln_sha")));
    }
}

void testJinkou(const QJsonObject& root) {
    for (const QJsonValue& value : root.value(QStringLiteral("jinkou")).toArray()) {
        const QJsonObject item = value.toObject();
        const QString id = item.value(QStringLiteral("id")).toString();
        qimen::ChartDataOptions options;
        options.time = {
            item.value(QStringLiteral("year")).toInt(),
            item.value(QStringLiteral("month")).toInt(),
            item.value(QStringLiteral("day")).toInt(),
            item.value(QStringLiteral("hour")).toInt(),
            item.value(QStringLiteral("minute")).toInt(), 0};
        options.pan_type = qimen::PanType::Shi;
        const int mode = item.value(QStringLiteral("yue_jiang_mode")).toInt();
        std::optional<int> difen;
        const QJsonValue difen_value = item.value(QStringLiteral("difen"));
        if (difen_value.isDouble()) difen = difen_value.toInt();
        const auto chart = qimen::create_jinkou_panel(options, mode, difen);
        expect(chart.has_value() && chart->jin_kou.has_value(),
               field(id, QStringLiteral("create_jinkou_panel")).toStdString());
        if (!chart || !chart->jin_kou) continue;
        const qimen::JinKouPan& actual = *chart->jin_kou;
        const QJsonObject expected = item.value(QStringLiteral("expect")).toObject();

        checkStrings(actual.si_zhu, expected.value(QStringLiteral("si_zhu")).toArray(),
                     field(id, QStringLiteral("si_zhu")));
        checkString(actual.yue_jiang, expected.value(QStringLiteral("yue_jiang")),
                    field(id, QStringLiteral("yue_jiang")));
        checkString(actual.yue_jiang_name, expected.value(QStringLiteral("yue_jiang_name")),
                    field(id, QStringLiteral("yue_jiang_name")));
        checkString(actual.day_night, expected.value(QStringLiteral("day_night")),
                    field(id, QStringLiteral("day_night")));
        checkString(actual.gui_ren_zhi, expected.value(QStringLiteral("gui_ren_zhi")),
                    field(id, QStringLiteral("gui_ren_zhi")));
        checkString(actual.gui_ren_dir, expected.value(QStringLiteral("gui_ren_dir")),
                    field(id, QStringLiteral("gui_ren_dir")));
        checkInt(actual.current_index, expected.value(QStringLiteral("current_index")),
                 field(id, QStringLiteral("current_index")));
        checkString(actual.wang_wu_xing, expected.value(QStringLiteral("wang_wu_xing")),
                    field(id, QStringLiteral("wang_wu_xing")));
        checkStrings(actual.kong4, expected.value(QStringLiteral("kong4")).toArray(),
                     field(id, QStringLiteral("kong4")));
        checkStrings(actual.wu_dong, expected.value(QStringLiteral("wu_dong")).toArray(),
                     field(id, QStringLiteral("wu_dong")));
        checkStrings(actual.san_dong, expected.value(QStringLiteral("san_dong")).toArray(),
                     field(id, QStringLiteral("san_dong")));

        const QJsonArray houses = expected.value(QStringLiteral("houses")).toArray();
        expect(houses.size() == 12, field(id, QStringLiteral("houses/size")).toStdString());
        for (int i = 0; i < 12 && i < houses.size(); ++i) {
            const QString path = QStringLiteral("houses/%1").arg(i);
            const QJsonObject house = houses.at(i).toObject();
            const qimen::JinKouCourse& actual_house =
                actual.houses[static_cast<std::size_t>(i)];
            checkInt(actual_house.di_fen_index, house.value(QStringLiteral("di_fen_index")),
                     field(id, path + QStringLiteral("/di_fen_index")));
            checkString(actual_house.di_fen_zhi, house.value(QStringLiteral("di_fen_zhi")),
                        field(id, path + QStringLiteral("/di_fen_zhi")));
            checkString(actual_house.di_fen_gan, house.value(QStringLiteral("di_fen_gan")),
                        field(id, path + QStringLiteral("/di_fen_gan")));
            checkInt(actual_house.jiang_zhi_index, house.value(QStringLiteral("jiang_zhi_index")),
                     field(id, path + QStringLiteral("/jiang_zhi_index")));
            checkString(actual_house.ren_yuan, house.value(QStringLiteral("ren_yuan")),
                        field(id, path + QStringLiteral("/ren_yuan")));
            checkString(actual_house.ren_wu_xing, house.value(QStringLiteral("ren_wu_xing")),
                        field(id, path + QStringLiteral("/ren_wu_xing")));
            checkString(actual_house.ren_wang_shuai,
                        house.value(QStringLiteral("ren_wang_shuai")),
                        field(id, path + QStringLiteral("/ren_wang_shuai")));
            checkString(actual_house.gui_shen, house.value(QStringLiteral("gui_shen")),
                        field(id, path + QStringLiteral("/gui_shen")));
            checkString(actual_house.gui_gan_zhi, house.value(QStringLiteral("gui_gan_zhi")),
                        field(id, path + QStringLiteral("/gui_gan_zhi")));
            checkString(actual_house.gui_cheng_zhi, house.value(QStringLiteral("gui_cheng_zhi")),
                        field(id, path + QStringLiteral("/gui_cheng_zhi")));
            checkString(actual_house.gui_wu_xing, house.value(QStringLiteral("gui_wu_xing")),
                        field(id, path + QStringLiteral("/gui_wu_xing")));
            checkString(actual_house.gui_wang_shuai,
                        house.value(QStringLiteral("gui_wang_shuai")),
                        field(id, path + QStringLiteral("/gui_wang_shuai")));
            checkString(actual_house.jiang_shen, house.value(QStringLiteral("jiang_shen")),
                        field(id, path + QStringLiteral("/jiang_shen")));
            checkString(actual_house.jiang_gan_zhi, house.value(QStringLiteral("jiang_gan_zhi")),
                        field(id, path + QStringLiteral("/jiang_gan_zhi")));
            checkString(actual_house.jiang_wu_xing, house.value(QStringLiteral("jiang_wu_xing")),
                        field(id, path + QStringLiteral("/jiang_wu_xing")));
            checkString(actual_house.jiang_wang_shuai,
                        house.value(QStringLiteral("jiang_wang_shuai")),
                        field(id, path + QStringLiteral("/jiang_wang_shuai")));
            checkString(actual_house.di_fen_wang_shuai,
                        house.value(QStringLiteral("difen_wang_shuai")),
                        field(id, path + QStringLiteral("/difen_wang_shuai")));
            checkInt(actual_house.yong_wei, house.value(QStringLiteral("yong_wei")),
                     field(id, path + QStringLiteral("/yong_wei")));
        }
    }
}

void testShanxiang(const QJsonObject& root) {
    for (const QJsonValue& value : root.value(QStringLiteral("shanxiang")).toArray()) {
        const QJsonObject item = value.toObject();
        const QString id = item.value(QStringLiteral("id")).toString();
        const int degree = item.value(QStringLiteral("degree")).toInt();
        const int year = item.value(QStringLiteral("year")).toInt();
        const auto actual_items = qimen::compute_shanxiang(degree, year);
        const QJsonArray expected_items =
            item.value(QStringLiteral("expect")).toObject().value(QStringLiteral("items")).toArray();
        expect(actual_items.size() == 13,
               field(id, QStringLiteral("items/size")).toStdString());
        expect(expected_items.size() == 13,
               field(id, QStringLiteral("expect/items/size")).toStdString());
        for (int i = 0; i < 13 && i < static_cast<int>(actual_items.size()) &&
                        i < expected_items.size(); ++i) {
            const QString path = QStringLiteral("items/%1").arg(i);
            const QJsonObject expected_item = expected_items.at(i).toObject();
            const qimen::ShanXiangItem& actual = actual_items[static_cast<std::size_t>(i)];
            checkInt(actual.deg, expected_item.value(QStringLiteral("deg")),
                     field(id, path + QStringLiteral("/deg")));
            checkInt(actual.deg_start, expected_item.value(QStringLiteral("deg_start")),
                     field(id, path + QStringLiteral("/deg_start")));
            checkInt(actual.deg_end, expected_item.value(QStringLiteral("deg_end")),
                     field(id, path + QStringLiteral("/deg_end")));
            checkString(actual.sx_name, expected_item.value(QStringLiteral("sx_name")),
                        field(id, path + QStringLiteral("/sx_name")));
            checkString(actual.sx_year_gan, expected_item.value(QStringLiteral("sx_year_gan")),
                        field(id, path + QStringLiteral("/sx_year_gan")));
            checkString(actual.sx_year_zhi, expected_item.value(QStringLiteral("sx_year_zhi")),
                        field(id, path + QStringLiteral("/sx_year_zhi")));
            checkString(actual.sx_shi_zhu, expected_item.value(QStringLiteral("sx_shi_zhu")),
                        field(id, path + QStringLiteral("/sx_shi_zhu")));
            checkStrings(actual.sx_shi_zhu_parts,
                         expected_item.value(QStringLiteral("sx_shi_zhu_parts")).toArray(),
                         field(id, path + QStringLiteral("/sx_shi_zhu_parts")));
            checkString(actual.ju_label, expected_item.value(QStringLiteral("ju_label")),
                        field(id, path + QStringLiteral("/ju_label")));
            checkString(actual.xun_shou_gz, expected_item.value(QStringLiteral("xun_shou_gz")),
                        field(id, path + QStringLiteral("/xun_shou_gz")));
            checkString(actual.kong_wang_str,
                        expected_item.value(QStringLiteral("kong_wang_str")),
                        field(id, path + QStringLiteral("/kong_wang_str")));
            checkString(actual.ma_str, expected_item.value(QStringLiteral("ma_str")),
                        field(id, path + QStringLiteral("/ma_str")));
            checkInt(actual.ma_gong, expected_item.value(QStringLiteral("ma_gong")),
                     field(id, path + QStringLiteral("/ma_gong")));
            checkString(actual.ma_pos_id, expected_item.value(QStringLiteral("ma_pos_id")),
                        field(id, path + QStringLiteral("/ma_pos_id")));
            checkString(actual.zhi_fu, expected_item.value(QStringLiteral("zhi_fu")),
                        field(id, path + QStringLiteral("/zhi_fu")));
            checkString(actual.zhi_shi, expected_item.value(QStringLiteral("zhi_shi")),
                        field(id, path + QStringLiteral("/zhi_shi")));
            checkString(actual.sx_hq, expected_item.value(QStringLiteral("sx_hq")),
                        field(id, path + QStringLiteral("/sx_hq")));

            const QJsonObject palaces =
                expected_item.value(QStringLiteral("palaces")).toObject();
            const QJsonObject kong_palaces =
                expected_item.value(QStringLiteral("kong_palaces")).toObject();
            const QJsonObject expectations =
                expected_item.value(QStringLiteral("expectations")).toObject();
            for (int g = 1; g <= 9; ++g) {
                if (g == 5) continue;
                const QString palace_label =
                    id + QStringLiteral("/") + path + QStringLiteral("/palaces/") +
                    QString::number(g);
                const QJsonObject expected_palace =
                    palaces.value(QString::number(g)).toObject();
                const qimen::ShanXiangPalace& actual_palace =
                    actual.palaces[static_cast<std::size_t>(g)];
                checkString(actual_palace.shen,
                            expected_palace.value(QStringLiteral("shen")),
                            palace_label + QStringLiteral("/shen"));
                checkString(actual_palace.tian,
                            expected_palace.value(QStringLiteral("tian")),
                            palace_label + QStringLiteral("/tian"));
                checkString(actual_palace.di,
                            expected_palace.value(QStringLiteral("di")),
                            palace_label + QStringLiteral("/di"));
                checkString(actual_palace.xing,
                            expected_palace.value(QStringLiteral("xing")),
                            palace_label + QStringLiteral("/xing"));
                checkString(actual_palace.men,
                            expected_palace.value(QStringLiteral("men")),
                            palace_label + QStringLiteral("/men"));
                checkString(actual_palace.an_gan,
                            expected_palace.value(QStringLiteral("an_gan")),
                            palace_label + QStringLiteral("/an_gan"));
                checkBool(actual_palace.is_men_po,
                          expected_palace.value(QStringLiteral("is_men_po")),
                          palace_label + QStringLiteral("/is_men_po"));
                checkBool(actual.kong_palaces[static_cast<std::size_t>(g)],
                          kong_palaces.value(QString::number(g)),
                          palace_label + QStringLiteral("/kong"));
                const QJsonObject expected_expectation =
                    expectations.value(QString::number(g)).toObject();
                const qimen::ShanXiangExpect& actual_expectation =
                    actual.expectations[static_cast<std::size_t>(g)];
                checkString(actual_expectation.shen,
                            expected_expectation.value(QStringLiteral("shen")),
                            palace_label + QStringLiteral("/expect/shen"));
                checkString(actual_expectation.tian,
                            expected_expectation.value(QStringLiteral("tian")),
                            palace_label + QStringLiteral("/expect/tian"));
                checkString(actual_expectation.di,
                            expected_expectation.value(QStringLiteral("di")),
                            palace_label + QStringLiteral("/expect/di"));
                checkString(actual_expectation.xing,
                            expected_expectation.value(QStringLiteral("xing")),
                            palace_label + QStringLiteral("/expect/xing"));
                checkString(actual_expectation.men,
                            expected_expectation.value(QStringLiteral("men")),
                            palace_label + QStringLiteral("/expect/men"));
            }
        }
    }
}

void testChuanren(const QJsonObject& root) {
    for (const QJsonValue& value : root.value(QStringLiteral("chuanren")).toArray()) {
        const QJsonObject item = value.toObject();
        const QString id = item.value(QStringLiteral("id")).toString();
        qimen::ChuanRenRequest request;
        request.year = item.value(QStringLiteral("year")).toInt();
        request.month = item.value(QStringLiteral("month")).toInt();
        request.day = item.value(QStringLiteral("day")).toInt();
        request.hour = item.value(QStringLiteral("hour")).toInt();
        request.minute = item.value(QStringLiteral("minute")).toInt();
        request.shi_ke = item.value(QStringLiteral("shi_ke")).toString().toStdString();
        request.zi_ju = item.value(QStringLiteral("zi_ju")).toString().toStdString();
        request.gui_ren = item.value(QStringLiteral("gui_ren")).toString().toStdString();
        if (item.value(QStringLiteral("yong_shen")).isString()) {
            request.yong_shen = item.value(QStringLiteral("yong_shen")).toString().toStdString();
        }
        if (item.value(QStringLiteral("nian_ming")).isString()) {
            request.nian_ming = item.value(QStringLiteral("nian_ming")).toString().toStdString();
        }
        const auto result = qimen::compute_chuanren(request);
        expect(result.has_value(),
               field(id, QStringLiteral("compute_chuanren")).toStdString());
        if (!result) continue;
        const QJsonObject expected = item.value(QStringLiteral("expect")).toObject();
        checkString(result->gongli, expected.value(QStringLiteral("gongli")),
                    field(id, QStringLiteral("gongli")));
        checkString(result->sizhu, expected.value(QStringLiteral("sizhu")),
                    field(id, QStringLiteral("sizhu")));
        checkString(result->jieqi, expected.value(QStringLiteral("jieqi")),
                    field(id, QStringLiteral("jieqi")));
        checkString(result->ju_label, expected.value(QStringLiteral("ju_label")),
                    field(id, QStringLiteral("ju_label")));
        checkString(result->zhi_fu, expected.value(QStringLiteral("zhi_fu")),
                    field(id, QStringLiteral("zhi_fu")));
        checkString(result->zhi_shi, expected.value(QStringLiteral("zhi_shi")),
                    field(id, QStringLiteral("zhi_shi")));
        checkString(result->xun_shou, expected.value(QStringLiteral("xun_shou")),
                    field(id, QStringLiteral("xun_shou")));
        checkString(result->kong_wang, expected.value(QStringLiteral("kong_wang")),
                    field(id, QStringLiteral("kong_wang")));
        checkString(result->ma_xing, expected.value(QStringLiteral("ma_xing")),
                    field(id, QStringLiteral("ma_xing")));
        checkString(result->ri_gz, expected.value(QStringLiteral("ri_gz")),
                    field(id, QStringLiteral("ri_gz")));

        const QJsonObject yue_jiang = expected.value(QStringLiteral("yue_jiang")).toObject();
        checkInt(result->yue_jiang.idx, yue_jiang.value(QStringLiteral("idx")),
                 field(id, QStringLiteral("yue_jiang/idx")));
        checkString(result->yue_jiang.name, yue_jiang.value(QStringLiteral("name")),
                    field(id, QStringLiteral("yue_jiang/name")));
        checkString(result->yue_jiang.zhi, yue_jiang.value(QStringLiteral("zhi")),
                    field(id, QStringLiteral("yue_jiang/zhi")));
        checkOptionalSlots(result->tian_pan,
                           expected.value(QStringLiteral("tian_pan")).toArray(),
                           field(id, QStringLiteral("tian_pan")));
        checkOptionalSlots(result->tian_gans,
                           expected.value(QStringLiteral("tian_gans")).toArray(),
                           field(id, QStringLiteral("tian_gans")));

        const QJsonObject gui_ren = expected.value(QStringLiteral("gui_ren")).toObject();
        checkString(result->gui_ren.zhi, gui_ren.value(QStringLiteral("zhi")),
                    field(id, QStringLiteral("gui_ren/zhi")));
        checkInt(result->gui_ren.pos, gui_ren.value(QStringLiteral("pos")),
                 field(id, QStringLiteral("gui_ren/pos")));
        checkOptionalSlots(result->tian_jiangs,
                           expected.value(QStringLiteral("tian_jiangs")).toArray(),
                           field(id, QStringLiteral("tian_jiangs")));
        checkStrings(result->duty_by_branch, expected.value(QStringLiteral("duty")).toArray(),
                     field(id, QStringLiteral("duty")));

        checkInt(result->shi_zhi, expected.value(QStringLiteral("shi_zhi")),
                 field(id, QStringLiteral("shi_zhi")));
        checkString(result->shi_zhi_name, expected.value(QStringLiteral("shi_zhi_name")),
                    field(id, QStringLiteral("shi_zhi_name")));
        checkString(result->shi_ke, expected.value(QStringLiteral("shi_ke")),
                    field(id, QStringLiteral("shi_ke")));
        checkString(result->ke_gz_str, expected.value(QStringLiteral("ke_gz_str")),
                    field(id, QStringLiteral("ke_gz_str")));
        const QJsonArray tgsz = expected.value(QStringLiteral("tgsz")).toArray();
        const QJsonArray dzsz = expected.value(QStringLiteral("dzsz")).toArray();
        expect(tgsz.size() == 4 && dzsz.size() == 4,
               field(id, QStringLiteral("tgsz/dzsz/size")).toStdString());
        for (int i = 0; i < 4; ++i) {
            if (i < tgsz.size()) {
                checkString(result->tgsz[static_cast<std::size_t>(i + 1)], tgsz.at(i),
                            field(id, QStringLiteral("tgsz/%1").arg(i + 1)));
            }
            if (i < dzsz.size()) {
                checkString(result->dzsz[static_cast<std::size_t>(i + 1)], dzsz.at(i),
                            field(id, QStringLiteral("dzsz/%1").arg(i + 1)));
            }
        }
        checkBool(result->is_fu_yin, expected.value(QStringLiteral("is_fu_yin")),
                  field(id, QStringLiteral("is_fu_yin")));
        const QJsonObject shi_yun_ming =
            expected.value(QStringLiteral("shi_yun_ming")).toObject();
        checkString(result->shi_yun_ming.shi, shi_yun_ming.value(QStringLiteral("shi")),
                    field(id, QStringLiteral("shi_yun_ming/shi")));
        checkString(result->shi_yun_ming.yun, shi_yun_ming.value(QStringLiteral("yun")),
                    field(id, QStringLiteral("shi_yun_ming/yun")));
        checkString(result->shi_yun_ming.ming, shi_yun_ming.value(QStringLiteral("ming")),
                    field(id, QStringLiteral("shi_yun_ming/ming")));
        const QJsonValue custom_ju = expected.value(QStringLiteral("custom_ju"));
        if (custom_ju.isNull()) {
            expect(!result->custom_ju.has_value(),
                   field(id, QStringLiteral("custom_ju/absent")).toStdString());
        } else {
            expect(result->custom_ju.has_value(),
                   field(id, QStringLiteral("custom_ju/present")).toStdString());
            if (result->custom_ju) {
                const QJsonObject expected_ju = custom_ju.toObject();
                checkString(result->custom_ju->yin_yang,
                            expected_ju.value(QStringLiteral("yin_yang")),
                            field(id, QStringLiteral("custom_ju/yin_yang")));
                checkInt(result->custom_ju->number,
                         expected_ju.value(QStringLiteral("number")),
                         field(id, QStringLiteral("custom_ju/number")));
            }
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QJsonObject root = loadOracle();
    if (!root.isEmpty()) {
        testQimenSection(root, QStringLiteral("qimenShi"), qimen::PanType::Shi);
        testQimenSection(root, QStringLiteral("qimenKe"), qimen::PanType::Ke);
        testShanxiang(root);
        testChuanren(root);
        testShensha(root);
        testJinkou(root);
    }
    if (failures == 0) {
        std::cout << "qimen_rule_oracle_tests: all passed\n";
        return 0;
    }
    std::cerr << "qimen_rule_oracle_tests: " << failures << " failure(s)\n";
    return 1;
}
