#include <QAbstractButton>
#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPoint>
#include <QPushButton>
#include <QScopeGuard>
#include <QSignalSpy>
#include <QSpinBox>
#include <QStringList>
#include <QTableView>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <memory>
#include <random>
#include <utility>

#if defined(QIMEN_HAS_VARLINK)
#include <atomic>
#include <thread>

#include "services/instance_server.h"
#endif

#include "main_window.h"
#include "dialogs/help_dialog.h"
#include "panels/info_rows.h"
#include "panels/info_strip.h"
#include "panels/pillar_strip.h"
#include "panels/jinkou_view.h"
#include "panels/native_combo_box.h"
#include "panels/native_list.h"
#include "panels/time_selector.h"
#include "render/board_widget.h"
#include "render/detail_documents.h"
#include "render/help_parser.h"
#include "render/mingli_view.h"
#include "services/history_store.h"
#include "services/session_controller.h"
#include "theme/theme.h"
#include "screen_fit.h"

namespace {

template <typename T>
T* findByAccessibleName(QObject& root, const QString& name) {
    for (T* child : root.findChildren<T*>()) {
        if (child->accessibleName() == name) return child;
    }
    return nullptr;
}

QPushButton* findButtonByText(QWidget& root, const QString& text) {
    for (QPushButton* button : root.findChildren<QPushButton*>()) {
        if (button->text() == text) return button;
    }
    return nullptr;
}

QString documentText(const UiDocument& document) {
    QString text;
    for (const UiBlock& block : document.blocks) {
        for (const UiRun& run : block.runs) text += run.text;
    }
    return text;
}

QWidget* activeDialog() {
    if (QWidget* modal = QApplication::activeModalWidget()) return modal;
    for (QWidget* widget : QApplication::topLevelWidgets()) {
        auto* dialog = qobject_cast<QDialog*>(widget);
        if (dialog && dialog->isVisible()) return dialog;
    }
    return nullptr;
}

template <typename Fn>
void whenNextModal(Fn fn) {
    QTimer::singleShot(0, qApp, [fn = std::move(fn)] {
        QWidget* modal = activeDialog();
        if (!modal) return;
        // 交互失败时兜底关闭，避免测试卡在嵌套事件循环里。
        QTimer::singleShot(1500, modal, [modal] {
            if (auto* dialog = qobject_cast<QDialog*>(modal)) dialog->reject();
        });
        fn(modal);
    });
}

std::unique_ptr<MainWindow> makeWindow() {
    auto window = std::make_unique<MainWindow>(true);
    window->setTransient(true);
    window->show();
    QCoreApplication::processEvents();
    QTest::qWait(10);
    return window;
}

bool clickNavRow(MainWindow& window, int row) {
    NativeList* nav = findByAccessibleName<NativeList>(window, QStringLiteral("盘型导航"));
    if (!nav || row < 0 || row >= nav->count()) return false;
    const QRect rect = nav->itemRect(row);
    if (!rect.isValid()) return false;
    QTest::mouseClick(nav->viewport(), Qt::LeftButton, Qt::NoModifier, rect.center());
    QCoreApplication::processEvents();
    return true;
}

}  // namespace

class UiInteractionTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        QCoreApplication::setOrganizationName(QStringLiteral("DiTianTai"));
        QCoreApplication::setApplicationName(QStringLiteral("YinPanQiMen"));
        Theme::instance().initialize();
    }

    void init() {
        HistoryStore::save({});
        Theme::instance().setMode(Theme::Mode::Light);
        QCoreApplication::processEvents();
    }

    void helpTextParserProperties() {
        const UiDocument known =
            help_text::parse(QStringLiteral("# 标题\n正文\n· 条目\n\n"));
        QCOMPARE(static_cast<int>(known.blocks.size()), 3);
        for (const UiBlock& block : known.blocks) QVERIFY(!block.runs.isEmpty());

        std::mt19937 rng(20261214U);
        const QStringList prefixes = {QStringLiteral(""), QStringLiteral("# "),
                                      QStringLiteral("## "), QStringLiteral("· ")};
        const QStringList pieces = {QStringLiteral("甲"), QStringLiteral("乙"),
                                    QStringLiteral("abc"), QStringLiteral("  "),
                                    QStringLiteral("\r"), QStringLiteral("丙丁"),
                                    QStringLiteral("123"), QStringLiteral("\t")};
        for (int iter = 0; iter < 500; ++iter) {
            QString text;
            const int lines = static_cast<int>(rng() % 8);
            for (int i = 0; i < lines; ++i) {
                if (i > 0 && (rng() % 2) != 0) text += QLatin1Char('\n');
                text += prefixes.at(static_cast<int>(rng() % prefixes.size()));
                const int parts = static_cast<int>(rng() % 4);
                for (int j = 0; j < parts; ++j) {
                    text += pieces.at(static_cast<int>(rng() % pieces.size()));
                }
                if ((rng() % 2) != 0) text += QLatin1Char('\n');
            }
            int expected = 0;
            for (const QString& line : text.split(QLatin1Char('\n'))) {
                if (!line.trimmed().isEmpty()) ++expected;
            }
            const UiDocument document = help_text::parse(text);
            QCOMPARE(static_cast<int>(document.blocks.size()), expected);
            for (const UiBlock& block : document.blocks) QVERIFY(!block.runs.isEmpty());
        }

        const QString long_line = QStringLiteral("## ") + QString(20000, QChar(0x7532));
        const UiDocument huge = help_text::parse(long_line);
        QCOMPARE(static_cast<int>(huge.blocks.size()), 1);
    }

    void uiGeometryFitsSupportedScreens() {
        const QRect small(0, 0, 1280, 720);
        const auto full = qimen::ui::fit_window_to_available(
            QSize(1440, 920), QSize(1200, 700), small);
        QCOMPARE(full.minimum, QSize(1200, 672));
        QCOMPARE(full.size, QSize(1256, 672));
        QCOMPARE(qimen::ui::fit_dialog_size(QSize(920, 820), small), QSize(920, 672));
        QCOMPARE(qimen::ui::fit_dialog_size(QSize(960, 800), small), QSize(960, 672));

        const QRect current(0, 0, 1707, 960);
        const auto at_current = qimen::ui::fit_window_to_available(
            QSize(1440, 920), QSize(1200, 700), current);
        QCOMPARE(at_current.size, QSize(1440, 912));
        QCOMPARE(qimen::ui::fit_dialog_size(QSize(920, 820), current),
                 QSize(920, 820));
    }

    void helpDialogFitsSmallLogicalScreen() {
        HelpDialog dialog(QStringLiteral("测试"), QStringLiteral(":/help/jinkou.txt"));
        qimen::ui::fit_dialog_to_available(&dialog, QSize(920, 820),
                                           QRect(0, 0, 1280, 720));
        QCOMPARE(dialog.size(), QSize(920, 672));
        QVERIFY(dialog.minimumSizeHint().height() <= 672);
    }

    void infoStripCentersPillarsAndAvoidsOverlap() {
        InfoStrip strip;
        QList<InfoItem> left;
        left << InfoItem{QStringLiteral("甲"), QStringLiteral("1"), {}, {}}
             << InfoItem{QStringLiteral("乙"), QStringLiteral("2"), {}, {}};
        QList<InfoItem> right;
        right << InfoItem{QStringLiteral("丙"), QStringLiteral("3"), {}, {}};
        QList<PillarData> pillars;
        for (int i = 0; i < 4; ++i) {
            pillars << PillarData{QStringLiteral("柱"), QStringLiteral("甲子"), {}};
        }
        strip.leftRows()->setItems(left);
        strip.rightRows()->setItems(right);
        strip.pillars()->setPillars(pillars);

        for (const int width : {872, 688, 260}) {
            strip.resize(width, 92);
            strip.relayout();
            const QRect leftRect = strip.leftRows()->geometry();
            const QRect pillarRect = strip.pillars()->geometry();
            const QRect rightRect = strip.rightRows()->geometry();
            QVERIFY2(leftRect.right() < pillarRect.left(),
                     qPrintable(QStringLiteral("width %1: 左信息与四柱重叠").arg(width)));
            QVERIFY2(pillarRect.right() < rightRect.left(),
                     qPrintable(QStringLiteral("width %1: 四柱与右信息重叠").arg(width)));
            QVERIFY(pillarRect.left() >= 0);
            QVERIFY(pillarRect.right() < width);
            if (width >= 688) {
                QVERIFY2(qAbs(pillarRect.center().x() - width / 2) <= 1,
                         qPrintable(QStringLiteral("width %1: 四柱未居中").arg(width)));
            }
        }

        strip.setCompact(true);
        strip.resize(688, 84);
        strip.relayout();
        QVERIFY(qAbs(strip.pillars()->geometry().center().x() - 688 / 2) <= 1);
    }

    void minimumWindowWidthFollowsCollisionFreeLayout() {
        auto window = makeWindow();
        auto* controller = window->findChild<SessionController*>();
        QVERIFY(controller);
        QWidget* top_bar = window->findChild<QWidget*>(QStringLiteral("topBar"));
        QVERIFY(top_bar);
        QVERIFY(top_bar->layout());

        QVERIFY(clickNavRow(*window, 5));
        QTRY_VERIFY(controller->panType() == qimen::PanType::MingLi);
        QCoreApplication::processEvents();

        const int top_need = top_bar->layout()->minimumSize().width();
        const int central_need =
            window->centralWidget()->layout()->minimumSize().width();
        QVERIFY2(window->minimumWidth() >= top_need,
                 qPrintable(QStringLiteral("最小宽度 %1 小于顶栏碰撞下限 %2")
                                .arg(window->minimumWidth()).arg(top_need)));
        QVERIFY2(window->minimumWidth() >= central_need,
                 qPrintable(QStringLiteral("最小宽度 %1 小于中央布局碰撞下限 %2")
                                .arg(window->minimumWidth()).arg(central_need)));
        QVERIFY(window->width() >= window->minimumWidth());
    }

    void themeCycleRefreshesPanels() {
        auto window = makeWindow();
        Theme& theme = Theme::instance();
        theme.setMode(Theme::Mode::Light);
        QCoreApplication::processEvents();
        QWidget* side_panel = window->findChild<QWidget*>(QStringLiteral("sidePanel"));
        QVERIFY(side_panel);
        QTRY_VERIFY(side_panel->palette().color(QPalette::Window) == theme.window());
        const QColor light_window = side_panel->palette().color(QPalette::Window);

        QVERIFY(QMetaObject::invokeMethod(window.get(), "onTheme", Qt::DirectConnection));
        QTRY_VERIFY(theme.mode() == Theme::Mode::Dark);
        QVERIFY(theme.isDark());
        QTRY_VERIFY(side_panel->palette().color(QPalette::Window) == theme.window());
        QVERIFY(side_panel->palette().color(QPalette::Window) != light_window);
        QTRY_VERIFY(QApplication::palette().color(QPalette::Window) == theme.window());
    }

    void shanxiangAngleUpdatesSession() {
        auto window = makeWindow();
        auto* controller = window->findChild<SessionController*>();
        QVERIFY(controller);
        QVERIFY(clickNavRow(*window, 3));
        QTRY_VERIFY(controller->panType() == qimen::PanType::ShanXiang);

        QSpinBox* degree = findByAccessibleName<QSpinBox>(*window, QStringLiteral("山向角度"));
        QLabel* summary =
            findByAccessibleName<QLabel>(*window, QStringLiteral("山向当前山名与局数"));
        QVERIFY(degree);
        QVERIFY(summary);
        const QString before = summary->text();
        degree->setValue(123);
        QCoreApplication::processEvents();
        QCOMPARE(controller->shanXiangDegree(), 123);
        QTRY_VERIFY(summary->text() != before);
    }

    void topBarEditorHeightsStayUniform() {
        auto window = makeWindow();
        auto* controller = window->findChild<SessionController*>();
        QVERIFY(controller);
        QWidget* top_bar = window->findChild<QWidget*>(QStringLiteral("topBar"));
        QVERIFY(top_bar);
        for (NativeComboBox* combo : top_bar->findChildren<NativeComboBox*>()) {
            QCOMPARE(combo->height(), 30);
        }

        QVERIFY(clickNavRow(*window, 3));
        QTRY_VERIFY(controller->panType() == qimen::PanType::ShanXiang);
        QSpinBox* degree = findByAccessibleName<QSpinBox>(*window, QStringLiteral("山向角度"));
        QSpinBox* year = findByAccessibleName<QSpinBox>(*window, QStringLiteral("山向年份"));
        QVERIFY(degree);
        QVERIFY(year);
        QCOMPARE(degree->height(), 30);
        QCOMPARE(year->height(), 30);

        QVERIFY(clickNavRow(*window, 5));
        QTRY_VERIFY(controller->panType() == qimen::PanType::MingLi);
        QLineEdit* name = findByAccessibleName<QLineEdit>(*window, QStringLiteral("姓名"));
        QVERIFY(name);
        QCOMPARE(name->height(), 30);
        auto* selector =
            findByAccessibleName<TimeSelector>(*window, QStringLiteral("出生时间"));
        QVERIFY(selector);
        for (NativeComboBox* combo : selector->findChildren<NativeComboBox*>()) {
            QCOMPARE(combo->height(), 30);
        }
    }

    void xinpanDialogAppliesFill() {
        auto window = makeWindow();
        auto* controller = window->findChild<SessionController*>();
        QVERIFY(controller);
        QVERIFY(clickNavRow(*window, 2));
        QTRY_VERIFY(controller->panType() == qimen::PanType::Xin);
        QVERIFY(findButtonByText(*window, QStringLiteral("布盘")) == nullptr);

        whenNextModal([](QWidget* modal) {
            for (const QString& name : {QStringLiteral("八神 · 地"),
                                        QStringLiteral("天盘干 · 庚"),
                                        QStringLiteral("地盘干 · 癸"),
                                        QStringLiteral("九星 · 蓬"),
                                        QStringLiteral("八门 · 惊")}) {
                if (QPushButton* chip =
                        findByAccessibleName<QPushButton>(*modal, name)) {
                    QTest::mouseClick(chip, Qt::LeftButton);
                }
            }
            if (QPushButton* compute =
                    findButtonByText(*modal, QStringLiteral("以此宫推算全盘"))) {
                QTest::mouseClick(compute, Qt::LeftButton);
            } else if (auto* dialog = qobject_cast<QDialog*>(modal)) {
                dialog->reject();
            }
        });
        // 左键点击宫位打开单宫编辑器。
        QVERIFY(QMetaObject::invokeMethod(window.get(), "onPalaceClicked",
                                          Qt::DirectConnection, Q_ARG(int, 4)));
        QTRY_VERIFY(controller->xinPanFill().has_value());
        QVERIFY(controller->chartError().isEmpty());
    }

    void xinPanHintAndToolActions() {
        auto window = makeWindow();
        auto* controller = window->findChild<SessionController*>();
        QVERIFY(controller);
        QVERIFY(clickNavRow(*window, 2));
        QTRY_VERIFY(controller->panType() == qimen::PanType::Xin);

        QLabel* notice = window->findChild<QLabel*>(QStringLiteral("notice"));
        QVERIFY(notice);
        QVERIFY(!notice->isVisible());

        BoardWidget* board = window->findChild<BoardWidget*>();
        QVERIFY(board);
        board->setShowThreePalaces(false);
        QVERIFY(!board->showThreePalaces());
        QVERIFY(QMetaObject::invokeMethod(window.get(), "onPalaceRightClicked",
                                          Qt::DirectConnection, Q_ARG(int, 4),
                                          Q_ARG(QPoint, QPoint())));
        QVERIFY(board->showThreePalaces());
        QCOMPARE(controller->selectedPalace(), 4);
        QVERIFY(QMetaObject::invokeMethod(window.get(), "onPalaceRightClicked",
                                          Qt::DirectConnection, Q_ARG(int, 4),
                                          Q_ARG(QPoint, QPoint())));
        QVERIFY(!board->showThreePalaces());

        QAbstractButton* clear = findByAccessibleName<QAbstractButton>(
            *window, QStringLiteral("清除布盘"));
        QVERIFY(clear);
        QVERIFY(clear->isVisible());

        const QString idle = documentText(build_palace_detail(controller->chart(), 0));
        QVERIFY(idle.contains(QStringLiteral("左键点击宫位打开单宫编辑器")));
        QVERIFY(idle.contains(QStringLiteral("以此宫推算全盘")));
        QVERIFY(idle.contains(QStringLiteral("右键点击宫位显示/收起先后天三宫")));
        QVERIFY(!idle.contains(QStringLiteral("双击")));
        const QString selected = documentText(build_palace_detail(controller->chart(), 4));
        QVERIFY(selected.contains(QStringLiteral("左键点击宫位打开单宫编辑器")));
        QVERIFY(!selected.contains(QStringLiteral("双击")));
    }

    void jinkouInputsUpdateSession() {
        auto window = makeWindow();
        auto* controller = window->findChild<SessionController*>();
        QVERIFY(controller);
        QVERIFY(controller->chart().jin_kou.has_value());

        NativeComboBox* combo =
            findByAccessibleName<NativeComboBox>(*window, QStringLiteral("金口诀换将口径"));
        QVERIFY(combo);
        const int old_mode = controller->options().jinkou_jiang_mode;
        combo->setCurrentIndex(old_mode == 0 ? 1 : 0);
        QCoreApplication::processEvents();
        QCOMPARE(controller->options().jinkou_jiang_mode, old_mode == 0 ? 1 : 0);

        window->selectTab(4);
        QCoreApplication::processEvents();
        JinKouView* view = findByAccessibleName<JinKouView>(*window, QStringLiteral("金口诀盘"));
        QVERIFY(view);
        QTRY_VERIFY(view->isVisible());
        QTRY_VERIFY(view->width() > 64);

        const int cell = qBound(64, (view->width() - 16) / 4, 96);
        const qreal left = (view->width() - cell * 4.0) / 2.0;
        const qreal top = 54.0;
        const QPoint target(static_cast<int>(left + cell / 2.0),
                            static_cast<int>(top + 3 * cell + cell / 2.0));
        QTest::mouseClick(view, Qt::LeftButton, Qt::NoModifier, target);
        QTRY_VERIFY(controller->chart().jin_kou.has_value());
        QCOMPARE(controller->chart().jin_kou->current_index, 2);
    }

    void historySaveAndLoadRoundTrip() {
        auto window = makeWindow();
        auto* controller = window->findChild<SessionController*>();
        QVERIFY(controller);
        QVERIFY(clickNavRow(*window, 3));
        QTRY_VERIFY(controller->panType() == qimen::PanType::ShanXiang);
        QSpinBox* degree = findByAccessibleName<QSpinBox>(*window, QStringLiteral("山向角度"));
        QVERIFY(degree);
        degree->setValue(123);
        QCoreApplication::processEvents();
        QCOMPARE(controller->shanXiangDegree(), 123);

        QPushButton* save =
            findByAccessibleName<QPushButton>(*window, QStringLiteral("保存当前盘到历史"));
        QVERIFY(save);
        whenNextModal([](QWidget* modal) {
            if (auto* title =
                    findByAccessibleName<QLineEdit>(*modal, QStringLiteral("事项名称"))) {
                title->setText(QStringLiteral("UI 交互回归"));
            }
            if (QPushButton* accept = findButtonByText(*modal, QStringLiteral("保存"))) {
                QTest::mouseClick(accept, Qt::LeftButton);
            } else if (auto* dialog = qobject_cast<QDialog*>(modal)) {
                dialog->reject();
            }
        });
        QTest::mouseClick(save, Qt::LeftButton);

        const QList<HistoryEntry> saved = HistoryStore::load();
        QCOMPARE(saved.size(), 1);
        QCOMPARE(saved.first().title, QStringLiteral("UI 交互回归"));
        QCOMPARE(saved.first().options.degree, 123);

        degree->setValue(321);
        QCoreApplication::processEvents();
        QCOMPARE(controller->shanXiangDegree(), 321);
        QPushButton* history =
            findByAccessibleName<QPushButton>(*window, QStringLiteral("历史记录"));
        QVERIFY(history);
        whenNextModal([](QWidget* modal) {
            NativeList* list =
                findByAccessibleName<NativeList>(*modal, QStringLiteral("历史记录列表"));
            QPushButton* open = findButtonByText(*modal, QStringLiteral("打开"));
            if (list && open) {
                list->setCurrentRow(0);
                QTest::mouseClick(open, Qt::LeftButton);
            } else if (auto* dialog = qobject_cast<QDialog*>(modal)) {
                dialog->reject();
            }
        });
        QTest::mouseClick(history, Qt::LeftButton);
        QTRY_VERIFY(controller->shanXiangDegree() == 123);
        QVERIFY(controller->panType() == qimen::PanType::ShanXiang);
        QTRY_VERIFY(degree->value() == 123);
    }

    void archiveFileDialogRoundTrip() {
        auto window = makeWindow();
        auto* controller = window->findChild<SessionController*>();
        QVERIFY(controller);
        QVERIFY(clickNavRow(*window, 3));
        QTRY_VERIFY(controller->panType() == qimen::PanType::ShanXiang);
        QSpinBox* degree = findByAccessibleName<QSpinBox>(*window, QStringLiteral("山向角度"));
        QVERIFY(degree);
        degree->setValue(123);
        QCoreApplication::processEvents();

        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString path = temp.filePath(QStringLiteral("archive-roundtrip.qimen"));
        QPushButton* export_button =
            findByAccessibleName<QPushButton>(*window, QStringLiteral("导出当前盘"));
        QVERIFY(export_button);
        whenNextModal([&](QWidget* modal) {
            auto* file_dialog = qobject_cast<QFileDialog*>(modal);
            if (!file_dialog) return;
            file_dialog->selectFile(path);
            static_cast<QDialog*>(file_dialog)->accept();
        });
        QTest::mouseClick(export_button, Qt::LeftButton);

        QFile archive(path);
        QVERIFY(archive.open(QIODevice::ReadOnly));
        const QJsonDocument archive_doc = QJsonDocument::fromJson(archive.readAll());
        QVERIFY(archive_doc.isObject());
        QCOMPARE(archive_doc.object().value(QStringLiteral("version")).toInt(), 1);

        degree->setValue(321);
        QCoreApplication::processEvents();
        QCOMPARE(controller->shanXiangDegree(), 321);
        QPushButton* import_button =
            findByAccessibleName<QPushButton>(*window, QStringLiteral("导入盘"));
        QVERIFY(import_button);
        whenNextModal([&](QWidget* modal) {
            auto* file_dialog = qobject_cast<QFileDialog*>(modal);
            if (!file_dialog) return;
            file_dialog->selectFile(path);
            static_cast<QDialog*>(file_dialog)->accept();
        });
        QTest::mouseClick(import_button, Qt::LeftButton);
        QTRY_VERIFY(controller->shanXiangDegree() == 123);
        QTRY_VERIFY(degree->value() == 123);
    }

    void historyDialogExportImportRoundTrip() {
        HistoryEntry entry;
        entry.title = QStringLiteral("历史对话框导出导入");
        entry.options.pan_type = qimen::PanType::ShanXiang;
        entry.options.time = {2026, 5, 23, 15, 0, 0};
        entry.options.degree = 123;
        HistoryStore::save({entry});

        auto window = makeWindow();
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString path = temp.filePath(QStringLiteral("history-export.json"));
        QPushButton* history =
            findByAccessibleName<QPushButton>(*window, QStringLiteral("历史记录"));
        QVERIFY(history);
        whenNextModal([&](QWidget* modal) {
            QPushButton* export_button =
                findButtonByText(*modal, QStringLiteral("导出历史"));
            if (!export_button) {
                if (auto* dialog = qobject_cast<QDialog*>(modal)) dialog->reject();
                return;
            }
            whenNextModal([&](QWidget* file_modal) {
                auto* file_dialog = qobject_cast<QFileDialog*>(file_modal);
                if (!file_dialog) return;
                file_dialog->selectFile(path);
                static_cast<QDialog*>(file_dialog)->accept();
            });
            QTest::mouseClick(export_button, Qt::LeftButton);

            NativeList* list =
                findByAccessibleName<NativeList>(*modal, QStringLiteral("历史记录列表"));
            if (list) list->setCurrentRow(0);
            QPushButton* remove = findButtonByText(*modal, QStringLiteral("删除"));
            if (remove) QTest::mouseClick(remove, Qt::LeftButton);

            QPushButton* import_button =
                findButtonByText(*modal, QStringLiteral("导入历史"));
            if (import_button) {
                whenNextModal([&](QWidget* file_modal) {
                    auto* file_dialog = qobject_cast<QFileDialog*>(file_modal);
                    if (!file_dialog) return;
                    file_dialog->selectFile(path);
                    static_cast<QDialog*>(file_dialog)->accept();
                });
                QTest::mouseClick(import_button, Qt::LeftButton);
            }
            if (auto* dialog = qobject_cast<QDialog*>(modal)) dialog->reject();
        });
        QTest::mouseClick(history, Qt::LeftButton);

        const QList<HistoryEntry> loaded = HistoryStore::load();
        QCOMPARE(loaded.size(), 1);
        QCOMPARE(loaded.first().title, entry.title);
        QCOMPARE(loaded.first().options.degree, 123);
    }

    void historyClearFollowsPanFilter() {
        HistoryEntry shi;
        shi.title = QStringLiteral("时盘一");
        shi.options.pan_type = qimen::PanType::Shi;
        shi.options.time = {2026, 5, 23, 15, 0, 0};
        HistoryEntry shi2 = shi;
        shi2.title = QStringLiteral("时盘二");
        shi2.options.time = {2026, 5, 23, 17, 0, 0};
        HistoryEntry shan;
        shan.title = QStringLiteral("山向一");
        shan.options.pan_type = qimen::PanType::ShanXiang;
        shan.options.time = {2026, 5, 23, 15, 0, 0};
        shan.options.degree = 123;
        HistoryStore::save({shi, shi2, shan});

        auto window = makeWindow();
        QPushButton* history =
            findByAccessibleName<QPushButton>(*window, QStringLiteral("历史记录"));
        QVERIFY(history);
        const auto confirm = [](QWidget* modal) {
            QPushButton* ok = findButtonByText(*modal, QStringLiteral("确定"));
            if (ok) {
                QTest::mouseClick(ok, Qt::LeftButton);
            } else if (auto* dialog = qobject_cast<QDialog*>(modal)) {
                dialog->reject();
            }
        };
        whenNextModal([&](QWidget* modal) {
            auto* filter = findByAccessibleName<NativeComboBox>(
                *modal, QStringLiteral("历史盘型筛选"));
            auto* list = findByAccessibleName<NativeList>(
                *modal, QStringLiteral("历史记录列表"));
            auto* clear = findByAccessibleName<QPushButton>(
                *modal, QStringLiteral("清空历史"));
            QVERIFY(filter);
            QVERIFY(list);
            QVERIFY(clear);
            QCOMPARE(list->count(), 3);
            QCOMPARE(clear->text(), QStringLiteral("清空全部"));
            QVERIFY(clear->isEnabled());

            filter->setCurrentText(QStringLiteral("刻盘"));
            QCOMPARE(list->count(), 0);
            QVERIFY(!clear->isEnabled());

            filter->setCurrentText(QStringLiteral("时盘"));
            QCOMPARE(list->count(), 2);
            QCOMPARE(clear->text(), QStringLiteral("清空时盘"));
            QVERIFY(clear->isEnabled());
            whenNextModal(confirm);
            QTest::mouseClick(clear, Qt::LeftButton);
            QCOMPARE(list->count(), 0);
            QVERIFY(!clear->isEnabled());
            QCOMPARE(clear->text(), QStringLiteral("清空时盘"));

            filter->setCurrentText(QStringLiteral("全部"));
            QCOMPARE(list->count(), 1);
            QCOMPARE(clear->text(), QStringLiteral("清空全部"));
            QVERIFY(clear->isEnabled());
            whenNextModal(confirm);
            QTest::mouseClick(clear, Qt::LeftButton);
            QCOMPARE(list->count(), 0);
            QVERIFY(!clear->isEnabled());

            if (auto* dialog = qobject_cast<QDialog*>(modal)) dialog->reject();
        });
        QTest::mouseClick(history, Qt::LeftButton);

        QCOMPARE(HistoryStore::load().size(), 0);
    }

    void mingliTableLinkClick() {
        const auto cell = [](const QString& text, const QString& link = {}) {
            MingLiCell result;
            UiBlock block;
            UiRun run;
            run.text = text;
            run.font_px = 14;
            block.runs.append(run);
            result.content.blocks.append(block);
            result.link = link;
            return result;
        };
        MingLiTable table;
        table.caption = QStringLiteral("命理链接测试");
        table.columns = 2;
        QList<MingLiCell> row;
        row.append(cell(QStringLiteral("项目")));
        row.append(cell(QStringLiteral("大运"), QStringLiteral("dy:2")));
        table.rows.append(row);
        MingLiTableSet tables;
        tables.tables.append(table);

        MingLiView view;
        view.setTables(tables);
        view.resize(480, 300);
        view.show();
        QTableView* table_view = nullptr;
        QTRY_VERIFY((table_view = view.findChild<QTableView*>()) != nullptr);
        QVERIFY(table_view);
        QTRY_VERIFY(table_view->isVisible());
        QTest::qWait(120);

        const QModelIndex index = table_view->model()->index(0, 1);
        QVERIFY(index.isValid());
        const QRect rect = table_view->visualRect(index);
        QVERIFY(rect.isValid());
        QSignalSpy spy(&view, &MingLiView::linkActivated);
        QTest::mouseClick(table_view->viewport(), Qt::LeftButton, Qt::NoModifier,
                          rect.center());
        QCoreApplication::processEvents();
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toString(), QStringLiteral("dy:2"));
        view.hide();
    }

    void singleInstanceActivation() {
#if defined(QIMEN_HAS_VARLINK)
        // makepkg 的源码/构建路径可能很长；Unix socket 路径上限约 108 字节。
        // 用短临时目录隔离 runtime，避免深层打包路径触发 ENAMETOOLONG。
        QTemporaryDir runtime;
        QVERIFY(runtime.isValid());
        const QByteArray previous = qgetenv("XDG_RUNTIME_DIR");
        const bool had_previous = qEnvironmentVariableIsSet("XDG_RUNTIME_DIR");
        qputenv("XDG_RUNTIME_DIR", QFile::encodeName(runtime.path()));
        const auto restore_environment = qScopeGuard([&] {
            if (had_previous) qputenv("XDG_RUNTIME_DIR", previous);
            else qunsetenv("XDG_RUNTIME_DIR");
        });
        QVERIFY(!qEnvironmentVariableIsEmpty("XDG_RUNTIME_DIR"));
        auto window = makeWindow();
        window->hide();
        QCoreApplication::processEvents();

        InstanceServer server(window.get());
        QVERIFY(server.listen());
        std::atomic<bool> activated{false};
        std::thread client([&] {
            activated.store(InstanceServer::activateExisting());
        });
        for (int i = 0; i < 500 && !activated.load(); ++i) QTest::qWait(10);
        client.join();
        QVERIFY(activated.load());
        QTRY_VERIFY_WITH_TIMEOUT(window->isVisible(), 3000);
#else
        QSKIP("sd-varlink 仅支持 Linux");
#endif
    }
};

int main(int argc, char** argv) {
    // 这个测试套件按 Qt 控件方式接管文件对话框；真实桌面上避免走 KDE
    // 门户的原生文件对话框，否则测试无法对 QFileDialog 做断言。
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    UiInteractionTests tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "test_ui_interaction.moc"
