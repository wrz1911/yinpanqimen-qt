#!/usr/bin/env node
'use strict';

// 用旧 JS 独立实现生成 tests/data/rule_oracle.json。
// 用法：
//   DAOJIAYINPAN_ROOT=/path/to/daojiayinpan node tools/gen_rule_oracle.cjs [输出路径]
//
// JS 仓库不进入本项目，生成结果冻结为 JSON，测试不依赖 Node 或网络。

const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const crypto = require('node:crypto');
const { execFileSync } = require('node:child_process');

function usage() {
    return '用法: DAOJIAYINPAN_ROOT=/path/to/daojiayinpan ' +
        'node tools/gen_rule_oracle.cjs [输出路径]';
}

const jsRoot = process.env.DAOJIAYINPAN_ROOT;
if (!jsRoot) {
    console.error(usage());
    process.exit(2);
}
const outputPath = process.argv[2]
    ? path.resolve(process.argv[2])
    : path.join(__dirname, '..', 'tests', 'data', 'rule_oracle.json');

const chain = new Proxy(function () {}, {
    get: () => chain,
    set: () => true,
    apply: () => chain,
    construct: () => chain,
});
const el = new Proxy({
    style: {},
    classList: { add() {}, remove() {}, toggle() {} },
    addEventListener() {},
    appendChild() {},
    setAttribute() {},
    getAttribute() { return ''; },
    querySelector() { return el; },
    querySelectorAll() { return []; },
    getContext() { return chain; },
}, { get: (target, key) => (key in target ? target[key] : chain) });

// 旧 JS 的 baziChart 用 new Date() 求当前大运；冻结到 2026-12-14 保证复现。
const oracleNow = new Date(2026, 11, 14, 12, 0, 0);
const oracleNowYear = 2026;
class OracleDate extends Date {
    constructor(...args) {
        if (args.length === 0) super(oracleNow.getTime());
        else super(...args);
    }
    static now() { return oracleNow.getTime(); }
}

const ctx = {
    console, setTimeout, clearTimeout, setInterval, clearInterval,
    Date: OracleDate, Math, JSON, parseInt, parseFloat, isNaN, isFinite,
    String, Number, Boolean, Array, Object, RegExp, Error, Promise, Map, Set,
};
ctx.window = ctx;
ctx.globalThis = ctx;
ctx.self = ctx;
ctx.localStorage = { getItem: () => null, setItem() {}, removeItem() {} };
ctx.sessionStorage = { getItem: () => null, setItem() {}, removeItem() {} };
ctx.navigator = {
    userAgent: 'node', platform: 'linux',
    clipboard: { writeText: async () => {} },
};
ctx.location = { href: 'http://localhost/' };
ctx.document = {
    getElementById: () => el, createElement: () => el, querySelector: () => el,
    querySelectorAll: () => [], addEventListener() {}, body: el, head: el,
    documentElement: el, execCommand() { return true; }, createTextRange() { return {}; },
};
ctx.addEventListener = () => {};
ctx.matchMedia = () => ({ matches: false, addEventListener() {} });
for (const name of ['Option', 'Image', 'Audio', 'HTMLElement', 'HTMLCanvasElement',
    'Event', 'CustomEvent', 'MouseEvent', 'KeyboardEvent', 'Blob', 'File',
    'FileReader', 'FormData', 'URL', 'Worker', 'ResizeObserver',
    'IntersectionObserver', 'MutationObserver', 'getComputedStyle', 'btoa', 'atob']) {
    ctx[name] = ctx[name] || function () { return el; };
}
ctx.requestAnimationFrame = cb => setTimeout(() => cb(0), 0);
vm.createContext(ctx);

const engineFiles = [
    'tyme4j-browser.js',
    'qimen_constants.js',
    'qimen_engine_min.js',
    'qimen_bazi.js',
    'qimen_chuanren.js',
    'qimen_mingli.js',
    'yinpan_app.js',
];
const load = file => vm.runInContext(
    fs.readFileSync(path.join(jsRoot, 'qimen_app/js', file), 'utf8'), ctx, { filename: file });
load('tyme4j-browser.js');
ctx.tyme4j = ctx.tyme;
for (const file of engineFiles.slice(1)) load(file);

const wxName = n => ['', '水', '木', '火', '土', '金'][n] || '';
const plainText = value => value == null
    ? null
    : String(value).replace(/<[^>]*>/g, '').replace(/[\s\u3000]+/g, '');
const sha256 = file => crypto.createHash('sha256')
    .update(fs.readFileSync(path.join(jsRoot, 'qimen_app/js', file))).digest('hex');
const jsCommit = execFileSync('git', ['-C', jsRoot, 'rev-parse', 'HEAD'], { encoding: 'utf8' }).trim();
const jsStatus = execFileSync('git', ['-C', jsRoot, 'status', '--porcelain'], { encoding: 'utf8' }).trim();
if (jsStatus) {
    console.error('警告：旧 JS 仓库有未提交改动；fixture 以 source.files 的 SHA-256 为准。');
}

const qimenInputs = [
    { id: 'manual-a', year: 2026, month: 5, day: 23, hour: 15, minute: 0 },
    { id: 'manual-b', year: 2026, month: 7, day: 23, hour: 19, minute: 0 },
    { id: 'manual-c', year: 2026, month: 5, day: 23, hour: 7, minute: 30 },
    { id: 'late-zi', year: 2025, month: 1, day: 1, hour: 23, minute: 30 },
    { id: 'leap-day', year: 2024, month: 2, day: 29, hour: 12, minute: 30 },
    { id: 'winter-solstice', year: 2026, month: 12, day: 22, hour: 0, minute: 0 },
];
function qimenExpect(r) {
    const palaces = {};
    for (const g of [1, 2, 3, 4, 6, 7, 8, 9]) {
        const p = r.pals[g];
        palaces[String(g)] = {
            shen: p.shen, tian: p.tian, di: p.di, xing: p.xing, men: p.men,
            an_gan: p.anGan, kong: !!p.kong, ma: !!p.ma, tx: !!p.tx,
            tm: !!p.tm, dx: !!p.dx, dm: !!p.dm, mp: !!p.mp,
        };
    }
    return {
        ju_label: r.juLabel, ju_num: r.juNum, yin_yang: r.yinYang,
        jieqi: r.jieqi, yue_jiang: r.yueJiang,
        si_zhu: [r.sizhu.y.ganZhi, r.sizhu.m.ganZhi, r.sizhu.d.ganZhi, r.sizhu.h.ganZhi],
        minute: plainText(r.sizhu.minute),
        xs: r.xs.gz, kw: r.kw.gz,
        ma: { zhi: r.ma.z, palace: r.ma.g, position_id: r.ma.p },
        zf: { name: r.zf.n, short_name: r.zf.s, palace: r.zf.g },
        zs: { name: r.zs.n, short_name: r.zs.s, palace: r.zs.g },
        is_fu_all: !!r.isFuAll, is_y: !!r.isY, dgg: r.dgg, sgg: r.sgg, mg: r.mg,
        palaces,
    };
}

function qimenCases(inputs, panType) {
    return inputs.map(t => {
        const r = ctx.qimenChart({ ...t, panType });
        return {
            id: t.id, year: t.year, month: t.month, day: t.day, hour: t.hour, minute: t.minute,
            expect: qimenExpect(r),
        };
    });
}

const qimenShi = qimenCases(qimenInputs, 1);
const qimenKeInputs = [
    { id: 'ke-2026-05-23-1500', year: 2026, month: 5, day: 23, hour: 15, minute: 0 },
    { id: 'ke-2026-07-23-1900', year: 2026, month: 7, day: 23, hour: 19, minute: 30 },
    { id: 'ke-2025-01-01-2330', year: 2025, month: 1, day: 1, hour: 23, minute: 30 },
];
const qimenKe = qimenCases(qimenKeInputs, 2);

const shanxiangInputs = [
    { id: 'shanxiang-123-2026', degree: 123, year: 2026 },
    { id: 'shanxiang-0-2024', degree: 0, year: 2024 },
    { id: 'shanxiang-359-2025', degree: 359, year: 2025 },
];
const shanxiang = shanxiangInputs.map(t => {
    const items = ctx.shanxiangChart(t.degree, t.year).map(it => {
        const palaces = {};
        const expectations = {};
        const kong = {};
        for (const g of [1, 2, 3, 4, 6, 7, 8, 9]) {
            const p = it.palsT['gong' + g] || {};
            palaces[String(g)] = {
                shen: p.shen || '', tian: p.tian || '', di: p.di || '',
                xing: p.xing || '', men: p.men || '', an_gan: p.anGan || '',
                is_men_po: !!p.isMenPo,
            };
            const e = it._exp[g] || {};
            expectations[String(g)] = {
                shen: e.shen || '', tian: e.tian || '', di: e.di || '',
                xing: e.xing || '', men: e.men || '',
            };
            kong[String(g)] = !!it.kongGongsT[g];
        }
        return {
            deg: it.deg, deg_start: it.degStart, deg_end: it.degEnd,
            sx_name: it.sxName, sx_year_gan: it.sxYearGan, sx_year_zhi: it.sxYearZhi,
            sx_shi_zhu: it.sxShiZhu, sx_shi_zhu_parts: it.sxShiZhuParts,
            ju_label: it.juLabel, xun_shou_gz: it.xunShouGZ,
            kong_wang_str: it.kongWangStr, ma_str: it.maStr,
            ma_gong: it.maGong, ma_pos_id: it.maPosId,
            zhi_fu: it.zhiFu, zhi_shi: it.zhiShi, sx_hq: it.sxHq,
            palaces, kong_palaces: kong, expectations,
        };
    });
    return {
        id: t.id, degree: t.degree, year: t.year, expect: { items },
    };
});

const chuanrenInputs = [
    { id: 'chuanren-2026-05-23-1500', year: 2026, month: 5, day: 23, hour: 15, minute: 0,
      shi_ke: '时家', zi_ju: '自动', gui_ren: '阳贵' },
    { id: 'chuanren-2026-05-23-1500-ke', year: 2026, month: 5, day: 23, hour: 15, minute: 0,
      shi_ke: '刻家', zi_ju: '自动', gui_ren: '阴贵' },
    { id: 'chuanren-2026-05-23-1500-zi', year: 2026, month: 5, day: 23, hour: 15, minute: 0,
      shi_ke: '时家', zi_ju: '阴3', gui_ren: '阳贵' },
    { id: 'chuanren-2025-01-01-2330-ys', year: 2025, month: 1, day: 1, hour: 23, minute: 30,
      shi_ke: '时家', zi_ju: '自动', gui_ren: '阴贵', yong_shen: '甲子', nian_ming: '甲子' },
];
const chuanren = chuanrenInputs.map(t => {
    const options = {
        year: t.year, month: t.month, day: t.day, hour: t.hour, minute: t.minute,
        shiKe: t.shi_ke, ziJu: t.zi_ju, guiRen: t.gui_ren,
    };
    if (t.yong_shen !== undefined) options.yongShen = t.yong_shen;
    if (t.nian_ming !== undefined) options.nianMing = t.nian_ming;
    const r = ctx.chuanRenChart(options);
    const duty = [];
    for (const zhi of ['子', '丑', '寅', '卯', '辰', '巳', '午', '未', '申', '酉', '戌', '亥']) {
        duty.push(r.dutyMap[zhi]);
    }
    const textArray = arr => arr.slice(1).map(value => value == null ? '' : value);
    return {
        id: t.id, year: t.year, month: t.month, day: t.day, hour: t.hour, minute: t.minute,
        shi_ke: t.shi_ke, zi_ju: t.zi_ju, gui_ren: t.gui_ren,
        yong_shen: t.yong_shen === undefined ? null : t.yong_shen,
        nian_ming: t.nian_ming === undefined ? null : t.nian_ming,
        expect: {
            gongli: r.gongli, sizhu: r.sizhu, jieqi: r.jieqi,
            ju_label: r.juLabel, zhi_fu: r.zhiFu, zhi_shi: r.zhiShi,
            xun_shou: r.xunShou, kong_wang: r.kongWang, ma_xing: r.maXing,
            ri_gz: r.riGz,
            yue_jiang: { idx: r.yueJiang.idx, name: r.yueJiang.name, zhi: r.yueJiang.zhi },
            tian_pan: r.tianPan.slice(1), tian_gans: r.tianGans.slice(1),
            gui_ren: { zhi: r.guiRen.zhi, pos: r.guiRen.pos },
            tian_jiangs: r.tianJiangs.slice(1), duty,
            shi_zhi: r.shiZhi, shi_zhi_name: r.shiZhiName, shi_ke: r.shiKe,
            ke_gz_str: r.keGzStr, tgsz: textArray(r.tgsz), dzsz: textArray(r.dzsz),
            is_fu_yin: r.isFuYin,
            shi_yun_ming: { shi: r.shiYunMing.shi, yun: r.shiYunMing.yun, ming: r.shiYunMing.ming },
            custom_ju: r.customJu
                ? { yin_yang: r.customJu.yinYang, number: r.customJu.number } : null,
        },
    };
});

const mingliInputs = [
    { id: 'mingli-1990-male', year: 1990, month: 5, day: 12, hour: 8, minute: 0,
      gender: '男', name: '测试' },
    { id: 'mingli-2000-female-latezi', year: 2000, month: 1, day: 1, hour: 23, minute: 0,
      gender: '女', name: '' },
    { id: 'mingli-2024-female-leap', year: 2024, month: 2, day: 29, hour: 6, minute: 0,
      gender: '女', name: '闰日' },
];

function mapBaziPillar(p) {
    return {
        gz: p.gz, gan: p.gan, zhi: p.zhi, shi_shen: p.shiShen,
        cang: p.cang.map(c => ({ gan: c.gan, shen: c.shen })),
        na_yin: p.naYin, di_shi: p.diShi, zi_zuo: p.ziZuo, kong: p.kong,
    };
}

function mapBaziDayunStep(d) {
    return {
        gz: d.gz, gan: d.gan, zhi: d.zhi, year: d.year,
        si_shen: d.siShen, liu_nian: d.liunian || [],
    };
}

function mapBaziFortune(f) {
    return {
        year: f.year, gz: f.gz, age: f.age, gan: f.gan, zhi: f.zhi,
        si_shen: f.siShen,
    };
}

const mingli = mingliInputs.map(t => {
    const m = ctx.mingliChart({
        year: t.year, month: t.month, day: t.day, hour: t.hour, minute: t.minute,
        gender: t.gender, name: t.name,
    });
    const bzFull = m.bzFull ? {
        gender: m.bzFull.gender, zodiac: m.bzFull.zodiac,
        sy: m.bzFull.solar.y, sm: m.bzFull.solar.month, sd: m.bzFull.solar.day,
        sh: m.bzFull.solar.hour, smin: m.bzFull.solar.minute,
        date_text: m.bzFull.dateText, jie_qi: m.bzFull.jieQi,
        pillars: m.bzFull.pillars.map(mapBaziPillar),
        zao: m.bzFull.zao,
        tai_yuan: m.bzFull.taiYuan, tai_yuan_na_yin: m.bzFull.taiYuanNaYin,
        ming_gong: m.bzFull.mingGong, ming_gong_na_yin: m.bzFull.mingGongNaYin,
        shen_gong: m.bzFull.shenGong, shen_gong_na_yin: m.bzFull.shenGongNaYin,
        wang_xiang: m.bzFull.wangXiang, si_ling: m.bzFull.siLing,
        birth_gz_year: m.bzFull.birthGZYear,
        jiao_yun: {
            y: m.bzFull.jiaoYun.y, m: m.bzFull.jiaoYun.m, d: m.bzFull.jiaoYun.d,
            year: m.bzFull.jiaoYun.year, gan: m.bzFull.jiaoYun.gan,
            month: m.bzFull.jiaoYun.month, day: m.bzFull.jiaoYun.day,
        },
        da_yun: m.bzFull.dayun.map(mapBaziDayunStep),
        cur_yun: m.bzFull.curYun,
        cur_fortune: m.bzFull.curFortune.map(mapBaziFortune),
        shun: m.bz ? m.bz.shun : '',
        qi_yun_year: m.bz ? m.bz.qiYunYear : 0,
    } : null;
    const bz = m.bz ? {
        bz: m.bz.bz.map(x => ({
            gz: x.gz, gan: x.g, zhi: x.z, g_idx: x.gIdx, z_idx: x.zIdx,
        })),
        shun: m.bz.shun,
        nayin: m.bz.nayin, cang_gan: m.bz.cangGan, shi_shen: m.bz.shishen,
        cg_ss: m.bz.cgSS, di_shi: m.bz.dishi, zi_zuo: m.bz.zizuo,
        xun_kong: m.bz.xunKong,
        qi_yun_sui: m.bz.qiYunSui, qi_yun_month: m.bz.qiYunMonth,
        qi_yun_day: m.bz.qiYunDay, qi_yun_year: m.bz.qiYunYear,
        dayun: m.bz.dayun.map(d => ({
            gz: d.gz, gan: d.g, zhi: d.z, age: d.age, year: d.year,
        })),
        dayun_ss: m.bz.dayunSS,
        liu_nian: m.bz.liuNian.map(n => ({
            year: n.year, gz: n.gz, gan: n.g, zhi: n.z,
        })),
        cur_dy: m.bz.curDY, cur_year: m.bz.curYear,
        qi_yun_desc: plainText(m.bz.qiYunDesc),
    } : null;
    return {
        id: t.id, year: t.year, month: t.month, day: t.day, hour: t.hour,
        minute: t.minute, gender: t.gender, name: t.name, now_year: oracleNowYear,
        expect: {
            sizhu: [m.sizhu.nian, m.sizhu.yue, m.sizhu.ri, m.sizhu.shi],
            gender: m.gender, sheng_xiao: m.shengXiao, name: m.name,
            kong: [m.kong.nian, m.kong.yue, m.kong.ri, m.kong.shi],
            yue_jiang: m.yueJiang, ju_label: m.juLabel,
            ring_kind: m.ringKind, yun_idx: m.yunIdx,
            bz_full: bzFull, bz,
        },
    };
});

const shenshaInputs = [
    { id: '1990-male', year: 1990, month: 5, day: 12, hour: 8, minute: 0, gender: '男', yun_gz: '甲子', ln_gz: '乙丑' },
    { id: '1985-female', year: 1985, month: 3, day: 15, hour: 14, minute: 20, gender: '女', yun_gz: '丙寅', ln_gz: '丁卯' },
    { id: '2000-late-zi', year: 2000, month: 1, day: 1, hour: 23, minute: 30, gender: '男', yun_gz: '戊辰', ln_gz: '己巳' },
    { id: '2024-leap-day', year: 2024, month: 2, day: 29, hour: 6, minute: 0, gender: '女', yun_gz: '庚午', ln_gz: '辛未' },
];
const shensha = shenshaInputs.map(t => {
    const bz = ctx.baziChart(t);
    const extra = ctx.baziYunShenSha(bz.pillars, t.gender, t.yun_gz, t.ln_gz);
    return {
        id: t.id, year: t.year, month: t.month, day: t.day, hour: t.hour, minute: t.minute,
        gender: t.gender, yun_gz: t.yun_gz, ln_gz: t.ln_gz,
        expect: {
            pillars: bz.pillars.map(p => p.gz),
            pillar_sha: bz.pillars.map(p => p.sha),
            yun_sha: extra.yun,
            ln_sha: extra.ln,
        },
    };
});

const jinkouInputs = [
    { id: '2026-05-23-1500', year: 2026, month: 5, day: 23, hour: 15, minute: 0, yue_jiang_mode: 1 },
    { id: '2026-10-19-2000', year: 2026, month: 10, day: 19, hour: 20, minute: 0, yue_jiang_mode: 1 },
    { id: '2024-02-29-1030', year: 2024, month: 2, day: 29, hour: 10, minute: 30, yue_jiang_mode: 1 },
    { id: '2026-05-23-1500-zhongqi', year: 2026, month: 5, day: 23, hour: 15, minute: 0, yue_jiang_mode: 0 },
    { id: '2026-05-23-1500-difen-zi', year: 2026, month: 5, day: 23, hour: 15, minute: 0, yue_jiang_mode: 1, difen: 0 },
    { id: '2026-10-19-2000-difen-si', year: 2026, month: 10, day: 19, hour: 20, minute: 0, yue_jiang_mode: 1, difen: 5 },
];
const jinkou = jinkouInputs.map(t => {
    const options = {
        year: t.year, month: t.month, day: t.day, hour: t.hour, minute: t.minute,
        jiang: t.yue_jiang_mode,
    };
    if (t.difen !== undefined) options.difen = t.difen;
    const r = ctx.jinkoujueChart(options);
    const houses = r.houses.map(h => ({
        di_fen_index: h.difenIdx, di_fen_zhi: h.difenZhi, di_fen_gan: h.difenGan,
        jiang_zhi_index: h.jiangZhiIdx, ren_yuan: h.renYuan, ren_wu_xing: wxName(h.renWx),
        ren_wang_shuai: h.renWs,
        gui_shen: h.guiShen, gui_gan_zhi: h.guiGanZhi, gui_cheng_zhi: h.guiChengZhi,
        gui_wu_xing: wxName(h.guiWx), gui_wang_shuai: h.guiWs,
        jiang_shen: h.jiangShen, jiang_gan_zhi: h.jiangGanZhi,
        jiang_wu_xing: wxName(h.jiangWx), jiang_wang_shuai: h.jiangWs,
        difen_wang_shuai: h.difenWs,
        yong_wei: h.yongwei,
    }));
    return {
        id: t.id, year: t.year, month: t.month, day: t.day, hour: t.hour, minute: t.minute,
        yue_jiang_mode: t.yue_jiang_mode,
        difen: t.difen === undefined ? null : t.difen,
        expect: {
            si_zhu: r.siZhu, yue_jiang: r.yueJiang, yue_jiang_name: r.yueJiangName,
            day_night: r.dayNight, gui_ren_zhi: r.guiRenZhi, gui_ren_dir: r.guiRenDir,
            current_index: r.cur.difenIdx, wang_wu_xing: wxName(r.wangWx),
            kong4: r.kong4, wu_dong: r.wudong, san_dong: r.sandong, houses,
        },
    };
});

const oracle = {
    formatVersion: 1,
    generatedAt: new Date().toISOString().slice(0, 10),
    source: {
        project: 'daojiayinpan',
        repository: 'https://github.com/wrz1911/daojiayinpan',
        commit: jsCommit,
        license: 'MIT',
        generator: 'tools/gen_rule_oracle.cjs',
        note: 'Expected values come from the independent JS predecessor implementation; see rule_oracle.md.',
        files: Object.fromEntries(engineFiles.map(file => [file, sha256(file)])),
    },
    qimenShi,
    qimenKe,
    shanxiang,
    chuanren,
    mingli,
    shensha,
    jinkou,
};
fs.writeFileSync(outputPath, JSON.stringify(oracle, null, 2) + '\n');
console.log('wrote', outputPath, 'qimenShi', qimenShi.length,
    'qimenKe', qimenKe.length, 'shanxiang', shanxiang.length,
    'chuanren', chuanren.length, 'mingli', mingli.length,
    'shensha', shensha.length, 'jinkou', jinkou.length);
console.log('js commit', jsCommit);
