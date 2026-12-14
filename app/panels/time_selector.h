// 阴盘奇门遁甲 · Qt Widgets 应用
// 行内时间选择器：年 / 月 / 日 / 时 / 分
#pragma once

#include <QDateTime>
#include <QWidget>

class QComboBox;

class TimeSelector : public QWidget {
    Q_OBJECT
public:
    explicit TimeSelector(QWidget* parent = nullptr);

    QDateTime dateTime() const;
    void setDateTime(const QDateTime& dt);

signals:
    void dateTimeChanged(const QDateTime& dt);

private slots:
    void onPartChanged();

private:
    void rebuildDays(int year, int month, int keepDay);
    void emitChanged();

    QComboBox* year_ = nullptr;
    QComboBox* month_ = nullptr;
    QComboBox* day_ = nullptr;
    QComboBox* hour_ = nullptr;
    QComboBox* minute_ = nullptr;
    bool syncing_ = false;
};
