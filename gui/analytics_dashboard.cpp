#include "gui/analytics_dashboard.hpp"

#include <QPaintEvent>
#include <QPainter>
#include <QVBoxLayout>

namespace compressx::gui {

AlgoDistributionChart::AlgoDistributionChart(QWidget* parent) : QWidget(parent) {
    setMinimumHeight(140);
}

void AlgoDistributionChart::setCounts(const std::array<uint64_t, 4>& counts) {
    counts_ = counts;
    update();
}

void AlgoDistributionChart::paintEvent(QPaintEvent* /*event*/) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor("#1f222b"));

    static constexpr const char* kNames[4] = {"Store", "RLE", "Huffman", "LZ77"};
    static const QColor kColors[4] = {
        QColor("#6b7280"), QColor("#f59e0b"), QColor("#10b981"), QColor("#2b59ff")
    };

    uint64_t total = 0;
    for (uint64_t c : counts_) total += c;

    const int pad = 14;
    const int row_h = 26;
    const int label_w = 75;
    const int max_bar_w = std::max(20, width() - label_w - pad * 3 - 55);

    for (int i = 0; i < 4; ++i) {
        const int y = pad + i * row_h;
        p.setPen(QColor("#e6e8ef"));
        p.drawText(pad, y, label_w, 20, Qt::AlignVCenter | Qt::AlignLeft, kNames[i]);

        const double frac = (total > 0) ? (static_cast<double>(counts_[i]) / static_cast<double>(total)) : 0.0;
        const int bar_w = static_cast<int>(frac * max_bar_w);
        p.setPen(Qt::NoPen);
        p.setBrush(kColors[i]);
        p.drawRoundedRect(pad + label_w, y + 3, std::max(2, bar_w), 14, 4, 4);

        p.setPen(QColor("#9aa0b2"));
        p.drawText(pad + label_w + max_bar_w + 8, y, 50, 20, Qt::AlignVCenter | Qt::AlignRight,
                   QString::number(counts_[i]));
    }
}

AnalyticsDashboard::AnalyticsDashboard(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);

    auto* title = new QLabel("Compression Analytics", this);
    title->setObjectName("SectionTitle");
    layout->addWidget(title);

    summary_label_ = new QLabel("Run a compression job to inspect metrics.", this);
    summary_label_->setWordWrap(true);
    layout->addWidget(summary_label_);

    chart_ = new AlgoDistributionChart(this);
    layout->addWidget(chart_);

    auto* exp_title = new QLabel("Per-Block Selection Explanations:", this);
    layout->addWidget(exp_title);

    explanations_list_ = new QListWidget(this);
    layout->addWidget(explanations_list_, 1);
}

void AnalyticsDashboard::setMetrics(const compressx::performance::MetricsCollector& m) {
    const QString summary = QString(
        "Input: %1 bytes | Compressed: %2 bytes | Ratio: %3% | Time: %4 ms | Throughput: %5 MB/s | Avg Entropy: %6 bits/byte")
        .arg(m.total_input_bytes)
        .arg(m.total_compressed_bytes)
        .arg(m.compression_ratio() * 100.0, 0, 'f', 2)
        .arg(m.compress_ms, 0, 'f', 1)
        .arg(m.compress_throughput_mbps(), 0, 'f', 2)
        .arg(m.average_entropy(), 0, 'f', 2);
    summary_label_->setText(summary);

    chart_->setCounts(m.algo_block_counts);

    explanations_list_->clear();
    for (const auto& bm : m.block_metrics) {
        explanations_list_->addItem(
            QString("File %1 | Block %2 | %3B -> %4B | %5")
                .arg(bm.file_id)
                .arg(bm.block_id)
                .arg(bm.orig_size)
                .arg(bm.comp_size)
                .arg(QString::fromStdString(bm.explanation)));
    }
}

} // namespace compressx::gui
