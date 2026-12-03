#pragma once

#include <QLabel>
#include <QListWidget>
#include <QWidget>
#include <array>
#include <cstdint>

#include "performance/metrics.hpp"

namespace compressx::gui {

class AlgoDistributionChart : public QWidget {
    Q_OBJECT
public:
    explicit AlgoDistributionChart(QWidget* parent = nullptr);
    void setCounts(const std::array<uint64_t, 4>& counts);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::array<uint64_t, 4> counts_{};
};

class AnalyticsDashboard : public QWidget {
    Q_OBJECT
public:
    explicit AnalyticsDashboard(QWidget* parent = nullptr);

    void setMetrics(const compressx::performance::MetricsCollector& metrics);

private:
    QLabel* summary_label_ = nullptr;
    AlgoDistributionChart* chart_ = nullptr;
    QListWidget* explanations_list_ = nullptr;
};

} // namespace compressx::gui
