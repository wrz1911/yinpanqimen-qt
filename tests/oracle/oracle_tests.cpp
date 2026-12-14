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
#include "qimen/engine/jinkou.h"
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

void testQimenShi(const QJsonObject& root) {
    for (const QJsonValue& value : root.value(QStringLiteral("qimenShi")).toArray()) {
        const QJsonObject item = value.toObject();
        const QString id = item.value(QStringLiteral("id")).toString();
        qimen::ChartRequest request;
        request.year = item.value(QStringLiteral("year")).toInt();
        request.month = item.value(QStringLiteral("month")).toInt();
        request.day = item.value(QStringLiteral("day")).toInt();
        request.hour = item.value(QStringLiteral("hour")).toInt();
        request.minute = item.value(QStringLiteral("minute")).toInt();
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

}  // namespace

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QJsonObject root = loadOracle();
    if (!root.isEmpty()) {
        testQimenShi(root);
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
